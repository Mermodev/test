#include <string>
#include <cstdlib>
#include "../../../lib/Math/Math.h"
#include "Trainer.h"

/**
 * Usage: train_data [--assets DIR] [--out FILE] [--careers N] [--fights N]
 * Generates the stage A dataset (analytic teacher values) for tools/train_policy.py.
 */
int main(int argc, char** argv){
  string Assets = "assets/test_enemy";
  string Enemy = "knight";
  string Out = "build/train_data.bin";
  int Careers = 2;
  int Fights = 4;
  for(int i = 1; i + 1 < argc; i += 2){
    string Arg = argv[i];
    if(Arg == "--assets")
      Assets = argv[i + 1];
    else if(Arg == "--enemy")
      Enemy = argv[i + 1];
    else if(Arg == "--out")
      Out = argv[i + 1];
    else if(Arg == "--careers")
      Careers = atoi(argv[i + 1]);
    else if(Arg == "--fights")
      Fights = atoi(argv[i + 1]);
  }
  SetLogMinType(1);
  EnemyData Data;
  Assets = ResolveAssets(Assets);
  if(!LoadEnemyData(EnemyFile(Assets, Enemy), Data))
    return 1;
  DatasetRecorder Recorder;
  Trainer::generate(Data, Careers, Fights, Recorder);
  return Recorder.save(Out) ? 0 : 1;
}
