#pragma once
#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>
#include "../../../lib/Math/Math.h"
#include "Trainer.h"

// --- Dense layer helpers ---
/**
 * @brief Forward pass of one dense layer `Y = act(W X + b)` with `W[out][in]` row-major followed by the `out` biases.
 */
inline void DenseForward(const float* W, int Out, int In, const vector<float>& X, vector<float>& Y, bool Relu){
  Y.assign(Out, 0.0f);
  const float* B = W + static_cast<size_t>(Out) * In;
  for(int o = 0; o < Out; o++){
    float Sum = B[o];
    const float* Row = W + static_cast<size_t>(o) * In;
    for(int i = 0; i < In; i++)
      Sum += Row[i] * X[i];
    Y[o] = Relu ? max(0.0f, Sum) : Sum;
  }
}

/**
 * @brief Backward pass of one dense layer. `dPre` is the gradient at the pre-activation (the relu mask is already applied). Adds to `GW` (same layout as the
 * weights) and, when `dX` is given, adds the gradient of the input to it.
 */
inline void DenseBackward(const float* W, int Out, int In, const vector<float>& X, const vector<float>& dPre, float* GW, vector<float>* dX){
  float* GB = GW + static_cast<size_t>(Out) * In;
  for(int o = 0; o < Out; o++){
    float G = dPre[o];
    if(G == 0.0f)
      continue;
    GB[o] += G;
    const float* Row = W + static_cast<size_t>(o) * In;
    float* GRow = GW + static_cast<size_t>(o) * In;
    for(int i = 0; i < In; i++){
      GRow[i] += G * X[i];
      if(dX)
        (*dX)[i] += G * Row[i];
    }
  }
}

/**
 * @brief The Adam optimiser for one weight vector.
 */
struct Adam{
  vector<float> m;
  vector<float> v;
  int t = 0;

  /**
   * @brief One step: `W -= lr * mhat / (sqrt(vhat) + eps)`.
   *
   * @param W Weights (changed).
   * @param G Gradient (already averaged over the batch).
   * @param Lr Learning rate.
   */
  void step(vector<float>& W, const vector<float>& G, float Lr){
    if(m.size() != W.size()){
      m.assign(W.size(), 0.0f);
      v.assign(W.size(), 0.0f);
    }
    t++;
    const float B1 = 0.9f, B2 = 0.999f, Eps = 1e-8f;
    float C1 = 1.0f - powf(B1, static_cast<float>(t));
    float C2 = 1.0f - powf(B2, static_cast<float>(t));
    for(size_t i = 0; i < W.size(); i++){
      m[i] = B1 * m[i] + (1 - B1) * G[i];
      v[i] = B2 * v[i] + (1 - B2) * G[i] * G[i];
      W[i] -= Lr * (m[i] / C1) / (sqrtf(v[i] / C2) + Eps);
    }
  }
};

// --- Policy network trace and backward ---
/**
 * @brief Everything the forward pass computed, kept for the backward pass.
 */
struct NetTrace{
  vector<float> X, H1, Hc, Q, Hq, Logits, H8;
  vector<vector<float>> Ha, Z, U, G;
  vector<float> Raw;
  const vector<vector<float>>* actions = nullptr;
  float auxLogit = 0;
  NetOutput out;
};

/**
 * @brief Forward pass of the decision network that keeps the activations (same numbers as `PolicyNet::forward`).
 *
 * @param Net The network.
 * @param State State features.
 * @param Profile Profile features.
 * @param Actions Action features.
 * @param T Receives the trace and the output.
 */
inline void NetForwardTrace(const PolicyNet& Net, const vector<float>& State, const vector<float>& Profile, const vector<vector<float>>& Actions, NetTrace& T){
  const float* W = Net.weights.data();
  auto Layer = [&](int L){
    return W + PolicyNet::offset(L);
  };
  const auto& Ls = PolicyNet::layers();
  T.actions = &Actions;
  T.X = State;
  T.X.insert(T.X.end(), Profile.begin(), Profile.end());
  DenseForward(Layer(0), Ls[0].out, Ls[0].in, T.X, T.H1, true);
  DenseForward(Layer(1), Ls[1].out, Ls[1].in, T.H1, T.Hc, true);
  size_t N = Actions.size();
  T.Ha.assign(N, {});
  T.Z.assign(N, {});
  T.U.assign(N, {});
  T.G.assign(N, {});
  T.Raw.assign(N, 0.0f);
  T.out.score.assign(N, 0.0f);
  float Top = -1e30f, Sum = 0;
  for(size_t i = 0; i < N; i++){
    DenseForward(Layer(2), Ls[2].out, Ls[2].in, Actions[i], T.Ha[i], true);
    T.Z[i] = T.Hc;
    T.Z[i].insert(T.Z[i].end(), T.Ha[i].begin(), T.Ha[i].end());
    DenseForward(Layer(3), Ls[3].out, Ls[3].in, T.Z[i], T.U[i], true);
    DenseForward(Layer(4), Ls[4].out, Ls[4].in, T.U[i], T.G[i], true);
    vector<float> R;
    DenseForward(Layer(5), Ls[5].out, Ls[5].in, T.G[i], R, false);
    T.Raw[i] = R[0];
    T.out.score[i] = 10.0f * R[0];
    Top = max(Top, T.out.score[i]);
    Sum += T.out.score[i];
  }
  T.Q = T.Hc;
  T.Q.push_back(N == 0 ? 0.0f : Top / 10);
  T.Q.push_back(N == 0 ? 0.0f : Sum / N / 10);
  T.Q.push_back(N / 12.0f);
  T.Q.push_back(Profile[15]);
  DenseForward(Layer(6), Ls[6].out, Ls[6].in, T.Q, T.Hq, true);
  DenseForward(Layer(7), Ls[7].out, Ls[7].in, T.Hq, T.Logits, false);
  float Mx = max(T.Logits[0], max(T.Logits[1], T.Logits[2]));
  float E[3] = {expf(T.Logits[0] - Mx), expf(T.Logits[1] - Mx), expf(T.Logits[2] - Mx)};
  float Total = E[0] + E[1] + E[2];
  for(int k = 0; k < 3; k++)
    T.out.intent[k] = E[k] / Total;
  DenseForward(Layer(8), Ls[8].out, Ls[8].in, T.Hc, T.H8, true);
  vector<float> A;
  DenseForward(Layer(9), Ls[9].out, Ls[9].in, T.H8, A, false);
  T.auxLogit = A[0];
  T.out.pAttack = 1.0f / (1.0f + expf(-A[0]));
}

/**
 * @brief Backward pass. Gradients with respect to the score of every candidate, the three intent logits and the auxiliary logit are propagated into `Grad`
 * (same layout as the weights). The summary scores that enter the intent head (best and mean score) are treated as constants.
 *
 * @param Net The network.
 * @param T The trace of the forward pass.
 * @param dScore Gradient with respect to each score (after the factor 10).
 * @param dLogit Gradient with respect to the three intent logits.
 * @param dAux Gradient with respect to the auxiliary logit.
 * @param Grad Gradient accumulator.
 */
inline void NetBackward(const PolicyNet& Net, const NetTrace& T, const vector<float>& dScore, const float* dLogit, float dAux, vector<float>& Grad){
  const float* W = Net.weights.data();
  const auto& Ls = PolicyNet::layers();
  auto Layer = [&](int L){
    return W + PolicyNet::offset(L);
  };
  auto Grd = [&](int L){
    return Grad.data() + PolicyNet::offset(L);
  };
  vector<float> dHc(Ls[1].out, 0.0f);
  for(size_t i = 0; i < T.Raw.size(); i++){
    if(dScore[i] == 0.0f)
      continue;
    vector<float> D5(1, 10.0f * dScore[i]);
    vector<float> dG(Ls[5].in, 0.0f);
    DenseBackward(Layer(5), 1, Ls[5].in, T.G[i], D5, Grd(5), &dG);
    for(size_t k = 0; k < dG.size(); k++)
      if(T.G[i][k] <= 0)
        dG[k] = 0;
    vector<float> dU(Ls[4].in, 0.0f);
    DenseBackward(Layer(4), Ls[4].out, Ls[4].in, T.U[i], dG, Grd(4), &dU);
    for(size_t k = 0; k < dU.size(); k++)
      if(T.U[i][k] <= 0)
        dU[k] = 0;
    vector<float> dZ(Ls[3].in, 0.0f);
    DenseBackward(Layer(3), Ls[3].out, Ls[3].in, T.Z[i], dU, Grd(3), &dZ);
    for(int k = 0; k < Ls[1].out; k++)
      dHc[k] += dZ[k];
    vector<float> dHa(dZ.begin() + Ls[1].out, dZ.end());
    for(size_t k = 0; k < dHa.size(); k++)
      if(T.Ha[i][k] <= 0)
        dHa[k] = 0;
    DenseBackward(Layer(2), Ls[2].out, Ls[2].in, (*T.actions)[i], dHa, Grd(2), nullptr);
  }
  bool AnyIntent = dLogit[0] != 0 || dLogit[1] != 0 || dLogit[2] != 0;
  if(AnyIntent){
    vector<float> D7(dLogit, dLogit + 3);
    vector<float> dHq(Ls[7].in, 0.0f);
    DenseBackward(Layer(7), 3, Ls[7].in, T.Hq, D7, Grd(7), &dHq);
    for(size_t k = 0; k < dHq.size(); k++)
      if(T.Hq[k] <= 0)
        dHq[k] = 0;
    vector<float> dQ(Ls[6].in, 0.0f);
    DenseBackward(Layer(6), Ls[6].out, Ls[6].in, T.Q, dHq, Grd(6), &dQ);
    for(int k = 0; k < Ls[1].out; k++)
      dHc[k] += dQ[k];
  }
  if(dAux != 0.0f){
    vector<float> D9(1, dAux);
    vector<float> dH8(Ls[9].in, 0.0f);
    DenseBackward(Layer(9), 1, Ls[9].in, T.H8, D9, Grd(9), &dH8);
    for(size_t k = 0; k < dH8.size(); k++)
      if(T.H8[k] <= 0)
        dH8[k] = 0;
    DenseBackward(Layer(8), Ls[8].out, Ls[8].in, T.Hc, dH8, Grd(8), &dHc);
  }
  for(size_t k = 0; k < dHc.size(); k++)
    if(T.Hc[k] <= 0)
      dHc[k] = 0;
  vector<float> dH1(Ls[1].in, 0.0f);
  DenseBackward(Layer(1), Ls[1].out, Ls[1].in, T.H1, dHc, Grd(1), &dH1);
  for(size_t k = 0; k < dH1.size(); k++)
    if(T.H1[k] <= 0)
      dH1[k] = 0;
  DenseBackward(Layer(0), Ls[0].out, Ls[0].in, T.X, dH1, Grd(0), nullptr);
}

// --- Population and careers ---
/**
 * @brief Returns a style whose reply preferences are turned around (the largest preference swaps with the smallest), used by the "poisoner" bots that
 * try to teach the enemy a wrong profile.
 *
 * @param Style The style to reverse.
 * @return The reversed style.
 */
inline PlayStyle ReversedStyle(const PlayStyle& Style){
  PlayStyle Out = Style;
  size_t Hi = 0, Lo = 0;
  for(size_t i = 1; i < Out.reply.size(); i++){
    if(Out.reply[i] > Out.reply[Hi])
      Hi = i;
    if(Out.reply[i] < Out.reply[Lo])
      Lo = i;
  }
  swap(Out.reply[Hi], Out.reply[Lo]);
  Out.name += "-reversed";
  return Out;
}

/**
 * @brief Plans the styles of the fights of one career (spec: 3 to 10 fights): one style from the pool, with probability 0.3 a change of style at a random
 * fight, and with probability 0.1 a poisoner that plays one way for a few fights and then the reverse.
 *
 * @param Rng Random generator.
 * @param Fights Number of fights.
 * @param Pool Styles to draw from.
 * @return One style per fight.
 */
inline vector<PlayStyle> PlanCareer(Random& Rng, int Fights, const vector<PlayStyle>& Pool){
  auto Pick = [&](){
    return Pool[static_cast<size_t>(Rng.nextUnit() * Pool.size()) % Pool.size()];
  };
  vector<PlayStyle> Plan;
  PlayStyle Current = Pick();
  bool Poison = Rng.chance(Double(0.1));
  bool Change = !Poison && Rng.chance(Double(0.3));
  int At = 1 + static_cast<int>(Rng.nextUnit() * Max(Fights - 1, 1)) % Max(Fights - 1, 1);
  int Switch = Poison ? 2 + static_cast<int>(Rng.nextUnit() * 3) : -1;
  for(int f = 0; f < Fights; f++){
    if(Poison && f == Switch)
      Current = ReversedStyle(Current);
    else if(Change && f == At)
      Current = Pick();
    Plan.push_back(Current);
  }
  return Plan;
}

/**
 * @brief The simulated player population: the fixed styles plus random ones, split into a training part and a held-out part (the last 20 percent of the
 * random styles) that the training never sees.
 */
struct Population{
  vector<PlayStyle> train;
  vector<PlayStyle> heldOut;

  /**
   * @brief Builds the population.
   *
   * @param Count Number of random styles.
   * @param Seed Seed of the draw.
   */
  explicit Population(int Count = 40, uint64_t Seed = 5){
    Random Rng(Seed);
    train = DefaultStyles();
    int Held = Count / 5;
    for(int i = 0; i < Count; i++){
      PlayStyle S = RandomStyle(Rng, i);
      (i >= Count - Held ? heldOut : train).push_back(S);
    }
  }
};

// --- Stage A ---
/**
 * @brief Generates the Stage A dataset in memory: careers of the analytic engine (no network) of random enemy types against the training population,
 * every decision stored with the teacher values, the analytic intent and the auxiliary label.
 *
 * @param Types The enemy types (all share the network).
 * @param Pop The population.
 * @param Careers Number of careers.
 * @param Out Receives the samples.
 * @param Seed Base seed.
 */
inline void GenerateStageA(const vector<EnemyData>& Types, const Population& Pop, int Careers, DatasetRecorder& Out, uint64_t Seed){
  Random Rng(Seed);
  for(int c = 0; c < Careers; c++){
    const EnemyData& Data = Types[static_cast<size_t>(Rng.nextUnit() * Types.size()) % Types.size()];
    Enemy Foe(Data, Vector2(700, 436));
    Foe.enableBrain(nullptr, nullptr, Seed + c * 7 + 1);
    Out.attach(*Foe.brain);
    int Fights = 3 + static_cast<int>(Rng.nextUnit() * 8) % 8;
    vector<PlayStyle> Plan = PlanCareer(Rng, Fights, Pop.train);
    for(const PlayStyle& Style : Plan){
      size_t Start = Out.samples.size();
      FightResult R = SimulateFight(Foe, Style, Rng);
      Out.labelFight(Start, *Foe.brain, Data.ai.referenceHorizon, !R.timeout);
    }
  }
}

/**
 * @brief Result numbers of a Stage A run.
 */
struct StageAReport{
  double loss = 0;
  double top1 = 0;
  double auxAccuracy = 0;
  double intentAgreement = 0;
};

/**
 * @brief Measures the network against the teacher: mean loss, top-1 agreement on the attack candidates (does the network pick the same best attack),
 * accuracy of the auxiliary head and how often the intent head's best intent matches the analytic one.
 *
 * @param Net The network.
 * @param Samples Samples to test.
 * @param ReferenceDamage Score scale.
 * @return The report.
 */
inline StageAReport MeasureStageA(PolicyNet& Net, const vector<Sample>& Samples, Double ReferenceDamage){
  StageAReport R;
  if(Samples.empty())
    return R;
  double Top = 0, Aux = 0, Intent = 0;
  int Counted = 0;
  for(const Sample& X : Samples){
    NetOutput Out = Net.forward(X.state, X.profile, X.actions);
    R.loss += DistillationLoss(Out, X, ReferenceDamage).raw();
    int BestT = -1, BestN = -1;
    for(size_t i = 0; i < X.teacher.size(); i++){
      bool Attack = X.actions[i][0] > 0.5f;
      if(!Attack)
        continue;
      if(BestT < 0 || X.teacher[i] > X.teacher[BestT])
        BestT = int(i);
      if(BestN < 0 || Out.score[i] > Out.score[BestN])
        BestN = int(i);
    }
    if(BestT >= 0){
      Counted++;
      Top += BestT == BestN ? 1 : 0;
    }
    Aux += (Out.pAttack > 0.5f) == (X.pAttack > 0.5f) ? 1 : 0;
    int A = 0, B = 0;
    for(int k = 1; k < 3; k++){
      if(X.intent[k] > X.intent[A])
        A = k;
      if(Out.intent[k] > Out.intent[B])
        B = k;
    }
    Intent += A == B ? 1 : 0;
  }
  R.loss /= Samples.size();
  R.top1 = Counted > 0 ? Top / Counted : 0;
  R.auxAccuracy = Aux / Samples.size();
  R.intentAgreement = Intent / Samples.size();
  return R;
}

/**
 * @brief Stage A: distillation of the analytic value engine into the network with Adam (batch 256, cosine learning rate from `Lr`).
 * Loss per sample: Huber of the scores against the teacher values scaled by the reference damage, plus cross entropy of the intent head against the analytic
 * intent (weight 1), plus cross entropy of the auxiliary head against the observed label (weight 1).
 *
 * @param Net The network (changed).
 * @param Train Training samples.
 * @param Epochs Number of epochs.
 * @param Lr Starting learning rate.
 * @param ReferenceDamage Score scale.
 * @param Seed Seed of the shuffling.
 * @param Batch Batch size.
 */
inline void TrainStageA(PolicyNet& Net, const vector<Sample>& Train, int Epochs, float Lr, Double ReferenceDamage, uint64_t Seed, int Batch = 256){
  Random Rng(Seed);
  Adam Opt;
  vector<size_t> Order(Train.size());
  iota(Order.begin(), Order.end(), size_t(0));
  int Steps = Max(1, int((Train.size() + Batch - 1) / Batch)) * Epochs;
  int Step = 0;
  float Ref = static_cast<float>(ReferenceDamage.raw());
  vector<float> Grad(PolicyNet::WeightCount);
  for(int e = 0; e < Epochs; e++){
    for(size_t i = Order.size(); i > 1; i--)
      swap(Order[i - 1], Order[static_cast<size_t>(Rng.nextUnit() * i) % i]);
    double EpochLoss = 0;
    for(size_t Begin = 0; Begin < Order.size(); Begin += Batch){
      size_t End = min(Order.size(), Begin + Batch);
      fill(Grad.begin(), Grad.end(), 0.0f);
      float Inv = 1.0f / static_cast<float>(End - Begin);
      for(size_t k = Begin; k < End; k++){
        const Sample& X = Train[Order[k]];
        NetTrace T;
        NetForwardTrace(Net, X.state, X.profile, X.actions, T);
        size_t N = X.teacher.size();
        vector<float> dScore(N, 0.0f);
        for(size_t i = 0; i < N; i++){
          float D = (T.out.score[i] - X.teacher[i]) / Ref;
          dScore[i] = Inv * max(-1.0f, min(1.0f, D)) / Ref / static_cast<float>(N);
        }
        float dLogit[3];
        for(int j = 0; j < 3; j++)
          dLogit[j] = Inv * (T.out.intent[j] - X.intent[j]);
        float dAux = Inv * (T.out.pAttack - X.pAttack);
        NetBackward(Net, T, dScore, dLogit, dAux, Grad);
        EpochLoss += DistillationLoss(T.out, X, ReferenceDamage).raw();
      }
      float Progress = static_cast<float>(Step) / static_cast<float>(Steps);
      float Rate = Lr * 0.5f * (1.0f + cosf(3.14159265f * Progress));
      Opt.step(Net.weights, Grad, Rate);
      Step++;
    }
    LogInfo("Learner.h", "TrainStageA", "Epoch done.", {MakeVar("epoch", e + 1), MakeVar("loss", EpochLoss / Max(size_t(1), Train.size()))});
  }
}

// --- Stage B: policy probability ---
/**
 * @brief One recorded decision of a rollout for PPO.
 */
struct PpoSample{
  Sample base;
  DecisionTrace trace;
  vector<float> anchor;
  double logpOld = 0;
  double reward = 0;
  double value = 0;
  double advantage = 0;
  double ret = 0;
  bool careerEnd = false;
  bool fightEnd = false;
};

/**
 * @brief The probability of a recorded decision under given network outputs, and its gradient. The probability is the product of the intent probability
 * (mixed with the analytic intent) and the probability of the pick inside the intent (softmax of the corridor-limited values plus the recorded noise
 * and repetition offsets over the recorded temperature). Decisions that were not sampled (dwell, off-script, single choice) have no gradient.
 *
 * @param Tr The recorded trace.
 * @param Analytic Analytic values of all candidates.
 * @param Out Network output.
 * @param dScore If given, receives the gradient of log pi with respect to every score.
 * @param dLogit If given, receives the gradient with respect to the intent logits.
 * @param Entropy If given, receives the entropy of the pick distribution.
 * @param dEntropy If given, receives the gradient of that entropy with respect to the scores.
 * @return log pi.
 */
inline double PolicyLogProb(const DecisionTrace& Tr, const vector<float>& Analytic, const NetOutput& Out, vector<float>* dScore, float* dLogit, double* Entropy, vector<float>* dEntropy){
  double LogP = 0;
  if(Entropy)
    *Entropy = 0;
  if(Tr.intentSampled){
    double C[3] = {0, 0, 0}, Raw[3] = {0, 0, 0};
    bool Inside[3] = {false, false, false};
    double Z = 0;
    for(int k = 0; k < 3; k++){
      if(!Tr.feasible[k])
        continue;
      Raw[k] = (1 - Tr.mix) * Out.intent[k] + Tr.mix * Tr.analyticIntent[k];
      Inside[k] = Raw[k] > Tr.intentMin && Raw[k] < 1;
      C[k] = max(Tr.intentMin, min(1.0, Raw[k]));
      Z += C[k];
    }
    int I = Tr.intent;
    LogP += log(max(C[I], 1e-9)) - log(max(Z, 1e-9));
    if(dLogit){
      double dNet[3] = {0, 0, 0};
      for(int k = 0; k < 3; k++)
        if(Tr.feasible[k] && Inside[k])
          dNet[k] = (1 - Tr.mix) * ((k == I ? 1.0 / max(C[I], 1e-9) : 0.0) - 1.0 / max(Z, 1e-9));
      for(int j = 0; j < 3; j++)
        for(int k = 0; k < 3; k++)
          dLogit[j] += static_cast<float>(dNet[k] * Out.intent[k] * ((k == j ? 1.0 : 0.0) - Out.intent[j]));
    }
  }
  if(Tr.actionSampled && Tr.set.size() > 1){
    size_t M = Tr.set.size();
    vector<double> X(M), P(M);
    vector<bool> Inside(M);
    double Top = -1e300;
    for(size_t j = 0; j < M; j++){
      int i = Tr.set[j];
      double V = Analytic[i], S = Out.score[i];
      double Lo = V - Tr.delta, Hi = V + Tr.delta;
      double Final = (1 - Tr.omega) * max(Lo, min(Hi, S)) + Tr.omega * V;
      Inside[j] = S > Lo && S < Hi;
      X[j] = (Final + Tr.offset[j]) / Tr.temperature;
      Top = max(Top, X[j]);
    }
    double Sum = 0;
    for(size_t j = 0; j < M; j++){
      P[j] = exp(X[j] - Top);
      Sum += P[j];
    }
    double Lse = Top + log(Sum);
    double H = 0;
    for(size_t j = 0; j < M; j++){
      P[j] /= Sum;
      H -= P[j] * log(max(P[j], 1e-12));
    }
    if(Entropy)
      *Entropy = H;
    LogP += X[Tr.pickPos] - Lse;
    for(size_t j = 0; j < M; j++){
      double Scale = (1 - Tr.omega) * (Inside[j] ? 1.0 : 0.0) / Tr.temperature;
      if(dScore)
        (*dScore)[Tr.set[j]] += static_cast<float>(((int(j) == Tr.pickPos ? 1.0 : 0.0) - P[j]) * Scale);
      if(dEntropy)
        (*dEntropy)[Tr.set[j]] += static_cast<float>(-P[j] * (log(max(P[j], 1e-12)) + H) * Scale);
    }
  }
  return LogP;
}

// --- Stage B: value network ---
/**
 * @brief The critic of PPO: 52 inputs (state and profile) to 64 to 1. It exists only during training and is never shipped.
 */
struct ValueNet{
  vector<float> w;
  Adam opt;

  ValueNet(){
    Random Rng(77);
    w.assign(64 * 52 + 64 + 64 + 1, 0.0f);
    for(int i = 0; i < 64 * 52; i++)
      w[i] = static_cast<float>((Rng.normal(Double(0), Double(1)) * Sqrt(Double(2) / 52)).raw());
    for(int i = 0; i < 64; i++)
      w[64 * 52 + 64 + i] = static_cast<float>((Rng.normal(Double(0), Double(1)) * Sqrt(Double(1) / 64)).raw());
  }

  float forward(const vector<float>& X, vector<float>& H) const{
    DenseForward(w.data(), 64, 52, X, H, true);
    const float* W2 = w.data() + 64 * 52 + 64;
    float Sum = W2[64];
    for(int i = 0; i < 64; i++)
      Sum += W2[i] * H[i];
    return Sum;
  }

  void backward(const vector<float>& X, const vector<float>& H, float dOut, vector<float>& Grad) const{
    float* G2 = Grad.data() + 64 * 52 + 64;
    const float* W2 = w.data() + 64 * 52 + 64;
    vector<float> dH(64, 0.0f);
    for(int i = 0; i < 64; i++){
      G2[i] += dOut * H[i];
      dH[i] = H[i] > 0 ? dOut * W2[i] : 0.0f;
    }
    G2[64] += dOut;
    DenseBackward(w.data(), 64, 52, X, dH, Grad.data(), nullptr);
  }
};

// --- Stage B: rollouts ---
/**
 * @brief Collects the decisions of careers for PPO and their rewards. The reward of a decision is what happens until the next decision of the same fight:
 * (HP the player lost minus HP the enemy lost) / 30, plus 0.3 per stagger break of the player and minus 0.3 per break of the enemy, and at the end of a fight
 * plus 3 for a win and minus 3 for a loss (minus 1 for a timeout).
 */
struct Rollout{
  vector<PpoSample> samples;
  size_t fightStart = 0;
  SimProbe mark;

  /**
   * @brief Hooks a brain so that every decision with a usable network is stored with its anchor scores and old log probability.
   *
   * @param Brain Brain to record.
   * @param Probe The fight probe the rewards are read from.
   * @param Anchor Frozen Stage A network (for the KL anchor).
   */
  void attach(EnemyBrain& Brain, SimProbe* Probe, shared_ptr<PolicyNet> Anchor){
    EnemyBrain* B = &Brain;
    Brain.onDecision = [this, B, Probe, Anchor](const Situation& S, const DecideInput& In, const Decision& D){
      accrue(*Probe, 0, false);
      if(In.candidates.empty() || !In.useNet)
        return;
      PpoSample P;
      P.base.state = BuildStateFeatures(S, B->data, B->rules);
      for(const Double& V : B->store->profile(B->engine.cellsAt(S.offset, S.facing)))
        P.base.profile.push_back(static_cast<float>(V.raw()));
      for(size_t i = 0; i < In.candidates.size(); i++){
        const Candidate& C = In.candidates[i];
        Double Copies = C.kind == CandidateKind::Attack ? Double(B->basket.copies(C.index)) / B->data.ai.basketMaxCopies : Double(0);
        P.base.actions.push_back(BuildActionFeatures(C, In.evaluations[i], B->data, Copies, B->decider.repetition(B->data.ai, C)));
        P.base.teacher.push_back(static_cast<float>(In.analytic[i].raw()));
      }
      P.trace = D.trace;
      P.anchor = Anchor->forward(P.base.state, P.base.profile, P.base.actions).score;
      P.logpOld = PolicyLogProb(P.trace, P.base.teacher, In.net, nullptr, nullptr, nullptr, nullptr);
      samples.push_back(P);
    };
  }

  /**
   * @brief Adds the reward since the last mark to the latest decision of the fight.
   *
   * @param Now The probe counters now.
   * @param Terminal Extra reward at the end of a fight.
   * @param End `true` at the end of the fight (the marks restart).
   */
  void accrue(const SimProbe& Now, double Terminal, bool End){
    double R = (Now.playerHpLost - mark.playerHpLost).raw() / 30 - (Now.enemyHpLost - mark.enemyHpLost).raw() / 30;
    R += 0.3 * (Now.playerBreaks - mark.playerBreaks) - 0.3 * (Now.enemyBreaks - mark.enemyBreaks);
    if(samples.size() > fightStart){
      samples.back().reward += R + Terminal;
      if(End)
        samples.back().fightEnd = true;
    }
    mark = Now;
    if(End){
      mark = SimProbe();
      fightStart = samples.size();
    }
  }
};

/**
 * @brief Settings of the PPO stage.
 */
struct PpoConfig{
  float lr = 3e-4f;
  float valueLr = 1e-3f;
  float clip = 0.2f;
  float entropy = 0.01f;
  float anchor = 5.0f;
  double gamma = 0.995;
  double lambda = 0.95;
  int epochs = 4;
  int batch = 256;
};

/**
 * @brief Generalised advantage estimation over the decisions of one career (a career is one episode; a fight's end only adds its terminal reward).
 *
 * @param Samples The decisions of one career in order. `value` must be filled.
 * @param Cfg Settings.
 */
inline void ComputeAdvantages(vector<PpoSample>& Samples, size_t Begin, size_t End, const PpoConfig& Cfg){
  double Next = 0, Gae = 0;
  for(size_t i = End; i > Begin; i--){
    PpoSample& S = Samples[i - 1];
    double NextValue = i == End ? 0.0 : Next;
    double Delta = S.reward + Cfg.gamma * NextValue - S.value;
    Gae = Delta + Cfg.gamma * Cfg.lambda * (i == End ? 0.0 : Gae);
    S.advantage = Gae;
    S.ret = Gae + S.value;
    Next = S.value;
  }
}

/**
 * @brief Numbers reported by one PPO update.
 */
struct PpoStats{
  double policyLoss = 0;
  double valueLoss = 0;
  double kl = 0;
  double clipFraction = 0;
  double meanReturn = 0;
  double meanReward = 0;
};

/**
 * @brief One PPO update over a set of decisions: clipped surrogate (the intent and the pick are one action, their log probabilities add), entropy bonus,
 * value loss of the critic, and the KL anchor to the Stage A network (a quadratic penalty on the score drift divided by the reference damage, which is the
 * second order form of the KL of the pick distribution).
 *
 * @param Net The policy network (changed).
 * @param Critic The critic (changed).
 * @param OptP Optimiser of the policy.
 * @param OptV Optimiser of the critic.
 * @param Data The decisions with advantages.
 * @param Cfg Settings.
 * @param AnchorWeight Current weight of the anchor (annealed from 1 to 0.1 by the caller).
 * @param ReferenceDamage Score scale.
 * @param Rng Random generator for the shuffling.
 * @return Statistics of the last epoch.
 */
inline PpoStats PpoUpdate(PolicyNet& Net, ValueNet& Critic, Adam& OptP, Adam& OptV, vector<PpoSample>& Data, const PpoConfig& Cfg, float AnchorWeight, Double ReferenceDamage, Random& Rng){
  PpoStats Stats;
  if(Data.empty())
    return Stats;
  double Mean = 0, Var = 0;
  for(const PpoSample& S : Data)
    Mean += S.advantage;
  Mean /= Data.size();
  for(const PpoSample& S : Data)
    Var += (S.advantage - Mean) * (S.advantage - Mean);
  double Std = sqrt(Var / Data.size()) + 1e-6;
  vector<size_t> Order(Data.size());
  iota(Order.begin(), Order.end(), size_t(0));
  vector<float> GradP(PolicyNet::WeightCount), GradV(Critic.w.size());
  float Ref = static_cast<float>(ReferenceDamage.raw());
  for(int e = 0; e < Cfg.epochs; e++){
    for(size_t i = Order.size(); i > 1; i--)
      swap(Order[i - 1], Order[static_cast<size_t>(Rng.nextUnit() * i) % i]);
    PpoStats Epoch;
    for(size_t Begin = 0; Begin < Order.size(); Begin += Cfg.batch){
      size_t End = min(Order.size(), Begin + Cfg.batch);
      float Inv = 1.0f / static_cast<float>(End - Begin);
      fill(GradP.begin(), GradP.end(), 0.0f);
      fill(GradV.begin(), GradV.end(), 0.0f);
      for(size_t k = Begin; k < End; k++){
        PpoSample& S = Data[Order[k]];
        NetTrace T;
        NetForwardTrace(Net, S.base.state, S.base.profile, S.base.actions, T);
        size_t N = S.base.actions.size();
        vector<float> dLogpScore(N, 0.0f), dEntScore(N, 0.0f), dScore(N, 0.0f);
        float dLogitLogp[3] = {0, 0, 0};
        double H = 0;
        double LogP = PolicyLogProb(S.trace, S.base.teacher, T.out, &dLogpScore, dLogitLogp, &H, &dEntScore);
        double Adv = (S.advantage - Mean) / Std;
        double Ratio = exp(max(-20.0, min(20.0, LogP - S.logpOld)));
        bool Active = (Adv >= 0 && Ratio < 1 + Cfg.clip) || (Adv < 0 && Ratio > 1 - Cfg.clip);
        double Coef = Active ? -Adv * Ratio : 0.0;
        Epoch.policyLoss += -min(Ratio * Adv, max(1.0 - Cfg.clip, min(1.0 + Cfg.clip, Ratio)) * Adv);
        Epoch.kl += S.logpOld - LogP;
        Epoch.clipFraction += Active ? 0 : 1;
        for(size_t i = 0; i < N; i++){
          dScore[i] = Inv * (static_cast<float>(Coef) * dLogpScore[i] - Cfg.entropy * dEntScore[i]);
          float Drift = (T.out.score[i] - S.anchor[i]) / Ref;
          dScore[i] += Inv * Cfg.anchor * AnchorWeight * Drift / Ref / static_cast<float>(N);
        }
        float dLogit[3];
        for(int j = 0; j < 3; j++)
          dLogit[j] = Inv * static_cast<float>(Coef) * dLogitLogp[j];
        NetBackward(Net, T, dScore, dLogit, 0.0f, GradP);
        vector<float> Hv;
        vector<float> X(S.base.state);
        X.insert(X.end(), S.base.profile.begin(), S.base.profile.end());
        float V = Critic.forward(X, Hv);
        float Err = V - static_cast<float>(S.ret);
        Epoch.valueLoss += 0.5 * Err * Err;
        Critic.backward(X, Hv, Inv * 0.5f * Err, GradV);
      }
      OptP.step(Net.weights, GradP, Cfg.lr);
      OptV.step(Critic.w, GradV, Cfg.valueLr);
    }
    Stats = Epoch;
  }
  double Count = static_cast<double>(Data.size());
  Stats.policyLoss /= Count;
  Stats.valueLoss /= Count;
  Stats.kl /= Count;
  Stats.clipFraction /= Count;
  return Stats;
}

/**
 * @brief Collects the rollouts of one PPO iteration: careers of random enemy types against random training styles with the current network.
 *
 * @param Types Enemy types.
 * @param Pop Population (training part only).
 * @param Net Current policy.
 * @param Anchor Frozen Stage A policy.
 * @param Critic Critic for the value estimates.
 * @param Careers Number of careers.
 * @param Cfg Settings.
 * @param Rng Random generator.
 * @param Stats Receives mean reward and return.
 * @return The decisions of all careers with advantages.
 */
inline vector<PpoSample> CollectRollouts(const vector<EnemyData>& Types, const Population& Pop, shared_ptr<PolicyNet> Net, shared_ptr<PolicyNet> Anchor, const ValueNet& Critic, int Careers, const PpoConfig& Cfg, Random& Rng, PpoStats& Stats){
  vector<PpoSample> All;
  double RewardSum = 0, ReturnSum = 0;
  for(int c = 0; c < Careers; c++){
    const EnemyData& Data = Types[static_cast<size_t>(Rng.nextUnit() * Types.size()) % Types.size()];
    Enemy Foe(Data, Vector2(700, 436));
    Foe.enableBrain(nullptr, Net, static_cast<uint64_t>(Rng.nextUnit() * 1e9));
    SimProbe Probe;
    Rollout Roll;
    Roll.attach(*Foe.brain, &Probe, Anchor);
    int Fights = 3 + static_cast<int>(Rng.nextUnit() * 8) % 8;
    vector<PlayStyle> Plan = PlanCareer(Rng, Fights, Pop.train);
    for(const PlayStyle& Style : Plan){
      FightResult R = SimulateFight(Foe, Style, Rng, &Probe);
      Roll.accrue(Probe, R.timeout ? -1.0 : (R.enemyWon ? 3.0 : -3.0), true);
    }
    if(!Roll.samples.empty())
      Roll.samples.back().careerEnd = true;
    for(PpoSample& S : Roll.samples){
      vector<float> X(S.base.state);
      X.insert(X.end(), S.base.profile.begin(), S.base.profile.end());
      vector<float> H;
      S.value = Critic.forward(X, H);
    }
    ComputeAdvantages(Roll.samples, 0, Roll.samples.size(), Cfg);
    for(PpoSample& S : Roll.samples){
      RewardSum += S.reward;
      ReturnSum += S.ret;
      All.push_back(move(S));
    }
  }
  Stats.meanReward = All.empty() ? 0 : RewardSum / All.size();
  Stats.meanReturn = All.empty() ? 0 : ReturnSum / All.size();
  return All;
}

// --- Evaluation ---
/**
 * @brief The selection metrics of the spec, measured on careers against held-out players.
 */
struct EvalReport{
  double damageRatio = 0;
  double breakRate = 0;
  double enemyBreakRate = 0;
  double winRate = 0;
  double adaptation = 0;
  vector<double> ratioByFight;
  vector<double> winByFight;
  int fights = 0;
  int careers = 0;
};

/**
 * @brief Runs careers against styles and measures: the damage ratio (HP the player lost divided by HP the enemy lost), the stagger-break rate per minute
 * (player broken by the enemy, and the enemy broken by the player), the win rate, and the adaptation gain: the damage ratio of the last fight of a career minus
 * the one of the first fight.
 *
 * @param Types Enemy types.
 * @param Net Network (`nullptr` = the analytic engine alone).
 * @param Styles Players to fight.
 * @param CareersPerStyle Careers per style and enemy type.
 * @param Fights Fights per career.
 * @param Seed Seed.
 * @return The report.
 */
inline EvalReport EvaluateCareers(const vector<EnemyData>& Types, shared_ptr<PolicyNet> Net, const vector<PlayStyle>& Styles, int CareersPerStyle, int Fights, uint64_t Seed){
  EvalReport R;
  Random Rng(Seed);
  vector<double> PlayerLost(Fights, 0.0), EnemyLost(Fights, 0.0), WinsBy(Fights, 0.0);
  double Seconds = 0, Breaks = 0, EnemyBreaks = 0, Wins = 0;
  int Count = 0;
  for(const EnemyData& Data : Types)
    for(const PlayStyle& Style : Styles)
      for(int c = 0; c < CareersPerStyle; c++){
        Enemy Foe(Data, Vector2(700, 436));
        Foe.enableBrain(nullptr, Net, Seed + Count * 13 + 1);
        for(int f = 0; f < Fights; f++){
          FightResult Result = SimulateFight(Foe, Style, Rng);
          PlayerLost[f] += Result.playerDamage.raw();
          EnemyLost[f] += Result.enemyDamage.raw();
          Seconds += Result.seconds.raw();
          Breaks += Result.playerBreaks;
          EnemyBreaks += Result.enemyBreaks;
          Wins += Result.enemyWon ? 1 : 0;
          WinsBy[f] += Result.enemyWon ? 1 : 0;
          R.fights++;
        }
        Count++;
      }
  double TotalP = 0, TotalE = 0;
  for(int f = 0; f < Fights; f++){
    R.ratioByFight.push_back(PlayerLost[f] / Max(EnemyLost[f], 1.0));
    R.winByFight.push_back(WinsBy[f] / Max(Count, 1));
    TotalP += PlayerLost[f];
    TotalE += EnemyLost[f];
  }
  R.damageRatio = TotalP / Max(TotalE, 1.0);
  R.breakRate = Breaks / Max(Seconds / 60, 1.0);
  R.enemyBreakRate = EnemyBreaks / Max(Seconds / 60, 1.0);
  R.winRate = Wins / Max(R.fights, 1);
  R.careers = Count;
  R.adaptation = R.ratioByFight.back() - R.ratioByFight.front();
  return R;
}

/**
 * @brief Profile ablation: how much do the network's scores change when the profile input is zeroed? A network that ignores the profile cannot adapt.
 *
 * @param Net Network.
 * @param Samples Samples with real profiles.
 * @return Mean absolute score change in HP.
 */
inline double ProfileSensitivity(PolicyNet& Net, const vector<Sample>& Samples){
  double Sum = 0;
  size_t Count = 0;
  for(const Sample& X : Samples){
    NetOutput A = Net.forward(X.state, X.profile, X.actions);
    NetOutput B = Net.forward(X.state, vector<float>(X.profile.size(), 0.0f), X.actions);
    for(size_t i = 0; i < A.score.size(); i++){
      Sum += fabs(A.score[i] - B.score[i]);
      Count++;
    }
  }
  return Count ? Sum / Count : 0;
}
