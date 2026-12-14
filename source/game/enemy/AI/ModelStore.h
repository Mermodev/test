#pragma once
#include <array>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "../../../lib/Math/Math.h"
#include "AiParams.h"
#include "CellMapper.h"

// --- Observations ---
/**
 * @brief How the player answered an attack (spec: reply classes).
 */
enum Reply{
  ReplyParry = 0,
  ReplyBlock = 1,
  ReplyDodge = 2,
  ReplyCounter = 3,
  ReplyNone = 4,
  ReplyCount = 5
};

/**
 * @brief How an attack ended.
 */
enum class Outcome{
  Hit,
  Blocked,
  Parried,
  Dodged
};

/**
 * @brief One decision-eligible observation of the fight log: the player could act, and the attack resolved or was answered.
 */
struct Observation{
  string attackKey;
  string familyKey;
  CellWeights cells;
  int reply = ReplyNone;
  bool hasParryError = false;
  Double parryError = 0;
  Outcome outcome = Outcome::Dodged;
  bool exposed = false;
  bool punished = false;
  Double punishDamage = 0;
};

/**
 * @brief Everything one fight leaves behind for `ModelStore::commit`: replies, where the player stood, and its attack starts.
 */
struct FightLog{
  vector<Observation> replies;
  vector<pair<CellWeights, Double>> occupancy;
  vector<pair<CellWeights, int>> attackStarts;
  Double playerAttackDamage = 0;
  int playerAttackCount = 0;
  Double gapSum = 0;
  int gapCount = 0;

  bool empty() const{
    return replies.empty() && occupancy.empty() && attackStarts.empty();
  }
};

/**
 * @brief The result of reading the learned replies at a position.
 */
struct ReplyRead{
  array<Double, ReplyCount> p = {0, 0, 0, 0, 0};
  Double punish = 0;
  Double n = 0;
};

// --- Tables ---
struct CellStats{
  array<Double, ReplyCount> reply = {0, 0, 0, 0, 0};
  array<Double, 2> punish = {0, 0};

  Double total() const{
    Double Sum = 0;
    for(const Double& V : reply)
      Sum += V;
    return Sum;
  }
};

// --- Model store ---
/**
 * @brief What the enemy has learned about the player, shared by all enemies of a type (spec: the player profile).
 * Counts with a prior, soft cell weights, hierarchical back-off (global, family, attack), timing skill, forgetting at commit.
 * It is only changed by `commit` between fights; during a fight the enemy reads it.
 */
class ModelStore{
public:
  CellGrid grid;
  Double playerBaseWindow = 10;
  Double referenceDamage = 15;
  Double forgetting = 0.9;
  Double priorStrength = 5;
  array<Double, ReplyCount> prior = {0.15, 0.15, 0.2, 0.1, 0.4};
  Double priorPunish = 0.3;
  int fights = 0;
  array<Double, ReplyCount> globalReply = {0, 0, 0, 0, 0};
  array<Double, 2> globalPunish = {0, 0};
  Double punishDamageSum = 0;
  Double punishDamageCount = 0;
  Double attackDamageSum = 0;
  Double attackDamageCount = 0;
  vector<Double> occupancy;
  vector<Double> aggressionStarts;
  vector<Double> aggressionSeconds;
  vector<array<Double, 4>> attackMix;
  vector<pair<Double, int>> timing;
  unordered_map<string, vector<CellStats>> tables;

  /**
   * @brief Builds an empty store.
   *
   * @param _grid Cell grid.
   * @param Ai Enemy parameters (prior strength, forgetting, reference damage).
   */
  explicit ModelStore(const CellGrid& _grid = CellGrid(), const EnemyAi& Ai = EnemyAi()) : grid(_grid){
    forgetting = Ai.forgetting;
    priorStrength = Ai.priorStrength;
    referenceDamage = Ai.referenceDamage;
    reset();
  }

  /**
   * @brief Forgets everything (a new player profile).
   */
  void reset(){
    fights = 0;
    globalReply = {0, 0, 0, 0, 0};
    globalPunish = {0, 0};
    punishDamageSum = punishDamageCount = attackDamageSum = attackDamageCount = 0;
    occupancy.assign(grid.cells(), Double(0));
    aggressionStarts.assign(grid.cells(), Double(0));
    aggressionSeconds.assign(grid.cells(), Double(0));
    attackMix.assign(grid.cells(), array<Double, 4>{0, 0, 0, 0});
    timing.clear();
    tables.clear();
  }

  // --- Reading ---
  /**
   * @brief Global reply frequencies with the designer prior: `(c + k pi) / (sum c + k)`.
   *
   * @return The five probabilities.
   */
  array<Double, ReplyCount> globalFrequencies() const{
    array<Double, ReplyCount> Out;
    Double Sum = 0;
    for(const Double& V : globalReply)
      Sum += V;
    for(int r = 0; r < ReplyCount; r++)
      Out[r] = (globalReply[r] + priorStrength * prior[r]) / (Sum + priorStrength);
    return Out;
  }

  Double globalPunishRate() const{
    return (globalPunish[0] + priorStrength * priorPunish) / (globalPunish[0] + globalPunish[1] + priorStrength);
  }

  /**
   * @brief Mean damage of the player's punishes (prior 10 HP with weight 3).
   *
   * @return Damage in HP.
   */
  Double punishDamage() const{
    return (punishDamageSum + 10 * 3) / (punishDamageCount + 3);
  }

  /**
   * @brief Mean damage of the player's attacks (prior 15 with weight 3).
   *
   * @return Damage in HP.
   */
  Double playerDamage() const{
    return (attackDamageSum + 15 * 3) / (attackDamageCount + 3);
  }

  /**
   * @brief Soft read of the learned replies of an attack at a position, with back-off attack -> family -> global.
   *
   * @param AttackKey Key of the attack (its name).
   * @param FamilyKey Family of the attack, empty for none.
   * @param Weights Soft cell weights of the position.
   * @return Reply frequencies, punish rate and effective count `n`.
   */
  ReplyRead read(const string& AttackKey, const string& FamilyKey, const CellWeights& Weights) const{
    ReplyRead Out;
    array<Double, ReplyCount> Glob = globalFrequencies();
    Double GlobPunish = globalPunishRate();
    auto A = tables.find("att:" + AttackKey);
    auto F = FamilyKey.empty() ? tables.end() : tables.find("fam:" + FamilyKey);
    for(const auto& W : Weights.w){
      array<Double, ReplyCount> Fam = Glob;
      Double FamPunish = GlobPunish;
      if(F != tables.end())
        blend(F->second[W.first], priorStrength, Glob, GlobPunish, Fam, FamPunish);
      array<Double, ReplyCount> Att = Fam;
      Double AttPunish = FamPunish;
      Double N = 0;
      if(A != tables.end()){
        blend(A->second[W.first], priorStrength, Fam, FamPunish, Att, AttPunish);
        N = A->second[W.first].total();
      }
      for(int r = 0; r < ReplyCount; r++)
        Out.p[r] += W.second * Att[r];
      Out.punish += W.second * AttPunish;
      Out.n += W.second * N;
    }
    if(Weights.w.empty()){
      Out.p = Glob;
      Out.punish = GlobPunish;
    }
    return Out;
  }

  /**
   * @brief Parry success probability `s(w)` for a window in frames, from the recorded timing errors with a Beta(1, 1) prior. `s(0) = 0`.
   *
   * @param Window Effective window in frames.
   * @return Success probability.
   */
  Double skill(Double Window) const{
    if(Window <= 0)
      return 0;
    Double Good = 1;
    Double Total = 2;
    for(const auto& E : timing){
      Double Wgt = Pow(forgetting, Double(fights - E.second));
      Total += Wgt;
      if(Abs(E.first) < Window / 2)
        Good += Wgt;
    }
    return Good / Total;
  }

  /**
   * @brief Aggression rate (attack starts per second) at a position.
   *
   * @param Weights Soft cell weights.
   * @return Attacks per second, with a weak prior of 0.5 per second.
   */
  Double aggression(const CellWeights& Weights) const{
    Double Starts = 0;
    Double Seconds = 0;
    for(const auto& W : Weights.w){
      Starts += W.second * aggressionStarts[W.first];
      Seconds += W.second * aggressionSeconds[W.first];
    }
    return (Starts + 0.5 * 2) / (Seconds + 2);
  }

  /**
   * @brief Probability that the player starts an attack within `H` seconds at a position, `1 - exp(-lambda H)`.
   *
   * @param Weights Soft cell weights.
   * @param H Horizon in seconds.
   * @return The probability.
   */
  Double playerAttackProbability(const CellWeights& Weights, Double H) const{
    return Double(1) - Exp(-aggression(Weights) * H);
  }

  /**
   * @brief Shares of the player's attack multiplier bins (m = 0, <= 0.6, <= 1.0, > 1.0) at a position.
   *
   * @param Weights Soft cell weights.
   * @return Four shares that sum to 1.
   */
  array<Double, 4> mixAt(const CellWeights& Weights) const{
    array<Double, 4> Sum = {1, 1, 2, 1};
    for(const auto& W : Weights.w)
      for(int b = 0; b < 4; b++)
        Sum[b] += W.second * attackMix[W.first][b];
    Double Total = Sum[0] + Sum[1] + Sum[2] + Sum[3];
    for(Double& S : Sum)
      S /= Total;
    return Sum;
  }

  /**
   * @brief Effective observation count of the whole profile, used for the confidence feature.
   *
   * @return Total reply count.
   */
  Double totalObservations() const{
    Double Sum = 0;
    for(const Double& V : globalReply)
      Sum += V;
    return Sum;
  }

  /**
   * @brief Builds the 22 profile features `phi` for the decision network (spec table "Profile features").
   *
   * @param Weights Soft cell weights of the player's position.
   * @return 22 numbers, roughly in 0..1.
   */
  vector<Double> profile(const CellWeights& Weights) const{
    vector<Double> P(22, Double(0));
    array<Double, ReplyCount> G = globalFrequencies();
    for(int r = 0; r < ReplyCount; r++)
      P[r] = G[r];
    P[5] = globalPunishRate();
    P[6] = Clamp(punishDamage() / referenceDamage, Double(0), Double(2)) / 2;
    vector<Double> Abs_;
    Double Signed = 0;
    for(const auto& E : timing){
      Abs_.push_back(Abs(E.first));
      Signed += E.first;
    }
    sort(Abs_.begin(), Abs_.end());
    auto Quantile = [&](Double Q){
      return Abs_.empty() ? Double(0) : Abs_[min<size_t>(Abs_.size() - 1, static_cast<size_t>((Q * Double(Abs_.size() - 1) + 0.5).raw()))];
    };
    P[7] = Quantile(Double(0.5)) / 10;
    P[8] = (Quantile(Double(0.75)) - Quantile(Double(0.25))) / 10;
    P[9] = Abs_.empty() ? Double(0) : Clamp(Signed / Double(Abs_.size()) / 10, Double(-1), Double(1));
    P[10] = skill(3);
    P[11] = skill(6);
    P[12] = skill(10);
    Double LambdaRef = 1;
    P[13] = Min(Double(1), aggression(Weights) / LambdaRef);
    Double GlobStarts = 0, GlobSeconds = 0;
    for(int c = 0; c < grid.cells(); c++){
      GlobStarts += aggressionStarts[c];
      GlobSeconds += aggressionSeconds[c];
    }
    P[14] = Min(Double(1), ((GlobStarts + 1) / (GlobSeconds + 2)) / LambdaRef);
    P[15] = playerAttackProbability(Weights, 0.5);
    array<Double, 4> Mix = mixAt(Weights);
    for(int b = 0; b < 4; b++)
      P[16 + b] = Mix[b];
    P[20] = Min(Double(1), Log(Double(1) + totalObservations()) / Log(Double(201)));
    P[21] = Clamp(playerBaseWindow, Double(4), Double(16)) / 16;
    return P;
  }

  // --- Committing ---
  /**
   * @brief Commits the log of a finished fight: `c <- rho c + omega l` for every table that received data (lazy forgetting), appends and trims
   * the timing errors, updates occupancy, aggression, attack mix and the global tables. Run it between fights, never in the middle of one.
   *
   * @param Log The fight log (eligible observations only).
   * @param EnemyDied `true` when the enemy died (weight 1), `false` when the player died.
   * @param Crowd Number of enemies that commit together after a player death (weight `1/sqrt(N)`).
   */
  void commit(const FightLog& Log, bool EnemyDied, int Crowd = 1){
    if(Log.empty()){
      LogWarning("ModelStore.h", "ModelStore::commit", "The fight log was empty, nothing was learned.");
      return;
    }
    Double Omega = EnemyDied ? Double(1) : Double(1) / Sqrt(Double(Max(1, Crowd)));
    fights++;
    unordered_map<string, vector<CellStats>> Delta;
    CellStats GlobalDelta;
    for(const Observation& O : Log.replies){
      for(const string& Key : {"att:" + O.attackKey, string(O.familyKey.empty() ? "" : "fam:" + O.familyKey)}){
        if(Key.empty())
          continue;
        auto It = Delta.find(Key);
        if(It == Delta.end())
          It = Delta.emplace(Key, vector<CellStats>(grid.cells())).first;
        for(const auto& W : O.cells.w){
          It->second[W.first].reply[O.reply] += W.second;
          if(O.exposed)
            It->second[W.first].punish[O.punished ? 0 : 1] += W.second;
        }
      }
      GlobalDelta.reply[O.reply] += 1;
      if(O.exposed)
        GlobalDelta.punish[O.punished ? 0 : 1] += 1;
      if(O.punished){
        punishDamageSum += O.punishDamage;
        punishDamageCount += 1;
      }
      if(O.hasParryError){
        timing.push_back({O.parryError, fights});
        if(timing.size() > 100)
          timing.erase(timing.begin());
      }
    }
    for(auto& Entry : Delta){
      vector<CellStats>& Table = tables.emplace(Entry.first, vector<CellStats>(grid.cells())).first->second;
      for(int c = 0; c < grid.cells(); c++){
        bool Touched = Entry.second[c].total() > 0 || Entry.second[c].punish[0] + Entry.second[c].punish[1] > 0;
        if(!Touched)
          continue;
        for(int r = 0; r < ReplyCount; r++)
          Table[c].reply[r] = forgetting * Table[c].reply[r] + Omega * Entry.second[c].reply[r];
        for(int i = 0; i < 2; i++)
          Table[c].punish[i] = forgetting * Table[c].punish[i] + Omega * Entry.second[c].punish[i];
      }
    }
    for(int r = 0; r < ReplyCount; r++)
      globalReply[r] = forgetting * globalReply[r] + Omega * GlobalDelta.reply[r];
    for(int i = 0; i < 2; i++)
      globalPunish[i] = forgetting * globalPunish[i] + Omega * GlobalDelta.punish[i];
    for(int c = 0; c < grid.cells(); c++){
      occupancy[c] *= forgetting;
      aggressionStarts[c] *= forgetting;
      aggressionSeconds[c] *= forgetting;
      for(Double& V : attackMix[c])
        V *= forgetting;
    }
    for(const auto& O : Log.occupancy)
      for(const auto& W : O.first.w){
        occupancy[W.first] += Omega * W.second * O.second;
        aggressionSeconds[W.first] += Omega * W.second * O.second;
      }
    for(const auto& S : Log.attackStarts)
      for(const auto& W : S.first.w){
        aggressionStarts[W.first] += Omega * W.second;
        attackMix[W.first][S.second] += Omega * W.second;
      }
    attackDamageSum += Omega * Log.playerAttackDamage;
    attackDamageCount += Omega * Log.playerAttackCount;
    LogInfo("ModelStore.h", "ModelStore::commit", "Fight committed.", {MakeVar("fights", fights), MakeVar("replies", Log.replies.size()), MakeVar("omega", Omega), DEBUG_VAR(EnemyDied)});
  }

  // --- Saving ---
  /**
   * @brief Writes the store as readable text (the development format of the spec's save file).
   *
   * @param Path File to write.
   * @return `true` on success.
   */
  bool save(const string& Path) const{
    ofstream File(Path);
    if(!File){
      LogError("ModelStore.h", "ModelStore::save", "Cannot write the profile file.", {DEBUG_VAR(Path)});
      return false;
    }
    File.precision(17);
    File << "version 4\nfights " << fights << "\ncells " << grid.cells() << "\n";
    File << "global";
    for(const Double& V : globalReply)
      File << ' ' << V.raw();
    File << ' ' << globalPunish[0].raw() << ' ' << globalPunish[1].raw() << ' ' << punishDamageSum.raw() << ' ' << punishDamageCount.raw() << ' ' << attackDamageSum.raw() << ' ' << attackDamageCount.raw() << "\n";
    for(int c = 0; c < grid.cells(); c++){
      File << "cell " << c << ' ' << occupancy[c].raw() << ' ' << aggressionStarts[c].raw() << ' ' << aggressionSeconds[c].raw();
      for(const Double& V : attackMix[c])
        File << ' ' << V.raw();
      File << "\n";
    }
    for(const auto& E : timing)
      File << "timing " << E.first.raw() << ' ' << E.second << "\n";
    for(const auto& T : tables)
      for(int c = 0; c < grid.cells(); c++){
        File << "table " << T.first << ' ' << c;
        for(const Double& V : T.second[c].reply)
          File << ' ' << V.raw();
        File << ' ' << T.second[c].punish[0].raw() << ' ' << T.second[c].punish[1].raw() << "\n";
      }
    return true;
  }

  /**
   * @brief Reads a file written by `save`. The store is unchanged when the file is bad.
   *
   * @param Path File to read.
   * @return `true` on success.
   */
  bool load(const string& Path){
    ifstream File(Path);
    if(!File){
      LogWarning("ModelStore.h", "ModelStore::load", "No profile file, starting with an empty profile.", {DEBUG_VAR(Path)});
      return false;
    }
    File.close();
    return loadRest(Path);
  }

private:
  static void blend(const CellStats& Stats, Double K, const array<Double, ReplyCount>& Parent, Double ParentPunish, array<Double, ReplyCount>& Out, Double& OutPunish){
    Double Sum = Stats.total();
    for(int r = 0; r < ReplyCount; r++)
      Out[r] = (Stats.reply[r] + K * Parent[r]) / (Sum + K);
    OutPunish = (Stats.punish[0] + K * ParentPunish) / (Stats.punish[0] + Stats.punish[1] + K);
  }

  bool loadRest(const string& Path){
    ifstream File(Path);
    ModelStore Fresh(grid);
    Fresh.forgetting = forgetting;
    Fresh.priorStrength = priorStrength;
    Fresh.referenceDamage = referenceDamage;
    string Word;
    while(File >> Word){
      if(Word == "version" || Word == "cells"){
        int Skip;
        File >> Skip;
      }
      else if(Word == "fights")
        File >> Fresh.fights;
      else if(Word == "global"){
        double V[11];
        for(int i = 0; i < 11; i++)
          File >> V[i];
        for(int r = 0; r < ReplyCount; r++)
          Fresh.globalReply[r] = V[r];
        Fresh.globalPunish = {Double(V[5]), Double(V[6])};
        Fresh.punishDamageSum = V[7];
        Fresh.punishDamageCount = V[8];
        Fresh.attackDamageSum = V[9];
        Fresh.attackDamageCount = V[10];
      }
      else if(Word == "cell"){
        int C;
        double V[7];
        File >> C;
        for(int i = 0; i < 7; i++)
          File >> V[i];
        if(C < 0 || C >= grid.cells())
          return false;
        Fresh.occupancy[C] = V[0];
        Fresh.aggressionStarts[C] = V[1];
        Fresh.aggressionSeconds[C] = V[2];
        for(int b = 0; b < 4; b++)
          Fresh.attackMix[C][b] = V[3 + b];
      }
      else if(Word == "timing"){
        double E;
        int F;
        File >> E >> F;
        Fresh.timing.push_back({Double(E), F});
      }
      else if(Word == "table"){
        string Key;
        int C;
        double V[7];
        File >> Key >> C;
        for(int i = 0; i < 7; i++)
          File >> V[i];
        if(C < 0 || C >= grid.cells())
          return false;
        vector<CellStats>& T = Fresh.tables.emplace(Key, vector<CellStats>(grid.cells())).first->second;
        for(int r = 0; r < ReplyCount; r++)
          T[C].reply[r] = V[r];
        T[C].punish = {Double(V[5]), Double(V[6])};
      }
      else{
        LogError("ModelStore.h", "ModelStore::load", "Unknown line in the profile file.", {DEBUG_VAR(Word)});
        return false;
      }
    }
    *this = Fresh;
    LogInfo("ModelStore.h", "ModelStore::load", "Profile loaded.", {MakeVar("fights", fights), DEBUG_VAR(Path)});
    return true;
  }
};
