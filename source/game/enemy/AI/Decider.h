#pragma once
#include <vector>
#include "../../../lib/Math/Math.h"
#include "Basket.h"

// --- Intent ---
/**
 * @brief The three intents of the network: attack now, wait or guard, or reposition.
 */
enum class Intent{
  Attack = 0,
  Wait = 1,
  Reposition = 2
};

/**
 * @brief One row of the explain panel: why a candidate was (not) chosen.
 */
struct ExplainRow{
  Candidate candidate;
  Double analytic = 0;
  Double network = 0;
  Double final_ = 0;
  Double noise = 0;
  Double probability = 0;
  Evaluation evaluation;
};

/**
 * @brief What the training needs to recompute the probability of a decision: the intent sampling and the action sampling inside the intent.
 * Water-filling caps are left out of the recomputed probability (they only matter at the extremes).
 */
struct DecisionTrace{
  bool intentSampled = false;
  int intent = 0;
  bool feasible[3] = {false, false, false};
  double analyticIntent[3] = {0, 0, 0};
  double mix = 0;
  double intentMin = 0;
  bool actionSampled = false;
  vector<int> set;
  vector<double> offset;
  int pickPos = -1;
  double temperature = 1;
  double omega = 0;
  double delta = 0;
};

/**
 * @brief What the decider chose and why.
 */
struct Decision{
  DecisionTrace trace;
  Intent intent = Intent::Wait;
  Candidate pick;
  bool offScript = false;
  bool burst = false;
  vector<Double> intentProbability = {0, 0, 0};
  vector<ExplainRow> rows;
};

/**
 * @brief Inputs of one decision.
 */
struct DecideInput{
  vector<Candidate> candidates;
  vector<Evaluation> evaluations;
  vector<Double> analytic;
  Double analyticWait = 0;
  Double analyticMove = 0;
  NetOutput net;
  bool useNet = false;
  Double effectiveCount = 0;
  vector<Double> wobble;
  bool deterministic = false;
  bool attackAllowed = true;
};

// --- Decider ---
/**
 * @brief The selection pipeline of the spec: network and analytic values are mixed (the analytic value is a corridor and a veto), the intent is sampled
 * with a minimum dwell time, then the action inside that intent is picked by softmax over noisy, repetition-penalised values with probability caps and
 * an occasional off-script pick. It keeps only the short history it needs (last intent, dwell, last attacks).
 */
class Decider{
public:
  Intent held = Intent::Wait;
  Double heldFor = 100;
  vector<Candidate> history;

  /**
   * @brief Repetition score `sum eta^(j-1) [last_j == a]` over the last `J` actions.
   *
   * @param Ai Parameters.
   * @param C Candidate.
   * @return The score.
   */
  Double repetition(const EnemyAi& Ai, const Candidate& C) const{
    Double Sum = 0;
    Double Weight = 1;
    for(int j = 0; j < Ai.repetitionHistory && j < int(history.size()); j++){
      if(history[history.size() - 1 - j] == C)
        Sum += Weight;
      Weight *= Ai.repetitionEta;
    }
    return Sum;
  }

  /**
   * @brief Remembers a chosen action for the repetition penalty.
   *
   * @param C The action that was performed.
   */
  void remember(const Candidate& C){
    history.push_back(C);
    if(history.size() > 16)
      history.erase(history.begin());
  }

  /**
   * @brief Makes one decision.
   *
   * @param In Candidates with their analytic values, the network output and flags.
   * @param Data Enemy data.
   * @param Dt Time since the last decision (for the dwell clock).
   * @param Rng Random generator of the enemy.
   * @return The decision, with the explain rows filled.
   */
  Decision decide(const DecideInput& In, const EnemyData& Data, Double Dt, Random& Rng){
    const EnemyAi& Ai = Data.ai;
    Decision Out;
    heldFor += Dt;
    int N = int(In.candidates.size());
    Double Delta = Ai.vetoMargin * Ai.referenceDamage;
    Double Omega = In.useNet ? Ai.omega : Double(1);
    Out.rows.resize(N);
    vector<Double> Final(N);
    for(int i = 0; i < N; i++){
      Double V = In.analytic[i];
      Double Net = In.useNet ? Double(In.net.score[i]) : V;
      Final[i] = (Double(1) - Omega) * Clamp(Net, V - Delta, V + Delta) + Omega * V;
      Out.rows[i].candidate = In.candidates[i];
      Out.rows[i].analytic = V;
      Out.rows[i].network = Net;
      Out.rows[i].final_ = Final[i];
      if(i < int(In.evaluations.size()))
        Out.rows[i].evaluation = In.evaluations[i];
    }
    Double BestAttack = -1e18, BestMove = -1e18;
    bool HasAttack = false, HasMove = false, HasWait = false;
    for(int i = 0; i < N; i++){
      CandidateKind K = In.candidates[i].kind;
      if(K == CandidateKind::Attack){
        BestAttack = Max(BestAttack, Final[i]);
        HasAttack = true;
      }
      else if(K == CandidateKind::Move){
        BestMove = Max(BestMove, Final[i]);
        HasMove = true;
      }
      else
        HasWait = true;
    }
    HasAttack = HasAttack && In.attackAllowed;
    Double TI = Ai.softmaxTau * Ai.referenceDamage;
    vector<Double> VI = {HasAttack ? BestAttack : Double(-1e6), In.analyticWait, HasMove ? BestMove : Double(-1e6)};
    vector<Double> Analytic = Softmax(VI, TI);
    vector<Double> P(3);
    for(int k = 0; k < 3; k++){
      Double Net = In.useNet ? Double(In.net.intent[k]) : Analytic[k];
      Double Mix = In.useNet ? Ai.omegaIntent : Double(1);
      P[k] = Clamp((Double(1) - Mix) * Net + Mix * Analytic[k], Ai.intentMin, Double(1));
    }
    if(!HasAttack)
      P[0] = 0;
    if(!HasMove)
      P[2] = 0;
    if(!HasWait)
      P[1] = 0;
    Double Sum = P[0] + P[1] + P[2];
    if(Sum <= 0){
      Out.intent = Intent::Wait;
      Out.pick = Candidate();
      return Out;
    }
    for(Double& V : P)
      V /= Sum;
    Out.intentProbability = P;
    for(int k = 0; k < 3; k++){
      Out.trace.feasible[k] = P[k] > 0;
      Out.trace.analyticIntent[k] = Analytic[k].raw();
    }
    Out.trace.mix = In.useNet ? Ai.omegaIntent.raw() : 1.0;
    Out.trace.intentMin = Ai.intentMin.raw();
    Out.trace.omega = Omega.raw();
    Out.trace.delta = Delta.raw();
    bool Dwelling = heldFor < Ai.dwell && held != Intent::Attack && P[static_cast<int>(held)] > 0;
    if(In.deterministic){
      int Best = 0;
      for(int k = 1; k < 3; k++)
        if(P[k] > P[Best])
          Best = k;
      Out.intent = static_cast<Intent>(Best);
    }
    else if(Dwelling)
      Out.intent = held;
    else{
      Out.intent = static_cast<Intent>(Rng.weightedIndex(P));
      Out.trace.intentSampled = In.useNet;
    }
    Out.trace.intent = static_cast<int>(Out.intent);
    if(Out.intent != held){
      held = Out.intent;
      heldFor = 0;
    }
    vector<int> Set;
    for(int i = 0; i < N; i++){
      CandidateKind K = In.candidates[i].kind;
      bool Match = Out.intent == Intent::Attack ? K == CandidateKind::Attack : (Out.intent == Intent::Wait ? (K == CandidateKind::Wait || K == CandidateKind::Guard) : K == CandidateKind::Move);
      if(Match)
        Set.push_back(i);
    }
    if(Set.empty())
      return Out;
    if(Set.size() == 1){
      Out.pick = In.candidates[Set[0]];
      Out.rows[Set[0]].probability = 1;
      return Out;
    }
    int M = int(Set.size());
    Double Mean = 0;
    for(int i : Set)
      Mean += Final[i];
    Mean /= M;
    Double Var = 0;
    for(int i : Set)
      Var += (Final[i] - Mean) * (Final[i] - Mean);
    Double Spread = Max(Sqrt(Var / M), Double(0.02) * Ai.referenceDamage);
    vector<Double> Noisy(M);
    Double TopFinal = -1e18;
    for(int j = 0; j < M; j++){
      int i = Set[j];
      Double Noise = In.deterministic ? Double(0) : Ai.sigmaAct * In.wobble[i] * Spread * Rng.nextNormal();
      Noisy[j] = Final[i] + Noise - Ai.repetitionKappa * Spread * repetition(Ai, In.candidates[i]);
      Out.rows[i].noise = Noise;
      TopFinal = Max(TopFinal, Final[i]);
    }
    Double T = Ai.softmaxTau * Ai.referenceDamage * (Double(1) + Ai.softmaxC / Sqrt(Max(In.effectiveCount, Double(1e-6))));
    vector<Double> Prob = WaterFill(Softmax(Noisy, T), Ai.probMin, Ai.probMax);
    Out.trace.set = Set;
    Out.trace.temperature = T.raw();
    for(int j = 0; j < M; j++)
      Out.trace.offset.push_back((Noisy[j] - Final[Set[j]]).raw());
    for(int j = 0; j < M; j++)
      Out.rows[Set[j]].probability = Prob[j];
    int Pick;
    if(In.deterministic){
      Pick = 0;
      for(int j = 1; j < M; j++)
        if(Final[Set[j]] > Final[Set[Pick]])
          Pick = j;
    }
    else if(Rng.chance(Ai.epsilonOff)){
      vector<int> Band;
      for(int j = 0; j < M; j++)
        if(Final[Set[j]] >= TopFinal - Ai.offBand * Spread)
          Band.push_back(j);
      Pick = Band[static_cast<size_t>(Rng.nextUnit() * Band.size()) % Band.size()];
      Out.offScript = true;
    }
    else{
      Pick = Rng.weightedIndex(Prob);
      Out.trace.actionSampled = In.useNet;
    }
    Out.trace.pickPos = Pick;
    Out.pick = In.candidates[Set[Pick]];
    return Out;
  }
};
