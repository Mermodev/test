#pragma once
#include <cstdint>
#include <fstream>
#include <vector>
#include "Career.h"

// --- Dataset ---
/**
 * @brief One training sample of stage A (distillation of the value engine): the network inputs of a decision and the analytic teacher values.
 */
struct Sample{
  vector<float> state;
  vector<float> profile;
  vector<vector<float>> actions;
  vector<float> teacher;
  float intent[3] = {0, 0, 0};
  float pAttack = 0;
  float time = 0;
};

/**
 * @brief Collects samples while fights are simulated: the teacher of every candidate is its analytic value `V`, the intent label is the analytic softmax.
 * The auxiliary label `pAttack` is filled by `Trainer::label` once the fight is over (did the player attack within the reference horizon).
 */
class DatasetRecorder{
public:
  vector<Sample> samples;

  /**
   * @brief Hooks the recorder to a brain: every decision of that brain is stored from now on.
   *
   * @param Brain Brain to record. It must outlive the recorder's use.
   */
  void attach(EnemyBrain& Brain){
    EnemyBrain* B = &Brain;
    Brain.onDecision = [this, B](const Situation& S, const DecideInput& In, const Decision& D){
      if(In.candidates.empty())
        return;
      Sample X;
      X.state = BuildStateFeatures(S, B->data, B->rules);
      for(const Double& V : B->store->profile(B->engine.cellsAt(S.offset, S.facing)))
        X.profile.push_back(static_cast<float>(V.raw()));
      for(size_t i = 0; i < In.candidates.size(); i++){
        const Candidate& C = In.candidates[i];
        Double Copies = C.kind == CandidateKind::Attack ? Double(B->basket.copies(C.index)) / B->data.ai.basketMaxCopies : Double(0);
        X.actions.push_back(BuildActionFeatures(C, In.evaluations[i], B->data, Copies, B->decider.repetition(B->data.ai, C)));
        X.teacher.push_back(static_cast<float>(In.analytic[i].raw()));
      }
      for(int k = 0; k < 3; k++)
        X.intent[k] = static_cast<float>(D.intentProbability[k].raw());
      X.time = static_cast<float>(B->clock.raw());
      samples.push_back(X);
    };
  }

  /**
   * @brief Labels the samples of one finished fight for the auxiliary head: 1 if the player started an attack within the reference horizon after the decision.
   * A fight without recorded attack times (a timeout) is dropped instead.
   *
   * @param Start Index of the first sample of the fight.
   * @param Brain The brain of the fight (its `lastAttackTimes` holds the attack starts).
   * @param Horizon Reference horizon in seconds.
   * @param Valid `false` to drop the samples of the fight.
   */
  void labelFight(size_t Start, const EnemyBrain& Brain, Double Horizon, bool Valid){
    if(!Valid){
      samples.resize(Start);
      return;
    }
    for(size_t i = Start; i < samples.size(); i++){
      samples[i].pAttack = 0;
      for(const Double& T : Brain.lastAttackTimes)
        if(T.raw() > samples[i].time && T.raw() <= samples[i].time + Horizon.raw()){
          samples[i].pAttack = 1;
          break;
        }
    }
  }

  /**
   * @brief Writes the samples to a binary file for the Python trainer (`tools/train_policy.py`). Layout: `"EAID"`, version u32, count u32, then per sample
   * `state[30] profile[22] n:u32 actions[n][28] teacher[n] intent[3] pAttack` as float32 (n is u32).
   *
   * @param Path File to write.
   * @return `true` on success.
   */
  bool save(const string& Path) const{
    ofstream File(Path, ios::binary);
    if(!File){
      LogError("Trainer.h", "DatasetRecorder::save", "Cannot write the dataset file.", {DEBUG_VAR(Path)});
      return false;
    }
    uint32_t Header[2] = {1, static_cast<uint32_t>(samples.size())};
    File.write("EAID", 4);
    File.write(reinterpret_cast<const char*>(Header), sizeof(Header));
    for(const Sample& X : samples){
      File.write(reinterpret_cast<const char*>(X.state.data()), X.state.size() * sizeof(float));
      File.write(reinterpret_cast<const char*>(X.profile.data()), X.profile.size() * sizeof(float));
      uint32_t N = static_cast<uint32_t>(X.actions.size());
      File.write(reinterpret_cast<const char*>(&N), sizeof(N));
      for(const vector<float>& A : X.actions)
        File.write(reinterpret_cast<const char*>(A.data()), A.size() * sizeof(float));
      File.write(reinterpret_cast<const char*>(X.teacher.data()), X.teacher.size() * sizeof(float));
      File.write(reinterpret_cast<const char*>(X.intent), sizeof(X.intent));
      File.write(reinterpret_cast<const char*>(&X.pAttack), sizeof(float));
    }
    LogInfo("Trainer.h", "DatasetRecorder::save", "Dataset written.", {DEBUG_VAR(Path), MakeVar("samples", samples.size())});
    return bool(File);
  }
};

// --- Losses ---
/**
 * @brief Stage A loss of one sample, the same formula the Python trainer uses: Huber on the scores against the teacher values (scaled by the reference
 * damage), cross entropy of the intent head against the analytic intent, and cross entropy of the auxiliary head against the observed label.
 *
 * @param Out Network output for the sample.
 * @param X The sample.
 * @param ReferenceDamage Damage used to scale the scores.
 * @return The loss, 0 or more.
 */
inline Double DistillationLoss(const NetOutput& Out, const Sample& X, Double ReferenceDamage){
  Double Loss = 0;
  for(size_t i = 0; i < X.teacher.size() && i < Out.score.size(); i++){
    Double D = (Double(Out.score[i]) - Double(X.teacher[i])) / ReferenceDamage;
    Loss += Abs(D) <= 1 ? D * D / 2 : Abs(D) - Double(0.5);
  }
  if(!X.teacher.empty())
    Loss /= Double(X.teacher.size());
  for(int k = 0; k < 3; k++)
    if(X.intent[k] > 0)
      Loss -= Double(X.intent[k]) * Log(Max(Double(Out.intent[k]), Double(1e-6)));
  Loss -= Double(X.pAttack) * Log(Max(Double(Out.pAttack), Double(1e-6))) + Double(1 - X.pAttack) * Log(Max(Double(1 - Out.pAttack), Double(1e-6)));
  return Loss;
}

// --- Trainer ---
/**
 * @brief The training pipeline of the spec, as a scaffold. Stage A (data generation and the distillation loss) works; the optimiser and the PPO stage
 * are done outside C++ (see `tools/train_policy.py`), the C++ side only produces data, measures, and loads the exported `EAIN` weights.
 */
struct Trainer{
  /**
   * @brief Stage A data: runs careers of the enemy against every default style and records every decision with its analytic teacher values.
   *
   * @param Data Enemy data.
   * @param Careers Careers per style (each a new enemy and a new profile, so the whole range from empty to well known profiles is covered).
   * @param FightsPerCareer Fights in each career.
   * @param Out Receives the dataset.
   * @param Seed Base seed.
   */
  static void generate(const EnemyData& Data, int Careers, int FightsPerCareer, DatasetRecorder& Out, uint64_t Seed = 100){
    int Index = 0;
    for(const PlayStyle& Style : DefaultStyles())
      for(int c = 0; c < Careers; c++){
        Enemy Foe(Data, Vector2(700, 436));
        Foe.enableBrain(nullptr, nullptr, Seed + Index);
        Out.attach(*Foe.brain);
        RunCareer(Foe, Style, FightsPerCareer, Seed + 31 * Index);
        Index++;
      }
    LogInfo("Trainer.h", "Trainer::generate", "Stage A data generated.", {MakeVar("samples", Out.samples.size())});
  }

  /**
   * @brief Measures a whole dataset with the loss above, so a trained network can be compared with an untrained one before it is shipped.
   *
   * @param Net The network.
   * @param Samples The samples.
   * @param ReferenceDamage Scale of the scores.
   * @return Mean loss, 0 for an empty set.
   */
  static Double evaluate(PolicyNet& Net, const vector<Sample>& Samples, Double ReferenceDamage){
    if(Samples.empty())
      return 0;
    Double Sum = 0;
    for(const Sample& X : Samples)
      Sum += DistillationLoss(Net.forward(X.state, X.profile, X.actions), X, ReferenceDamage);
    return Sum / Double(Samples.size());
  }
};
