#include <cstdlib>
#include <iostream>
#include <string>
#include "../../../lib/Math/Math.h"
#include "Learner.h"

/**
 * Usage: tune_ai [--assets DIR] [--trials N] [--refine N] [--careers N] [--seed N]
 * Tunes the analytic engine's parameters in the simulator (spec "Tuning order"): random search, then hill climbing around the best set. The score is the
 * win rate of the enemy against the training players, with later fights (after it has learned) counting double. The held-out players are never used.
 * Prints the best values as `[ai]` lines that are the same for all three enemy types.
 */
struct Knob{
  const char* key;
  double low;
  double high;
};

static double Score(const EvalReport& R){
  double Early = 0, Late = 0;
  int E = 0, L = 0;
  for(size_t f = 0; f < R.winByFight.size(); f++){
    if(f < 2){
      Early += R.winByFight[f];
      E++;
    }
    else{
      Late += R.winByFight[f];
      L++;
    }
  }
  double Ratio = min(R.damageRatio, 2.0) / 2;
  return 0.5 * Early / max(E, 1) + 1.0 * Late / max(L, 1) + 0.3 * Ratio;
}

int main(int argc, char** argv){
  string Assets = "assets/test_enemy";
  int Trials = 20, Refine = 12, Careers = 2;
  uint64_t Seed = 3;
  for(int i = 1; i + 1 < argc; i += 2){
    string Arg = argv[i];
    string Val = argv[i + 1];
    if(Arg == "--assets")
      Assets = Val;
    else if(Arg == "--trials")
      Trials = atoi(Val.c_str());
    else if(Arg == "--refine")
      Refine = atoi(Val.c_str());
    else if(Arg == "--careers")
      Careers = atoi(Val.c_str());
    else if(Arg == "--seed")
      Seed = static_cast<uint64_t>(atoll(Val.c_str()));
  }
  Assets = ResolveAssets(Assets);
  SetLogMinType(2);
  vector<EnemyData> Base(6);
  const char* Names[6] = {"knight", "berserker", "warden", "assassin", "brute", "duelist"};
  for(int t = 0; t < 6; t++)
    if(!LoadEnemyData(EnemyFile(Assets, Names[t]), Base[t]))
      return 1;
  Population Pop(40, 5);
  vector<PlayStyle> Styles = DefaultStyles();
  for(int i = 0; i < 6; i++)
    Styles.push_back(Pop.train[5 + i]);
  vector<Knob> Knobs = {{"lambda", 0.2, 1.6}, {"beta", 0.0, 0.5}, {"idleWait", 0.2, 1.5}, {"gap", 0.2, 1.0}, {"parryP0", 0.2, 0.8}, {"blockB0", 0.1, 0.6},
                        {"kappaCounter", 0.2, 1.0}, {"psi", 0.4, 1.0}, {"gRateFloor", 0.1, 3.0}, {"softmaxTau", 0.05, 0.3}, {"priorStrength", 2, 12}};
  auto Current = [&](const char* Key){
    Double* Slot = AiNumberSlot(Base[0].ai, Key);
    return Slot ? Slot->raw() : 0.0;
  };
  vector<double> Best(Knobs.size());
  for(size_t k = 0; k < Knobs.size(); k++)
    Best[k] = Current(Knobs[k].key);
  auto Evaluate = [&](const vector<double>& Values){
    vector<EnemyData> Types = Base;
    for(EnemyData& D : Types)
      for(size_t k = 0; k < Knobs.size(); k++)
        SetAiValue(D.ai, Knobs[k].key, Double(Values[k]));
    EvalReport R = EvaluateCareers(Types, nullptr, Styles, Careers, 5, Seed + 11);
    return Score(R);
  };
  double BestScore = Evaluate(Best);
  cout << "start: score " << BestScore << "\n";
  Random Rng(Seed);
  for(int t = 0; t < Trials; t++){
    vector<double> V(Knobs.size());
    for(size_t k = 0; k < Knobs.size(); k++)
      V[k] = Knobs[k].low + Rng.nextUnit() * (Knobs[k].high - Knobs[k].low);
    double S = Evaluate(V);
    cout << "trial " << t + 1 << ": " << S << (S > BestScore ? "  <- best" : "") << "\n";
    if(S > BestScore){
      BestScore = S;
      Best = V;
    }
  }
  for(int r = 0; r < Refine; r++){
    vector<double> V = Best;
    for(size_t k = 0; k < Knobs.size(); k++)
      if(Rng.chance(Double(0.4)))
        V[k] = max(Knobs[k].low, min(Knobs[k].high, V[k] + Rng.nextNormal() * (Knobs[k].high - Knobs[k].low) * 0.12));
    double S = Evaluate(V);
    cout << "refine " << r + 1 << ": " << S << (S > BestScore ? "  <- best" : "") << "\n";
    if(S > BestScore){
      BestScore = S;
      Best = V;
    }
  }
  cout << "best score " << BestScore << "\n[ai] values:\n";
  for(size_t k = 0; k < Knobs.size(); k++)
    cout << Knobs[k].key << " = " << Best[k] << "\n";
  return 0;
}
