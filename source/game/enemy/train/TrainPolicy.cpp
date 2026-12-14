#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include "../../../lib/Math/Math.h"
#include "Learner.h"

/**
 * Usage: train_policy [--assets DIR] [--out FILE] [--careersA N] [--epochs N] [--iters N] [--careersB N] [--eval N] [--seed N]
 * Trains the decision network of the adaptive enemy completely in C++: stage A distillation of the value engine, stage B PPO over simulated careers
 * against a population of simulated players (20 percent held out), then the selection metrics. The weights are written to FILE only when the selection
 * criteria pass (they are always written to FILE.candidate).
 */
int main(int argc, char** argv){
  string Assets = "assets/test_enemy";
  string Out;
  int CareersA = 150, Epochs = 12, Iters = 20, CareersB = 12, EvalCareers = 2;
  uint64_t Seed = 1;
  for(int i = 1; i + 1 < argc; i += 2){
    string Arg = argv[i];
    string Val = argv[i + 1];
    if(Arg == "--assets")
      Assets = Val;
    else if(Arg == "--out")
      Out = Val;
    else if(Arg == "--careersA")
      CareersA = atoi(Val.c_str());
    else if(Arg == "--epochs")
      Epochs = atoi(Val.c_str());
    else if(Arg == "--iters")
      Iters = atoi(Val.c_str());
    else if(Arg == "--careersB")
      CareersB = atoi(Val.c_str());
    else if(Arg == "--eval")
      EvalCareers = atoi(Val.c_str());
    else if(Arg == "--seed")
      Seed = static_cast<uint64_t>(atoll(Val.c_str()));
  }
  Assets = ResolveAssets(Assets);
  if(Out.empty())
    Out = Assets + "/policy.bin";
  SetLogMinType(2);
  auto Start = chrono::steady_clock::now();
  auto Elapsed = [&](){
    return chrono::duration<double>(chrono::steady_clock::now() - Start).count();
  };
  vector<EnemyData> Types(6);
  const char* Names[6] = {"knight", "berserker", "warden", "assassin", "brute", "duelist"};
  for(int t = 0; t < 6; t++)
    if(!LoadEnemyData(EnemyFile(Assets, Names[t]), Types[t]))
      return 1;
  Double Ref = Types[0].ai.referenceDamage;
  Population Pop(40, Seed + 5);
  cout << "population: " << Pop.train.size() << " training styles, " << Pop.heldOut.size() << " held out\n";

  DatasetRecorder Recorder;
  GenerateStageA(Types, Pop, CareersA, Recorder, Seed * 1000);
  vector<Sample> All = move(Recorder.samples);
  size_t Cut = All.size() * 9 / 10;
  vector<Sample> Train(All.begin(), All.begin() + Cut), Val(All.begin() + Cut, All.end());
  cout << "stage A data: " << Train.size() << " train, " << Val.size() << " validation samples (" << Elapsed() << " s)\n";

  shared_ptr<PolicyNet> Net = make_shared<PolicyNet>();
  Net->randomize(Seed);
  StageAReport Before = MeasureStageA(*Net, Val, Ref);
  TrainStageA(*Net, Train, Epochs, 2e-3f, Ref, Seed + 1);
  StageAReport After = MeasureStageA(*Net, Val, Ref);
  cout << "stage A: validation loss " << Before.loss << " -> " << After.loss << ", top-1 agreement " << After.top1 << ", aux accuracy " << After.auxAccuracy
       << ", intent agreement " << After.intentAgreement << " (" << Elapsed() << " s)\n";
  double Sensitivity = ProfileSensitivity(*Net, Val);
  cout << "profile sensitivity (mean score change when the profile is zeroed): " << Sensitivity << " HP\n";

  shared_ptr<PolicyNet> Anchor = make_shared<PolicyNet>(*Net);
  PolicyNet StageANet = *Net;
  ValueNet Critic;
  Adam OptP, OptV;
  PpoConfig Cfg;
  Random Rng(Seed + 9);
  for(int it = 0; it < Iters; it++){
    PpoStats Roll;
    vector<PpoSample> Data = CollectRollouts(Types, Pop, Net, Anchor, Critic, CareersB, Cfg, Rng, Roll);
    float Anneal = Iters > 1 ? 1.0f - 0.9f * static_cast<float>(it) / static_cast<float>(Iters - 1) : 1.0f;
    PpoStats S = PpoUpdate(*Net, Critic, OptP, OptV, Data, Cfg, Anneal, Ref, Rng);
    cout << "ppo " << it + 1 << "/" << Iters << ": decisions " << Data.size() << ", reward/decision " << Roll.meanReward << ", value loss " << S.valueLoss
         << ", kl " << S.kl << ", clip fraction " << S.clipFraction << ", anchor weight " << Anneal << " (" << Elapsed() << " s)\n";
  }

  int Fights = 5;
  EvalReport Analytic = EvaluateCareers(Types, nullptr, Pop.heldOut, EvalCareers, Fights, Seed + 77);
  shared_ptr<PolicyNet> A = make_shared<PolicyNet>(StageANet);
  EvalReport Distilled = EvaluateCareers(Types, A, Pop.heldOut, EvalCareers, Fights, Seed + 77);
  EvalReport Final = EvaluateCareers(Types, Net, Pop.heldOut, EvalCareers, Fights, Seed + 77);
  auto Print = [&](const char* Name, const EvalReport& R){
    cout << Name << ": damage ratio " << R.damageRatio << ", win rate " << R.winRate << ", player breaks/min " << R.breakRate << ", enemy breaks/min " << R.enemyBreakRate
         << ", adaptation gain (fight " << Fights << " - fight 1) " << R.adaptation << ", by fight";
    for(double V : R.ratioByFight)
      cout << " " << V;
    cout << "\n";
  };
  cout << "held-out evaluation (" << Final.fights << " fights each):\n";
  Print("  analytic engine only", Analytic);
  Print("  stage A network     ", Distilled);
  Print("  final network       ", Final);
  StageAReport FinalAgree = MeasureStageA(*Net, Val, Ref);
  cout << "final top-1 agreement with the teacher: " << FinalAgree.top1 << ", profile sensitivity " << ProfileSensitivity(*Net, Val) << " HP\n";

  Net->save(Out + ".candidate");
  bool Better = Final.damageRatio >= Analytic.damageRatio * 0.95;
  bool Agrees = After.top1 > 0.85;
  bool Reads = ProfileSensitivity(*Net, Val) > 0.05;
  cout << "selection: not worse than the analytic engine " << (Better ? "yes" : "NO") << ", top-1 > 0.85 " << (Agrees ? "yes" : "NO") << ", uses the profile " << (Reads ? "yes" : "NO")
       << ", adaptation gain > 0 " << (Final.adaptation > 0 ? "yes" : "no (reported only)") << "\n";
  if(Better && Agrees && Reads){
    Net->save(Out);
    cout << "shipped: " << Out << "\n";
  }
  else
    cout << "not shipped, the enemy keeps using the analytic engine (candidate: " << Out << ".candidate)\n";
  return 0;
}
