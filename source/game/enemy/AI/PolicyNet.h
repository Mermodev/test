#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <vector>
#include "../../../lib/Math/Math.h"
#include "ValueEngine.h"

// --- Sizes ---
inline constexpr int NetStateSize = 30;
inline constexpr int NetProfileSize = 22;
inline constexpr int NetActionSize = 28;
inline constexpr int NetContextSize = NetStateSize + NetProfileSize;

// --- Candidates ---
/**
 * @brief Kind of a candidate action. Guard is a wait with the guard up.
 */
enum class CandidateKind{
  Attack,
  Move,
  Wait,
  Guard
};

/**
 * @brief One thing the enemy may do: an attack or a movement (by index into the enemy data), or waiting.
 */
struct Candidate{
  CandidateKind kind = CandidateKind::Wait;
  int index = -1;

  bool operator==(const Candidate& Other) const{
    return kind == Other.kind && index == Other.index;
  }
};

// --- Feature builders ---
/**
 * @brief Builds the 30 state features (spec table "State features").
 *
 * @param S Situation.
 * @param Data Enemy data.
 * @param Rules Player rules.
 * @return 30 numbers, normalized to roughly 0..1 or -1..1.
 */
inline vector<float> BuildStateFeatures(const Situation& S, const EnemyData& Data, const PlayerRules& Rules){
  vector<float> F(NetStateSize, 0.0f);
  const EnemyAi& Ai = Data.ai;
  Double Dist = S.offset.length();
  F[0] = static_cast<float>((Min(Dist / Ai.referenceReach, Double(3)) / 3).raw());
  Double Angle = RelativeAngle(S.offset, S.facing);
  F[1] = static_cast<float>(Cos(Angle).raw());
  F[2] = static_cast<float>(Sin(Angle).raw());
  Double VRef = 260;
  Vector2 Dir = Dist > 1e-6 ? S.offset / Dist : Vector2(1, 0);
  Double Radial = -(S.playerVelocity.x * Dir.x + S.playerVelocity.y * Dir.y);
  Double Tangent = S.playerVelocity.x * -Dir.y + S.playerVelocity.y * Dir.x;
  F[3] = static_cast<float>(Clamp(Radial / VRef, Double(-1), Double(1)).raw());
  F[4] = static_cast<float>(Clamp(Tangent / VRef, Double(-1), Double(1)).raw());
  F[5 + static_cast<int>(S.phase)] = 1.0f;
  F[11] = static_cast<float>(Min(S.phaseRemaining, Double(1)).raw());
  F[12] = static_cast<float>(S.playerHp.raw());
  F[13] = static_cast<float>(S.enemyHp.raw());
  F[14] = static_cast<float>((S.playerMeter.value / Rules.staggerMax).raw());
  F[15] = static_cast<float>((S.enemyMeter.value / Ai.staggerMax).raw());
  F[16] = S.playerMeter.staggered() ? 1.0f : 0.0f;
  F[17] = static_cast<float>((S.playerMeter.stun / Rules.staggerDuration).raw());
  F[18 + Clamp(S.enemyPhase, 0, 4)] = 1.0f;
  F[23] = static_cast<float>(Min(S.enemyPhaseRemaining, Double(1)).raw());
  F[24] = static_cast<float>((Min(S.playerSinceAttack, Double(2)) / 2).raw());
  F[25] = static_cast<float>((Min(S.enemySinceAttack, Double(2)) / 2).raw());
  F[26] = static_cast<float>(Ai.aCurve.at(S.enemyHp * 100).raw());
  F[27] = static_cast<float>(Ai.cCurve.at(S.enemyHp * 100).raw());
  F[28] = static_cast<float>(Min(S.playerMeter.tau / Rules.decayT, Double(2)).raw());
  F[29] = static_cast<float>(Min(S.enemyMeter.tau / 3, Double(2)).raw());
  return F;
}

/**
 * @brief Builds the 28 features of one candidate (spec table "Action features").
 *
 * @param C The candidate.
 * @param Eval Evaluation of the attack (ignored for other kinds).
 * @param Data Enemy data.
 * @param Copies Copies of this attack left in the basket divided by `maxCopies`.
 * @param Repetition Repetition score of this attack.
 * @return 28 numbers.
 */
inline vector<float> BuildActionFeatures(const Candidate& C, const Evaluation& Eval, const EnemyData& Data, Double Copies, Double Repetition){
  vector<float> F(NetActionSize, 0.0f);
  const EnemyAi& Ai = Data.ai;
  F[static_cast<int>(C.kind)] = 1.0f;
  if(C.kind == CandidateKind::Attack){
    const EnemyAttackData& A = Data.attacks[C.index];
    AABB Box = A.hitbox.bounds();
    Double Reach = Box.max.x;
    F[4] = static_cast<float>((A.damage / Ai.referenceDamage).raw());
    F[5] = static_cast<float>(A.parryMultiplier.raw());
    F[6] = static_cast<float>((Reach / Ai.referenceReach).raw());
    F[7] = static_cast<float>((Min(Double(1), Atan2(Box.height() / 2, Max(Reach, Double(1))) * 2 / Double(6.283185307179586))).raw());
    F[8] = static_cast<float>(A.windup.raw());
    F[9] = static_cast<float>(A.active.raw());
    F[10] = static_cast<float>(A.recovery.raw());
    F[11] = static_cast<float>((A.staggerBlock / 100).raw());
    F[12] = static_cast<float>((A.staggerParry / 100).raw());
    F[13] = static_cast<float>((A.parryRecoil / 100).raw());
    F[14] = static_cast<float>(Eval.coverage.raw());
    F[15] = static_cast<float>(Min(Eval.timeToReach, Double(1)).raw());
    for(int r = 0; r < 4; r++)
      F[19 + r] = static_cast<float>(Eval.read.p[r].raw());
    F[23] = static_cast<float>(Eval.read.punish.raw());
    F[24] = static_cast<float>(Eval.parrySuccess.raw());
    F[25] = static_cast<float>(Min(Eval.confidence, Double(1)).raw());
    F[26] = static_cast<float>(Copies.raw());
    F[27] = static_cast<float>(Repetition.raw());
  }
  else if(C.kind == CandidateKind::Move){
    const EnemyMoveData& M = Data.moves[C.index];
    F[16] = static_cast<float>((M.radial / Ai.referenceReach).raw());
    F[17] = static_cast<float>((M.tangential / Ai.referenceReach).raw());
    F[18] = static_cast<float>(M.duration.raw());
  }
  return F;
}

// --- Output ---
/**
 * @brief Result of one network pass: a score per candidate (HP points), the intent probabilities (attack, wait, reposition) and the predicted attack probability.
 */
struct NetOutput{
  vector<float> score;
  float intent[3] = {1.0f / 3, 1.0f / 3, 1.0f / 3};
  float pAttack = 0.5f;
};

// --- Network ---
/**
 * @brief The decision network of the spec, evaluated by hand (no framework): context encoder, shared action encoder, scorer, intent head and auxiliary head.
 * 20165 float32 weights in the order `W1 b1 W2 b2 Wa ba W3 b3 W4 b4 W5 b5 W6 b6 W7 b7 W8 b8 W9 b9`, each `W[out][in]` row-major.
 * The weights are frozen during play. When they are missing or any output is not a number, `usable()` is false and the AI runs on the value engine alone.
 */
class PolicyNet{
public:
  static constexpr int WeightCount = 20165;
  vector<float> weights;
  bool valid = false;

  /**
   * @brief Tells whether the network can be used (weights loaded and every output of the last pass was a number).
   *
   * @return `true` if usable.
   */
  bool usable() const{
    return valid && int(weights.size()) == WeightCount;
  }

  /**
   * @brief Fills the weights with small random values (He initialisation), for tests and as the start of training.
   *
   * @param Seed Seed of the generator.
   */
  void randomize(uint64_t Seed){
    Random Rng(Seed);
    weights.assign(WeightCount, 0.0f);
    size_t Pos = 0;
    for(const Layer& L : layers()){
      Double Scale = Sqrt(Double(2) / Double(L.in));
      for(int i = 0; i < L.out * L.in; i++)
        weights[Pos++] = static_cast<float>((Rng.normal(Double(0), Double(1)) * Scale).raw());
      Pos += L.out;
    }
    valid = true;
  }

  /**
   * @brief Loads a weight file: `"EAIN"`, version u32, dims (30, 22, 28) as u32, then 20165 float32 values.
   *
   * @param Path File to read.
   * @return `true` on success. On failure the network is marked unusable.
   */
  bool load(const string& Path){
    valid = false;
    ifstream File(Path, ios::binary);
    if(!File){
      LogWarning("PolicyNet.h", "PolicyNet::load", "No network file, the analytic engine is used alone.", {DEBUG_VAR(Path)});
      return false;
    }
    char Magic[4];
    uint32_t Header[4];
    File.read(Magic, 4);
    File.read(reinterpret_cast<char*>(Header), sizeof(Header));
    if(!File || memcmp(Magic, "EAIN", 4) != 0 || Header[1] != NetStateSize || Header[2] != NetProfileSize || Header[3] != NetActionSize){
      LogError("PolicyNet.h", "PolicyNet::load", "The network file has a wrong header.", {DEBUG_VAR(Path)});
      return false;
    }
    weights.assign(WeightCount, 0.0f);
    File.read(reinterpret_cast<char*>(weights.data()), WeightCount * sizeof(float));
    if(!File){
      LogError("PolicyNet.h", "PolicyNet::load", "The network file is too short.", {DEBUG_VAR(Path)});
      return false;
    }
    valid = true;
    LogInfo("PolicyNet.h", "PolicyNet::load", "Network loaded.", {DEBUG_VAR(Path)});
    return true;
  }

  /**
   * @brief Writes the weights in the format `load` reads.
   *
   * @param Path File to write.
   * @return `true` on success.
   */
  bool save(const string& Path) const{
    ofstream File(Path, ios::binary);
    if(!File || !usable()){
      LogError("PolicyNet.h", "PolicyNet::save", "Cannot write the network file.", {DEBUG_VAR(Path)});
      return false;
    }
    uint32_t Header[4] = {1, NetStateSize, NetProfileSize, NetActionSize};
    File.write("EAIN", 4);
    File.write(reinterpret_cast<const char*>(Header), sizeof(Header));
    File.write(reinterpret_cast<const char*>(weights.data()), WeightCount * sizeof(float));
    return bool(File);
  }

  /**
   * @brief Runs the network once per decision.
   *
   * @param State The 30 state features.
   * @param Profile The 22 profile features.
   * @param Actions One 28 feature vector per candidate.
   * @return The output. If any value is not a number, `valid` is cleared and the output holds neutral values.
   */
  NetOutput forward(const vector<float>& State, const vector<float>& Profile, const vector<vector<float>>& Actions){
    NetOutput Out;
    Out.score.assign(Actions.size(), 0.0f);
    if(!usable())
      return Out;
    vector<float> X(State);
    X.insert(X.end(), Profile.begin(), Profile.end());
    vector<float> H1 = dense(0, X, true);
    vector<float> Hc = dense(1, H1, true);
    float Max_ = -1e30f, Sum = 0;
    for(size_t i = 0; i < Actions.size(); i++){
      vector<float> Ha = dense(2, Actions[i], true);
      vector<float> Z(Hc);
      Z.insert(Z.end(), Ha.begin(), Ha.end());
      vector<float> U = dense(3, Z, true);
      vector<float> G = dense(4, U, true);
      Out.score[i] = 10.0f * dense(5, G, false)[0];
      Max_ = max(Max_, Out.score[i]);
      Sum += Out.score[i];
    }
    vector<float> Q(Hc);
    Q.push_back(Actions.empty() ? 0.0f : Max_ / 10);
    Q.push_back(Actions.empty() ? 0.0f : Sum / Actions.size() / 10);
    Q.push_back(Actions.size() / 12.0f);
    Q.push_back(Profile[15]);
    vector<float> L = dense(7, dense(6, Q, true), false);
    float Top = max(L[0], max(L[1], L[2]));
    float E[3] = {expf(L[0] - Top), expf(L[1] - Top), expf(L[2] - Top)};
    float Total = E[0] + E[1] + E[2];
    for(int i = 0; i < 3; i++)
      Out.intent[i] = E[i] / Total;
    Out.pAttack = 1.0f / (1.0f + expf(-dense(9, dense(8, Hc, true), false)[0]));
    bool Finite = isfinite(Out.pAttack) && isfinite(Out.intent[0]) && isfinite(Out.intent[1]) && isfinite(Out.intent[2]);
    for(float V : Out.score)
      Finite = Finite && isfinite(V);
    if(!Finite){
      LogError("PolicyNet.h", "PolicyNet::forward", "The network produced a value that is not a number, the analytic engine takes over.");
      valid = false;
      return NetOutput();
    }
    return Out;
  }

  struct Layer{
    int out;
    int in;
  };

  static const vector<Layer>& layers(){
    static const vector<Layer> L = {{64, 52}, {64, 64}, {32, 28}, {64, 96}, {32, 64}, {1, 32}, {32, 68}, {3, 32}, {16, 64}, {1, 16}};
    return L;
  }

  static size_t offset(int Index){
    size_t Pos = 0;
    for(int i = 0; i < Index; i++)
      Pos += static_cast<size_t>(layers()[i].out) * layers()[i].in + layers()[i].out;
    return Pos;
  }

  vector<float> dense(int Index, const vector<float>& In, bool Relu) const{
    size_t Pos = 0;
    for(int i = 0; i < Index; i++)
      Pos += static_cast<size_t>(layers()[i].out) * layers()[i].in + layers()[i].out;
    const Layer& L = layers()[Index];
    const float* W = weights.data() + Pos;
    const float* B = W + static_cast<size_t>(L.out) * L.in;
    vector<float> Out(L.out);
    for(int o = 0; o < L.out; o++){
      float Sum = B[o];
      for(int i = 0; i < L.in; i++)
        Sum += W[static_cast<size_t>(o) * L.in + i] * In[i];
      Out[o] = Relu ? max(0.0f, Sum) : Sum;
    }
    return Out;
  }
};
