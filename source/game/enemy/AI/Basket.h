#pragma once
#include <algorithm>
#include <vector>
#include "../../../lib/Math/Math.h"
#include "PolicyNet.h"

// --- Softmax ---
/**
 * @brief Softmax with the maximum subtracted before `exp`, so large values cannot overflow.
 *
 * @param Values Scores.
 * @param Temperature Temperature, floored at 1e-6.
 * @return Probabilities that sum to 1.
 */
inline vector<Double> Softmax(const vector<Double>& Values, Double Temperature){
  vector<Double> Out(Values.size(), Double(0));
  if(Values.empty())
    return Out;
  Double Top = Values[0];
  for(const Double& V : Values)
    Top = Max(Top, V);
  Double T = Max(Temperature, Double(1e-6));
  Double Sum = 0;
  for(size_t i = 0; i < Values.size(); i++){
    Out[i] = Exp(Max((Values[i] - Top) / T, Double(-50)));
    Sum += Out[i];
  }
  for(Double& V : Out)
    V /= Sum;
  return Out;
}

/**
 * @brief Water-filling probability clamp: every probability ends in `[Min, Max]`, the total stays 1. With one entry the result is `[1]`,
 * the bounds are relaxed to `1/n` when they cannot be met (feasibility guard).
 *
 * @param P Probabilities.
 * @param PMin Lower bound.
 * @param PMax Upper bound.
 * @return The clamped probabilities.
 */
inline vector<Double> WaterFill(vector<Double> P, Double PMin, Double PMax){
  int N = int(P.size());
  if(N <= 1)
    return vector<Double>(N, Double(1));
  PMin = Min(PMin, Double(1) / N);
  PMax = Max(PMax, Double(1) / N);
  vector<bool> Fixed(N, false);
  for(int Round = 0; Round <= N; Round++){
    Double FixedMass = 0, FreeMass = 0;
    for(int i = 0; i < N; i++)
      (Fixed[i] ? FixedMass : FreeMass) += P[i];
    if(FreeMass > 0)
      for(int i = 0; i < N; i++)
        if(!Fixed[i])
          P[i] *= (Double(1) - FixedMass) / FreeMass;
    bool Changed = false;
    for(int i = 0; i < N; i++){
      if(Fixed[i])
        continue;
      if(P[i] < PMin){
        P[i] = PMin;
        Fixed[i] = true;
        Changed = true;
      }
      else if(P[i] > PMax){
        P[i] = PMax;
        Fixed[i] = true;
        Changed = true;
      }
    }
    if(!Changed)
      break;
  }
  return P;
}

// --- Basket ---
/**
 * @brief The small basket of attacks drawn for the fight (spec: the basket). It is the in-fight variation and exploration mechanism:
 * attacks are drawn with weights from their value over the player's learned occupancy, an exploration bonus and a per-attack mood factor,
 * each use removes one copy, and it is rerolled when empty, when nothing covers the player for too long, or after a big state change.
 */
class Basket{
public:
  vector<int> items;
  vector<Double> mood;
  Double sinceCovered = 0;
  Double sinceReroll = 100;

  /**
   * @brief Tells whether the basket has no attacks left.
   *
   * @return `true` if empty.
   */
  bool empty() const{
    return items.empty();
  }

  /**
   * @brief Counts the copies of an attack that are still in the basket.
   *
   * @param Attack Attack index.
   * @return Number of copies.
   */
  int copies(int Attack) const{
    return int(count(items.begin(), items.end(), Attack));
  }

  /**
   * @brief Draws a whole new basket.
   *
   * @param Engine Value engine (gives `V_c(a)` per cell).
   * @param Situation_ Current situation, only its meters, HP and phase are used, the offset is replaced by each cell center.
   * @param Rng Random generator of the enemy.
   */
  void draw(const ValueEngine& Engine, const Situation& Situation_, Random& Rng){
    const EnemyData& Data = *Engine.data;
    const EnemyAi& Ai = Data.ai;
    int NA = int(Data.attacks.size());
    items.clear();
    mood.assign(NA, Double(1));
    for(int a = 0; a < NA; a++)
      mood[a] = Exp(Rng.nextNormal() * Ai.sigmaDraw * Data.attacks[a].wobble);
    keepDrawing(Engine, Situation_, Rng, Ai.basketSize, vector<int>());
    sinceReroll = 0;
    sinceCovered = 0;
    LogInfo("Basket.h", "Basket::draw", "A new basket was drawn.", {MakeVar("size", items.size())});
  }

  /**
   * @brief Removes one copy of an attack that was used.
   *
   * @param Attack Attack index.
   */
  void consume(int Attack){
    auto It = find(items.begin(), items.end(), Attack);
    if(It != items.end())
      items.erase(It);
  }

  /**
   * @brief Advances the reroll clocks and rerolls when a trigger fires: empty basket, no attack covers the player for `rerollAfter` seconds,
   * the player became staggered or the enemy meter is above 0.7. A cooldown stops thrashing; an empty basket waits for it too (that gives the
   * pressure-then-cooldown rhythm of the spec). A reroll keeps the attacks that still have coverage and replaces only the dead ones.
   *
   * @param Dt Time step.
   * @param Engine Value engine.
   * @param S Current situation.
   * @param Rng Random generator.
   * @return `true` if the basket was rerolled.
   */
  bool update(Double Dt, const ValueEngine& Engine, const Situation& S, Random& Rng){
    const EnemyAi& Ai = Engine.data->ai;
    sinceReroll += Dt;
    bool Covered = false;
    for(int A : items)
      if(Engine.attack(A, S).coverage >= Ai.coverageMin)
        Covered = true;
    sinceCovered = Covered ? Double(0) : sinceCovered + Dt;
    bool Big = S.playerMeter.staggered() || S.enemyMeter.value / Ai.staggerMax > 0.7;
    bool Trigger = items.empty() || sinceCovered >= Ai.rerollAfter || Big;
    if(!Trigger || sinceReroll < Ai.rerollCooldown)
      return false;
    if(items.empty() || mood.empty()){
      draw(Engine, S, Rng);
      return true;
    }
    vector<int> Keep;
    for(int A : items)
      if(Engine.attack(A, S).coverage >= Ai.coverageMin)
        Keep.push_back(A);
    items = Keep;
    keepDrawing(Engine, S, Rng, Ai.basketSize, Keep);
    sinceReroll = 0;
    sinceCovered = 0;
    LogInfo("Basket.h", "Basket::update", "The basket was partially rerolled.", {MakeVar("kept", Keep.size()), MakeVar("size", items.size())});
    return true;
  }

private:
  void keepDrawing(const ValueEngine& Engine, const Situation& S, Random& Rng, int Target, const vector<int>& Start){
    const EnemyData& Data = *Engine.data;
    const EnemyAi& Ai = Data.ai;
    int NA = int(Data.attacks.size());
    const ModelStore& Store = *Engine.store;
    vector<Double> Vbar(NA, Double(0));
    Double OccTotal = 0;
    for(int c = 0; c < Store.grid.cells(); c++)
      OccTotal += Store.occupancy[c] + 1;
    for(int c = 0; c < Store.grid.cells(); c++){
      Situation Cell = S;
      Cell.offset = CellCenter(Store.grid, c, Ai.referenceReach);
      Cell.offset.x *= S.facing;
      Cell.playerVelocity = Vector2(0, 0);
      for(int a = 0; a < NA; a++)
        Vbar[a] += (Store.occupancy[c] + 1) / OccTotal * Engine.attack(a, Cell).value;
    }
    Double T0 = Ai.softmaxTau * Ai.referenceDamage;
    vector<Double> Base = Softmax(Vbar, T0 * 2);
    vector<Double> Weight(NA);
    for(int a = 0; a < NA; a++){
      Double N = 0;
      for(int c = 0; c < Store.grid.cells(); c++){
        auto It = Store.tables.find("att:" + Data.attacks[a].name);
        if(It != Store.tables.end())
          N += It->second[c].total();
      }
      Weight[a] = (Base[a] + Ai.explore / Sqrt(N + 1)) * mood[a];
    }
    items = Start;
    while(int(items.size()) < Target){
      vector<Double> W(NA, Double(0));
      bool Any = false;
      for(int a = 0; a < NA; a++){
        int Have = copies(a);
        if(Have >= Ai.basketMaxCopies)
          continue;
        W[a] = Weight[a] * Pow(Ai.basketGamma, Double(Have));
        Any = Any || W[a] > 0;
      }
      if(!Any)
        break;
      items.push_back(Rng.weightedIndex(W));
    }
  }
};
