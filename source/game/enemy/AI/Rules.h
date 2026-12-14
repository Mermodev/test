#pragma once
#include <vector>
#include "../../../lib/Math/Math.h"
#include "AiParams.h"

// --- Parry and defence (spec: Game rules, formally) ---
/**
 * @brief Effective parry window of an attack in frames. An attack with multiplier 0 has window 0, the floor is not applied to it.
 *
 * @param Base Base window of the player in frames (clamped to the campaign limits first).
 * @param Multiplier Parry window multiplier `m` of the attack.
 * @param Rules Player rules with the limits.
 * @return The effective window in frames.
 */
inline Double EffectiveWindow(Double Base, Double Multiplier, const PlayerRules& Rules){
  if(Multiplier <= 0)
    return 0;
  Double B = Clamp(Base, Rules.windowMin, Rules.windowMax);
  return Clamp(B * Multiplier, Rules.floorMin, Rules.floorMax);
}

/**
 * @brief Chance that the enemy parries, for a meter fraction and an HP fraction (`P0 (1 - F x^e) u(h)`, here `u = 1`).
 *
 * @param Ai Enemy parameters.
 * @param X Meter fraction of the enemy, 0 to 1.
 * @return The parry chance.
 */
inline Double ParryChance(const EnemyAi& Ai, Double X){
  return Clamp(Ai.parryP0 * (Double(1) - Ai.parryF * Pow(Clamp(X, Double(0), Double(1)), Ai.parryE)), Double(0), Double(1));
}

inline Double BlockChance(const EnemyAi& Ai, Double X){
  return Clamp(Ai.blockB0 * (Double(1) - Ai.blockFb * Pow(Clamp(X, Double(0), Double(1)), Ai.blockE)), Double(0), Double(1));
}

inline Double Seepage(const EnemyAi& Ai, Double X){
  return Ai.seepageMin + (Ai.seepageMax - Ai.seepageMin) * Pow(Clamp(X, Double(0), Double(1)), Ai.seepageE);
}

/**
 * @brief Scales a parry chance by an attack's multiplier: `1 - (1 - p)^m` (0 for m = 0, p for m = 1, larger below 1 for m = 2).
 *
 * @param P Parry chance.
 * @param Multiplier Parry window multiplier.
 * @return The scaled chance.
 */
inline Double ScaledParry(Double P, Double Multiplier){
  if(Multiplier <= 0)
    return 0;
  return Double(1) - Pow(Double(1) - P, Multiplier);
}

/**
 * @brief Convex stagger potential `Phi(x) = x^q`.
 *
 * @param X Meter fraction.
 * @param Q Exponent, 1.5 to 3.
 * @return The potential.
 */
inline Double StaggerPotential(Double X, Double Q){
  return Pow(Clamp(X, Double(0), Double(1)), Q);
}

// --- Meter decay ---
/**
 * @brief Cumulative decay table `D(delta)` of a stagger meter, sampled every 20 ms, plus its inverse by binary search.
 */
struct DecayTable{
  vector<Double> cumulative;
  Double step = 0.02;
  Double tailRate = 0;

  /**
   * @brief Builds the table by integrating a rate function.
   *
   * @param Rate Function `rate(u)` of the time since the last event.
   * @param Horizon Length of the table in seconds, after it the last rate continues.
   */
  template<typename F>
  void build(F Rate, Double Horizon){
    int N = static_cast<int>((Horizon / step).raw()) + 1;
    cumulative.assign(N + 1, Double(0));
    for(int i = 1; i <= N; i++)
      cumulative[i] = cumulative[i - 1] + (Rate(step * (i - 1)) + Rate(step * i)) * step / 2;
    tailRate = Rate(step * N);
  }

  /**
   * @brief Returns the cumulative decay after `Delta` seconds without events.
   *
   * @param Delta Time in seconds.
   * @return Meter units removed.
   */
  Double at(Double Delta) const{
    if(cumulative.empty() || Delta <= 0)
      return 0;
    Double Pos = Delta / step;
    int Last = static_cast<int>(cumulative.size()) - 1;
    int I = static_cast<int>(Pos.raw());
    if(I >= Last)
      return cumulative[Last] + tailRate * (Delta - step * Last);
    Double Frac = Pos - I;
    return cumulative[I] + (cumulative[I + 1] - cumulative[I]) * Frac;
  }

  /**
   * @brief Returns the time needed to cool by an amount (inverse of `at`), infinite when the tail rate is zero and the table is too short.
   *
   * @param Amount Meter units.
   * @return Time in seconds.
   */
  Double inverse(Double Amount) const{
    if(Amount <= 0)
      return 0;
    int Lo = 0;
    int Hi = static_cast<int>(cumulative.size()) - 1;
    if(cumulative[Hi] < Amount)
      return tailRate > 0 ? step * Hi + (Amount - cumulative[Hi]) / tailRate : Double(1e9);
    while(Hi - Lo > 1){
      int Mid = (Lo + Hi) / 2;
      if(cumulative[Mid] < Amount)
        Lo = Mid;
      else
        Hi = Mid;
    }
    Double Span = cumulative[Hi] - cumulative[Lo];
    return step * Lo + (Span > 0 ? step * (Amount - cumulative[Lo]) / Span : Double(0));
  }
};

/**
 * @brief Decay table of the player's inverse half-life curve `r(u) = rMax min(1, u/T)^q`.
 *
 * @param Rules Player rules.
 * @return The table.
 */
inline DecayTable PlayerDecayTable(const PlayerRules& Rules){
  DecayTable Table;
  Table.build([&](Double U){
    return Rules.decayRMax * Pow(Min(Double(1), U / Rules.decayT), Rules.decayQ);
  }, Rules.decayT * 4);
  return Table;
}

/**
 * @brief Decay table of an enemy's authored rate curve (linear between control points).
 *
 * @param Ai Enemy parameters with `decayRate`.
 * @return The table.
 */
inline DecayTable EnemyDecayTable(const EnemyAi& Ai){
  DecayTable Table;
  Table.build([&](Double U){
    return Ai.decayRate.linearAt(U);
  }, Ai.decayRate.points.empty() ? Double(1) : Ai.decayRate.points.back().first * 2 + 1);
  return Table;
}

/**
 * @brief Decay-aware gain of the stagger potential if an event adding `Delta` happens, compared with no event (spec eq. `dPhi_eff`).
 *
 * @param Mu Current meter value.
 * @param Tau Seconds since the last event on this meter.
 * @param Delta Meter units the event would add.
 * @param Cap Largest value the meter may reach through this event.
 * @param Dt Time until the value is judged.
 * @param Table Decay table of this meter.
 * @param MuMax Meter maximum.
 * @param Q Potential exponent.
 * @return The potential difference, never negative.
 */
inline Double DeltaPhiEffective(Double Mu, Double Tau, Double Delta, Double Cap, Double Dt, const DecayTable& Table, Double MuMax, Double Q){
  Double With = Max(Double(0), Min(Mu + Delta, Cap) - Table.at(Dt));
  Double Without = Max(Double(0), Mu - (Table.at(Tau + Dt) - Table.at(Tau)));
  return Max(Double(0), StaggerPotential(With / MuMax, Q) - StaggerPotential(Without / MuMax, Q));
}

// --- Stagger meter ---
/**
 * @brief A stagger meter with its decay clock and stun timer, the same rules for the player and the enemy.
 */
struct Meter{
  Double value = 0;
  Double tau = 0;
  Double stun = 0;

  /**
   * @brief Tells whether the owner is staggered (cannot act).
   *
   * @return `true` while the stun lasts.
   */
  bool staggered() const{
    return stun > 0;
  }

  /**
   * @brief Adds stagger. Reaching the maximum starts the stun, `Cap` can keep a parry from doing that. Any event restarts the decay clock.
   *
   * @param Amount Meter units to add.
   * @param Max Meter maximum.
   * @param Duration Stun duration when the maximum is reached.
   * @param Cap Largest value allowed, usually `Max`, or `Max - 1` for a parry on the player.
   */
  void add(Double Amount, Double MaxValue, Double Duration, Double Cap){
    if(staggered())
      return;
    value = Min(value + Amount, Cap);
    tau = 0;
    if(value >= MaxValue){
      value = MaxValue;
      stun = Duration;
    }
  }

  /**
   * @brief Advances time: decays the meter after the delay and counts the stun down. When the stun ends the meter is reset.
   *
   * @param Dt Time step.
   * @param Table Decay table.
   * @param ResetValue Meter value after a stagger (`resetFraction * max`).
   */
  void tick(Double Dt, const DecayTable& Table, Double ResetValue){
    if(stun > 0){
      stun -= Dt;
      if(stun <= 0){
        stun = 0;
        value = ResetValue;
        tau = 0;
      }
      return;
    }
    value = Max(Double(0), value - (Table.at(tau + Dt) - Table.at(tau)));
    tau += Dt;
  }
};
