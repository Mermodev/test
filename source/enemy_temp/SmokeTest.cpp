// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#include <string>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include "../lib/Math/Math.h"
#include "World.h"
#include "../game/Sprite.h"
#include "../game/enemy/train/Trainer.h"
#include "../game/enemy/train/Learner.h"

int Failures = 0;
int Checks = 0;

#define CHECK(Condition) do{ Checks++; if(!(Condition)){ Failures++; cout << "FAILED: " << #Condition << "  (line " << __LINE__ << ")\n"; } }while(0)

const double Dt = 1.0 / 60;

void Run(World& Scene, int Steps, InputState In = InputState()){
  for(int i = 0; i < Steps; i++){
    Scene.step(Dt, In);
    In.clearPressed();
  }
}

InputState Press(Action Which){
  InputState In;
  In.set(Which, true);
  return In;
}

InputState Hold(Action Which){
  InputState In;
  In.set(Which);
  return In;
}

EnemyData PassiveData(EnemyData Data){
  for(EnemyAttackData& Attack : Data.attacks)
    Attack.weight = 0;
  return Data;
}

int main(int argc, char** argv){
  string Assets = ResolveAssets(argc > 1 ? argv[1] : "assets/test_enemy");
  EnemyData Data;
  CHECK(LoadEnemyData(EnemyFile(Assets, "knight"), Data));
  CHECK(Data.attacks.size() == 6);
  CHECK(FindEnemyNames(Assets).size() == 6);
  for(const char* Name : {"berserker", "warden", "assassin", "brute", "duelist"}){
    EnemyData Other;
    CHECK(LoadEnemyData(EnemyFile(Assets, Name), Other));
    CHECK(Other.attacks.size() >= 5 && Other.moves.size() == Data.moves.size());
    CHECK(Other.ai.priorStrength == Data.ai.priorStrength && Other.ai.lambda == Data.ai.lambda && Other.ai.network == Data.ai.network);
    CHECK(Other.ai.aCurve.at(50) != Data.ai.aCurve.at(50));
  }
  Data.ai.parryP0 = 0;
  Data.ai.blockB0 = 0;
  CHECK(Data.health == 300);
  EnemyData Missing;
  CHECK(!LoadEnemyData(EnemyFile(Assets, "does_not_exist"), Missing));

  {
    World Scene{Level(), PassiveData(Data)};
    Run(Scene, 60);
    CHECK(Scene.player.body.onGround);
    CHECK(Scene.enemy.position.y.raw() == 692);
    double StartX = Scene.player.body.position.x.raw();
    Run(Scene, 30, Hold(Action::Right));
    CHECK(Scene.player.body.position.x.raw() > StartX + 50);
    CHECK(Scene.player.facing == 1);
    Run(Scene, 60);
    CHECK(Abs(Scene.player.body.velocity.x).raw() < 1);
    Run(Scene, 1, Press(Action::Jump));
    Run(Scene, 1, Hold(Action::Jump));
    CHECK(!Scene.player.body.onGround);
    double Top = 1e9;
    for(int i = 0; i < 90; i++){
      Run(Scene, 1, Hold(Action::Jump));
      Top = min(Top, Scene.player.body.position.y.raw());
    }
    CHECK(Top < 712 - 60);
    Run(Scene, 90);
    CHECK(Scene.player.body.onGround);
    Run(Scene, 600, Hold(Action::Left));
    CHECK(Scene.player.body.position.x.raw() > 32);
    Run(Scene, 1200, Hold(Action::Right));
    CHECK(Scene.player.body.position.x.raw() + 12 <= Scene.enemy.body().bounds().min.x.raw() + 0.01);
    CHECK(Scene.player.body.position.x.raw() < Scene.level.width().raw());
  }

  {
    World Scene{Level(), PassiveData(Data)};
    Run(Scene, 30);
    Scene.player.body.position.x = Scene.enemy.body().bounds().min.x - 12 - 20;
    Scene.player.facing = 1;
    Run(Scene, 5);
    double Before = Scene.enemy.health.raw();
    int ActiveFrames = 0;
    Strike Probe;
    InputState In = Press(Action::Attack);
    for(int i = 0; i < 40; i++){
      Scene.step(Dt, In);
      In.clearPressed();
      if(Scene.player.attackStrike(Probe))
        ActiveFrames++;
    }
    CHECK(ActiveFrames > 0);
    CHECK(Scene.enemy.health.raw() == Before - 10);
    CHECK(Scene.enemy.state != EnemyState::Stunned);
    Run(Scene, 30);
    Run(Scene, 1, Press(Action::Heavy));
    Run(Scene, 60);
    CHECK(Scene.enemy.health.raw() == Before - 10 - 28);
    CHECK(Scene.enemy.position.x.raw() == Scene.level.enemyFeet.x.raw());
  }

  {
    World Scene{Level(), Data};
    double EnemyX = Scene.enemy.position.x.raw();
    Scene.player.body.position.x = Scene.enemy.body().bounds().min.x - 12 - 30;
    double Start = Scene.player.health.raw();
    bool SawWindup = false;
    bool SawActive = false;
    for(int i = 0; i < 60 * 12; i++){
      Scene.step(Dt, InputState());
      SawWindup = SawWindup || Scene.enemy.state == EnemyState::Windup;
      SawActive = SawActive || Scene.enemy.state == EnemyState::Active;
    }
    CHECK(SawWindup);
    CHECK(SawActive);
    CHECK(Scene.player.health.raw() < Start);
    CHECK(Scene.enemy.position.x.raw() > Scene.level.tile.raw() && Scene.enemy.position.x.raw() < Scene.level.width().raw() - Scene.level.tile.raw() && EnemyX > 0);
    InputState Restart = Press(Action::Restart);
    Scene.step(Dt, Restart);
    CHECK(Scene.player.health.raw() == 100);
    CHECK(Scene.enemy.health.raw() == Data.health.raw());
  }

  {
    World Scene{Level(), PassiveData(Data)};
    Run(Scene, 30);
    Run(Scene, 1, Press(Action::Dodge));
    CHECK(Scene.player.state == PlayerState::Dodge);
    CHECK(Scene.player.invulnerable > 0);
    Strike Blow;
    Blow.area = Scene.player.hitbox();
    Blow.damage = 30;
    Blow.team = Team::Enemy;
    CHECK(!Scene.player.takeHit(Blow));
    CHECK(Scene.player.health == 100);
    Run(Scene, 40);
    Run(Scene, 70);
    CHECK(Scene.player.takeHit(Blow));
    CHECK(Scene.player.health == 70);
    CHECK(!Scene.player.takeHit(Blow));
  }

  {
    World Scene{Level(), PassiveData(Data)};
    Run(Scene, 30);
    Scene.player.body.position.x = Scene.enemy.body().bounds().min.x - 12 - 20;
    Scene.player.facing = 1;
    Run(Scene, 5);
    Scene.enemy.state = EnemyState::Windup;
    Scene.enemy.attackIndex = 0;
    Scene.enemy.timer = 5;
    Scene.enemy.duration = 5;
    Run(Scene, 1, Press(Action::Heavy));
    Run(Scene, 40);
    CHECK(Scene.enemy.state == EnemyState::Stunned);
  }

  {
    World Scene{Level(), PassiveData(Data)};
    Run(Scene, 30);
    Scene.player.body.position.x = Scene.enemy.body().bounds().min.x - 12 - 20;
    Scene.player.facing = 1;
    for(int Round = 0; Round < 40 && !Scene.enemyDead(); Round++){
      Run(Scene, 1, Press(Action::Heavy));
      Run(Scene, 40);
      if(!Scene.enemyDead())
        Scene.enemy.state = EnemyState::Idle;
    }
    CHECK(Scene.enemyDead());
    CHECK(Scene.enemy.health.raw() == 0);
  }


  {
    Hitbox L(Polygon(vector<Point>{Point(0, 0), Point(40, 0), Point(40, 10), Point(10, 10), Point(10, 40), Point(0, 40)}));
    CHECK(L.size() == 2);
    CHECK(Abs(L.area() - 700).raw() < 1e-6);
    CHECK(!L.overlaps(Hitbox::Rect(30, 30, 10, 10)));
    CHECK(L.overlaps(Hitbox::Rect(5, 30, 6, 6)));
    CHECK(!Hitbox::Rect(0, 0, 10, 10).overlaps(Hitbox::Rect(10, 0, 10, 10)));
    Hitbox Clockwise(Polygon(vector<Point>{Point(0, 0), Point(0, 10), Point(10, 10), Point(10, 0)}));
    CHECK(Clockwise.size() == 1 && Clockwise.pieces[0].isCounterClockwise());
    Hitbox Mirror = L.placed(Vector2(100, 0), -1);
    CHECK(Abs(Mirror.bounds().min.x - 60).raw() < 1e-6 && Abs(Mirror.bounds().max.x - 100).raw() < 1e-6);
    CHECK(Mirror.pieces[0].isCounterClockwise());
    Vector2 Out;
    CHECK(Hitbox::Rect(0, 0, 10, 10).penetration(Hitbox::Rect(8, 0, 10, 10), Out) && Abs(Out.x + 2).raw() < 1e-6);
    Double Push;
    CHECK(Hitbox::Rect(0, 0, 10, 10).pushAlong(Hitbox::Rect(8, 0, 10, 10), Vector2(-1, 0), Push) && Abs(Push - 2).raw() < 1e-6);
    Hitbox Bad;
    CHECK(Bad.add(Polygon(vector<Point>{Point(0, 0), Point(1, 1)})) == 0 && Bad.empty());
  }

  {
    CHECK(Data.bodyHitbox.size() == 1);
    CHECK(Data.attacks[0].hitbox.size() >= 2);
    CHECK(Data.attacks[2].hitbox.size() == 2);
    World Scene{Level(), PassiveData(Data)};
    Scene.enemy.facing = 1;
    Scene.enemy.state = EnemyState::Windup;
    Scene.enemy.attackIndex = 2;
    Hitbox AreaRight;
    CHECK(Scene.enemy.attackArea(AreaRight));
    Scene.enemy.facing = -1;
    Hitbox AreaLeft;
    Scene.enemy.attackArea(AreaLeft);
    Scene.enemy.attackIndex = 0;
    Scene.enemy.facing = 1;
    Hitbox ClawRight;
    Scene.enemy.attackArea(ClawRight);
    Scene.enemy.facing = -1;
    Hitbox ClawLeft;
    Scene.enemy.attackArea(ClawLeft);
    Double Ex = Scene.enemy.position.x;
    CHECK(Abs((ClawRight.bounds().min.x - Ex) + (ClawLeft.bounds().max.x - Ex)).raw() < 1e-6);
    CHECK(ClawRight.bounds().min.x > Ex);
    CHECK(ClawLeft.bounds().max.x < Ex);
  }

  {
    CellGrid Grid;
    CHECK(Grid.valid() && Grid.cells() == 18);
    for(int Angle = 0; Angle < 360; Angle += 17)
      for(int Dist = 5; Dist < 240; Dist += 23){
        Vector2 Off(Cos(Double(Angle) * 3.14159265 / 180) * Dist, Sin(Double(Angle) * 3.14159265 / 180) * Dist);
        CellWeights W = MapCells(Grid, Off, 1, 110);
        Double Sum = 0;
        for(const auto& P : W.w)
          Sum += P.second;
        CHECK(W.inRange() && Abs(Sum - 1).raw() < 1e-9);
      }
    CHECK(!MapCells(Grid, Vector2(400, 0), 1, 110).inRange());
    CoverTable Cover;
    Cover.build(Grid, Data.attacks, Data.ai.referenceReach, 12);
    CellWeights Front = MapCells(Grid, Vector2(60, 0), 1, 110);
    CellWeights Behind = MapCells(Grid, Vector2(-60, 0), 1, 110);
    CHECK(Cover.runtime(0, Front) > 0.3);
    CHECK(Cover.runtime(0, Behind) < 0.05);
    CHECK(Cover.runtime(2, Behind) > 0.1);
    vector<Double> P = WaterFill({0.9, 0.05, 0.05}, 0.05, 0.65);
    CHECK(Abs(P[0] - 0.65).raw() < 1e-9 && Abs(P[0] + P[1] + P[2] - 1).raw() < 1e-9);
    vector<Double> Sm = Softmax({1000, 0, -1000}, 0.1);
    CHECK(Abs(Sm[0] - 1).raw() < 1e-9);
    CHECK(Abs(PlayerDecayTable(PlayerRules()).at(3) - 12).raw() < 0.01);
    CHECK(EffectiveWindow(10, 0, PlayerRules()) == 0);
    CHECK(Abs(ScaledParry(0.5, 2) - 0.75).raw() < 1e-9);
  }

  {
    CellGrid Grid;
    ModelStore Store(Grid, Data.ai);
    CellWeights Here = MapCells(Grid, Vector2(60, 0), 1, 110);
    double Before = Store.read("Slash", "slash", Here).p[ReplyDodge].raw();
    FightLog Log;
    for(int i = 0; i < 10; i++){
      Observation O;
      O.attackKey = "Slash";
      O.familyKey = "slash";
      O.cells = Here;
      O.reply = ReplyDodge;
      Log.replies.push_back(O);
    }
    Store.commit(Log, true);
    double After = Store.read("Slash", "slash", Here).p[ReplyDodge].raw();
    CHECK(After > Before + 0.2);
    double Other = Store.read("Overhead", "heavy", Here).p[ReplyDodge].raw();
    CHECK(Other > Before && Other < After);
    Store.commit(Log, false, 4);
    CHECK(Store.fights == 2);
    Store.save("test_profile.txt");
    ModelStore Loaded(Grid, Data.ai);
    CHECK(Loaded.load("test_profile.txt"));
    CHECK(Abs(Loaded.read("Slash", "slash", Here).p[ReplyDodge] - Store.read("Slash", "slash", Here).p[ReplyDodge]).raw() < 1e-9);
    PolicyNet Net;
    CHECK(!Net.usable());
    Net.randomize(5);
    CHECK(Net.usable() && Net.weights.size() == 20165);
    Net.save("test_net.bin");
    PolicyNet Net2;
    CHECK(Net2.load("test_net.bin") && Net2.weights == Net.weights);
    vector<float> Zero(NetActionSize, 0.0f);
    NetOutput Out = Net.forward(vector<float>(NetStateSize, 0.1f), vector<float>(NetProfileSize, 0.1f), {Zero, Zero});
    CHECK(Out.score.size() == 2 && Abs(Double(Out.intent[0] + Out.intent[1] + Out.intent[2]) - 1).raw() < 1e-5);
  }

  {
    Enemy Foe(Data, Vector2(700, 436));
    Foe.enableBrain(nullptr, nullptr, 11);
    Percept P;
    P.body = Hitbox::Rect(640, 456, 24, 48);
    P.arenaLeft = 40;
    P.arenaRight = 920;
    for(int i = 0; i < 400; i++)
      Foe.update(Dt, P);
    CHECK(Foe.brain->last.rows.size() > 0);
    CHECK(Foe.health == Data.health);
    Foe.data.ai.parryP0 = 0;
    Foe.data.ai.blockB0 = 0;
    if(Foe.brain)
      Foe.brain->data.ai.parryP0 = 0;
    Strike Hit;
    Hit.area = Foe.body();
    Hit.damage = 10;
    Hit.sigmaBlock = 40;
    Hit.sigmaParry = 3;
    Hit.sigmaRecoil = 6;
    Foe.state = EnemyState::Idle;
    DefenseOutcome O = Foe.receive(Hit);
    CHECK(O.result == DefenseResult::Hit);
    CHECK(Foe.health.raw() == Data.health.raw() - 10);
    for(int i = 0; i < 6 && Foe.state != EnemyState::Stunned; i++)
      Foe.receive(Hit);
    CHECK(Foe.state == EnemyState::Stunned);
    CHECK(Foe.meter.staggered());
    double Hp = Foe.health.raw();
    O = Foe.receive(Hit);
    CHECK(O.result == DefenseResult::StaggerHit);
    CHECK(Foe.health.raw() == Hp - 30);
    CHECK(Foe.state == EnemyState::Idle);
  }

  {
    Strike Hit;
    Hit.damage = 20;
    Hit.sigmaBlock = 10;
    Hit.sigmaParry = 3;
    Hit.sigmaRecoil = 6;
    PlayerRules Rules;
    Meter M;
    PlayerStance Stance;
    Stance.parrying = true;
    Stance.parryElapsed = 4.0 / 60;
    DefenseOutcome O = ResolvePlayerDefense(Hit, Stance, M, Rules);
    CHECK(O.result == DefenseResult::Parried && O.damage == 0 && O.recoil.raw() == 6 && M.value.raw() == 3);
    Stance.parryElapsed = 30.0 / 60;
    O = ResolvePlayerDefense(Hit, Stance, M, Rules);
    CHECK(O.result == DefenseResult::Hit && O.hasError);
    Stance = PlayerStance();
    Stance.blocking = true;
    Meter Fresh;
    O = ResolvePlayerDefense(Hit, Stance, Fresh, Rules);
    CHECK(O.result == DefenseResult::Blocked && O.damage == 0 && Fresh.value.raw() == 10);
    Hit.parryMultiplier = 0;
    Stance = PlayerStance();
    Stance.parrying = true;
    Stance.parryElapsed = 0.05;
    O = ResolvePlayerDefense(Hit, Stance, Fresh, Rules);
    CHECK(O.result == DefenseResult::Hit);
  }

  {
    Enemy Foe(Data, Vector2(700, 436));
    Percept P;
    P.body = Hitbox::Rect(300, 456, 24, 48);
    P.arenaLeft = 40;
    P.arenaRight = 920;
    P.hasGround = true;
    P.groundY = 456 + 24 + 24;
    double Ground = Foe.position.y.raw();
    EnemyMoveData Hop;
    Foe.data.moves.push_back(Hop);
    Foe.data.moves.back().jump = 500;
    Foe.moveIndex = int(Foe.data.moves.size()) - 1;
    Foe.velocityY = -500;
    Foe.airborne = true;
    Foe.update(Dt, P);
    CHECK(Foe.position.y.raw() < Ground);
    for(int i = 0; i < 120; i++)
      Foe.update(Dt, P);
    CHECK(!Foe.airborne);
  }

  {
    Random Rng(3);
    Enemy Foe(Data, Vector2(700, 436));
    Foe.enableBrain(nullptr, nullptr, 21);
    FightResult R = SimulateFight(Foe, DefaultStyles()[1], Rng, nullptr, 40);
    CHECK(R.enemyAttacks > 0);
    CHECK(R.seconds > 1);
    CHECK(Foe.brain->store->fights == (R.timeout ? 0 : 1));
    DatasetRecorder Recorder;
    Enemy Other(Data, Vector2(700, 436));
    Other.enableBrain(nullptr, nullptr, 22);
    Recorder.attach(*Other.brain);
    SimulateFight(Other, DefaultStyles()[3], Rng, nullptr, 20);
    CHECK(Recorder.samples.size() > 10);
    CHECK(Recorder.save("test_data.bin"));
    PolicyNet Net;
    Net.randomize(2);
    CHECK(Trainer::evaluate(Net, Recorder.samples, 15) > 0);
  }

  {
    PolicyNet Net;
    Net.randomize(4);
    Random Rng(8);
    vector<float> State(NetStateSize), Profile(NetProfileSize);
    for(float& V : State)
      V = static_cast<float>(Rng.nextUnit());
    for(float& V : Profile)
      V = static_cast<float>(Rng.nextUnit());
    vector<vector<float>> Actions(4, vector<float>(NetActionSize));
    for(auto& A : Actions)
      for(float& V : A)
        V = static_cast<float>(Rng.nextUnit());
    NetTrace Trace;
    NetForwardTrace(Net, State, Profile, Actions, Trace);
    NetOutput Ref = Net.forward(State, Profile, Actions);
    bool Same = true;
    for(size_t i = 0; i < Ref.score.size(); i++)
      Same = Same && fabs(Ref.score[i] - Trace.out.score[i]) < 1e-4;
    CHECK(Same && fabs(Ref.pAttack - Trace.out.pAttack) < 1e-5 && fabs(Ref.intent[1] - Trace.out.intent[1]) < 1e-5);
    vector<float> Weights(4);
    for(float& V : Weights)
      V = static_cast<float>(Rng.nextUnit() - 0.5);
    float AuxWeight = 0.7f;
    auto Loss = [&](PolicyNet& N){
      NetTrace T;
      NetForwardTrace(N, State, Profile, Actions, T);
      float L = AuxWeight * T.auxLogit;
      for(size_t i = 0; i < Weights.size(); i++)
        L += Weights[i] * T.out.score[i];
      return L;
    };
    vector<float> Grad(PolicyNet::WeightCount, 0.0f);
    float NoIntent[3] = {0, 0, 0};
    NetBackward(Net, Trace, Weights, NoIntent, AuxWeight, Grad);
    int Bad = 0, Tested = 0;
    for(int k = 0; k < 60; k++){
      size_t Index = static_cast<size_t>(Rng.nextUnit() * PolicyNet::WeightCount) % PolicyNet::WeightCount;
      float Old = Net.weights[Index];
      float Step = 1e-2f;
      Net.weights[Index] = Old + Step;
      float Up = Loss(Net);
      Net.weights[Index] = Old - Step;
      float Down = Loss(Net);
      Net.weights[Index] = Old;
      float Numeric = (Up - Down) / (2 * Step);
      if(fabs(Numeric) < 1e-4 && fabs(Grad[Index]) < 1e-4)
        continue;
      Tested++;
      if(fabs(Numeric - Grad[Index]) > 0.05 * fabs(Numeric) + 2e-3)
        Bad++;
    }
    CHECK(Tested > 10 && Bad <= 2);
    vector<float> Grad2(PolicyNet::WeightCount, 0.0f);
    float Logit[3] = {0.3f, -0.2f, 0.5f};
    vector<float> Zero(4, 0.0f);
    NetBackward(Net, Trace, Zero, Logit, 0.0f, Grad2);
    auto IntentLoss = [&](PolicyNet& N){
      NetTrace T;
      NetForwardTrace(N, State, Profile, Actions, T);
      return Logit[0] * T.Logits[0] + Logit[1] * T.Logits[1] + Logit[2] * T.Logits[2];
    };
    size_t Layer7 = PolicyNet::offset(7), Layer6 = PolicyNet::offset(6);
    Bad = 0;
    for(int k = 0; k < 20; k++){
      size_t Index = (k < 10 ? Layer7 : Layer6) + static_cast<size_t>(Rng.nextUnit() * 90) % 90;
      float Old = Net.weights[Index];
      Net.weights[Index] = Old + 1e-2f;
      float Up = IntentLoss(Net);
      Net.weights[Index] = Old - 1e-2f;
      float Down = IntentLoss(Net);
      Net.weights[Index] = Old;
      float Numeric = (Up - Down) / 2e-2f;
      if(fabs(Numeric - Grad2[Index]) > 0.05 * fabs(Numeric) + 2e-3)
        Bad++;
    }
    CHECK(Bad <= 1);
  }

  {
    DecisionTrace Tr;
    Tr.actionSampled = true;
    Tr.set = {0, 1, 2};
    Tr.offset = {0.1, -0.2, 0.0};
    Tr.pickPos = 1;
    Tr.temperature = 1.5;
    Tr.omega = 0.3;
    Tr.delta = 7.5;
    Tr.intentSampled = true;
    Tr.intent = 0;
    for(int k = 0; k < 3; k++){
      Tr.feasible[k] = true;
      Tr.analyticIntent[k] = 1.0 / 3;
    }
    Tr.mix = 0.3;
    Tr.intentMin = 0.03;
    vector<float> Analytic = {1.0f, 2.0f, -1.0f};
    NetOutput Out;
    Out.score = {0.5f, 2.5f, -0.5f};
    Out.intent[0] = 0.5f;
    Out.intent[1] = 0.3f;
    Out.intent[2] = 0.2f;
    vector<float> dScore(3, 0.0f);
    float dLogit[3] = {0, 0, 0};
    double LogP = PolicyLogProb(Tr, Analytic, Out, &dScore, dLogit, nullptr, nullptr);
    CHECK(LogP < 0 && LogP > -5);
    bool Good = true;
    for(int i = 0; i < 3; i++){
      NetOutput Up = Out, Down = Out;
      Up.score[i] += 1e-3f;
      Down.score[i] -= 1e-3f;
      double N = (PolicyLogProb(Tr, Analytic, Up, nullptr, nullptr, nullptr, nullptr) - PolicyLogProb(Tr, Analytic, Down, nullptr, nullptr, nullptr, nullptr)) / 2e-3;
      Good = Good && fabs(N - dScore[i]) < 1e-2;
    }
    CHECK(Good);
    double Total = 0;
    for(int pick = 0; pick < 3; pick++){
      Tr.pickPos = pick;
      Tr.intentSampled = false;
      Total += exp(PolicyLogProb(Tr, Analytic, Out, nullptr, nullptr, nullptr, nullptr));
    }
    CHECK(fabs(Total - 1) < 1e-6);
  }

  {
    EnemyData Knight;
    EnemyData Berserker;
    LoadEnemyData(EnemyFile(Assets, "knight"), Knight);
    LoadEnemyData(EnemyFile(Assets, "berserker"), Berserker);
    vector<EnemyData> Types = {Knight, Berserker};
    Population Pop(10, 2);
    CHECK(Pop.train.size() == 5 + 8 && Pop.heldOut.size() == 2);
    DatasetRecorder Recorder;
    GenerateStageA(Types, Pop, 3, Recorder, 5);
    CHECK(Recorder.samples.size() > 50);
    PolicyNet Net;
    Net.randomize(3);
    Double Before = Trainer::evaluate(Net, Recorder.samples, 15);
    TrainStageA(Net, Recorder.samples, 4, 2e-3f, 15, 1, 64);
    Double After = Trainer::evaluate(Net, Recorder.samples, 15);
    CHECK(After < Before);
    vector<PpoSample> Fake(5);
    for(size_t i = 0; i < Fake.size(); i++){
      Fake[i].reward = 1;
      Fake[i].value = 0;
    }
    PpoConfig Cfg;
    ComputeAdvantages(Fake, 0, Fake.size(), Cfg);
    CHECK(Fake.back().advantage == 1 && Fake.front().advantage > Fake.back().advantage);
    Random StyleRng(1);
    PlayStyle Style = RandomStyle(StyleRng, 0);
    double Sum = 0;
    for(const Double& W : Style.reply)
      Sum += W.raw();
    CHECK(fabs(Sum - 1) < 1e-9);
    Random Rng(4);
    vector<PlayStyle> Plan = PlanCareer(Rng, 8, Pop.train);
    CHECK(Plan.size() == 8);
  }

  {
    CHECK(IsLogTypeEnabled(LogTypeInfo) == IsLogTypeCompiled(LogTypeInfo));
    SetLogTypeEnabled(LogTypeWarning, false);
    CHECK(!IsLogTypeEnabled(LogTypeWarning));
    SetLogTypeEnabled(LogTypeWarning, true);
    CHECK(IsLogTypeEnabled(LogTypeWarning) == IsLogTypeCompiled(LogTypeWarning));
    SetLogTypeEnabled(LogTypeInfo, true);
    CHECK(IsLogTypeEnabled(LogTypeInfo) == IsLogTypeCompiled(LogTypeInfo));
  }

  {
    World Scene{Level(), PassiveData(Data)};
    Run(Scene, 60);
    CHECK(Scene.level.tops.size() > 0);
    CHECK(Scene.level.width().raw() > 960 && Scene.level.height().raw() > 544);
    InputState Held;
    Held.set(Action::Parry, true);
    Held.set(Action::Block, true);
    Run(Scene, 1, Held);
    CHECK(Scene.player.state == PlayerState::Parry);
    Held.clearPressed();
    Run(Scene, 40, Held);
    CHECK(Scene.player.state == PlayerState::Block);
    Run(Scene, 5);
    CHECK(Scene.player.state != PlayerState::Block);
  }

  {
    World Scene{Level(), PassiveData(Data)};
    Run(Scene, 60);
    Scene.player.body.position.x = 14 * 32;
    Scene.player.body.position.y = 17 * 32 - 30;
    Scene.player.body.velocity = Vector2(0, 0);
    double Best = 1e9;
    for(int i = 0; i < 1500; i++){
      Run(Scene, 1);
      Scene.player.body.position.x = 14 * 32;
      Best = min(Best, Scene.enemy.position.y.raw());
    }
    CHECK(Best < 692 - 80);
  }

  {
    for(const string& Name : FindEnemyNames(Assets)){
      EnemyData Foe;
      SpriteSheet Sheet;
      CHECK(LoadEnemyData(EnemyFile(Assets, Name), Foe) && !Foe.sprite.empty());
      CHECK(LoadSprite(EnemyFolder(Assets, Name) + "/" + Foe.sprite, Sheet));
      CHECK(Sheet.frames.size() >= 10 && Sheet.animation("walk") != nullptr && Sheet.animation("attack") != nullptr);
      CHECK(Sheet.frameAt("idle", 0) >= 0 && Sheet.frameAt("nope", 0) >= 0);
      CHECK(Sheet.frameAt("walk", 0) != Sheet.frameAt("walk", Double(1) / 6));
      CHECK(Sheet.frameAtProgress("windup", 0) != Sheet.frameAtProgress("windup", 0.99));
      CHECK(Sheet.anchorY > 0 && Sheet.scale > 0 && Sheet.palette.size() >= 6);
    }
    SpriteSheet None;
    CHECK(!LoadSprite(EnemyFolder(Assets, "knight") + "/missing.spr", None) && None.empty());
    ofstream Bad("smoke_bad.spr");
    Bad << "[palette]\nb = 1 2 3\n[frame a]\nrow = bb\nrow = b\n[frame ok]\nrow = b.\n[animation x]\nframes = ok\nloop = false\n";
    Bad.close();
    CHECK(LoadSprite("smoke_bad.spr", None) && None.frames.size() == 1 && None.frameAt("x", 5) == 0 && None.frames[0].at(0, 0) == 0 && None.frames[0].at(1, 0) == -1);
    filesystem::remove("smoke_bad.spr");
  }

  {
    string Content = ResolveAssets("assets");
    vector<string> Ids = FindLevelIds(Content + "/levels");
    vector<string> Names = FindEnemyNames(Assets);
    CHECK(Ids.size() == 3);
    for(const string& Id : Ids){
      Level Loaded;
      CHECK(LoadLevel(Content + "/levels/" + Id + ".dat", Content + "/objects", Loaded));
      CHECK(Loaded.id == Id && Loaded.width() > 1500 && Loaded.height() >= 700 && Loaded.solids.size() > 3 && Loaded.platforms.size() > 3 && Loaded.tops.size() > 3);
      CHECK(find(Names.begin(), Names.end(), Loaded.enemy) != Names.end());
      CHECK(Loaded.spawns.count("start") == 1 && Loaded.spawns.count("east") == 1);
      int Doors = 0;
      for(const Prop& P : Loaded.props)
        if(P.def.kind == ObjectKind::Portal){
          Doors++;
          CHECK(find(Ids.begin(), Ids.end(), P.target) != Ids.end());
          Level Next;
          CHECK(LoadLevel(Content + "/levels/" + P.target + ".dat", Content + "/objects", Next) && (P.spawn.empty() || Next.spawns.count(P.spawn) == 1));
        }
      CHECK(Doors >= 1);
      World Scene{Loaded, PassiveData(Data)};
      Run(Scene, 120);
      CHECK(Scene.player.body.onGround && Scene.enemy.alive());
      for(const Prop& P : Loaded.props)
        if(P.def.kind == ObjectKind::Portal){
          Scene.player.body.position = Vector2((P.box.min.x + P.box.max.x) / 2, P.box.max.y - Scene.player.body.feet());
          Run(Scene, 3);
          CHECK(Scene.nearPortal() && Scene.travelTo.empty());
          Run(Scene, 1, Press(Action::Interact));
          CHECK(Scene.travelTo == P.target);
          break;
        }
    }
    Level Missing;
    CHECK(!LoadLevel(Content + "/levels/none.dat", Content + "/objects", Missing));
    ofstream Tiny("smoke_level.dat");
    Tiny << "[level]\nname = Tiny\nsize = 12 8\nplace nothing_here 1 1\nplace stone 0 7 12 1\nplace stone 0 0 1 8\n";
    Tiny.close();
    Level Small;
    CHECK(LoadLevel("smoke_level.dat", Content + "/objects", Small) && Small.name == "Tiny" && Small.solids.size() == 2 && Small.width() == 384 && Small.tops.size() == 2);
    filesystem::remove("smoke_level.dat");
    Level Stack(vector<string>{"....", ".##.", "####"});
    CHECK(Stack.tops.size() == 3 && Stack.solids.size() == 2);
  }

  {
    World Scene{Level(), PassiveData(Data)};
    Run(Scene, 60);
    Run(Scene, 1, Press(Action::Jump));
    Run(Scene, 14, Hold(Action::Jump));
    CHECK(!Scene.player.body.onGround);
    Run(Scene, 1, Press(Action::Attack));
    CHECK(Scene.player.state == PlayerState::Attack && !Scene.player.body.onGround);
    Run(Scene, 40);
    CHECK(Scene.player.state != PlayerState::Attack);
    Scene.reset();
    Run(Scene, 60);
    Run(Scene, 1, Press(Action::Jump));
    Run(Scene, 10, Hold(Action::Jump));
    InputState Guard;
    Guard.set(Action::Parry, true);
    Guard.set(Action::Block, true);
    Run(Scene, 1, Guard);
    CHECK(Scene.player.state == PlayerState::Parry && !Scene.player.body.onGround);
    Scene.reset();
    Run(Scene, 60);
    Run(Scene, 1, Press(Action::Attack));
    Run(Scene, 14);
    CHECK(Scene.player.attackPhase() == AttackPhase::Recovery);
    Run(Scene, 1, Press(Action::Parry));
    CHECK(Scene.player.state == PlayerState::Parry);
    Run(Scene, 30);
    CHECK(Scene.player.state == PlayerState::Free);
    Run(Scene, 1, Press(Action::Parry));
    Run(Scene, 20);
    Run(Scene, 1, Press(Action::Attack));
    CHECK(Scene.player.state == PlayerState::Attack);
    Scene.player.parriedByEnemy(1);
    CHECK(Scene.player.state == PlayerState::Hurt);
    Run(Scene, 8);
    CHECK(Scene.player.state == PlayerState::Free);
    Scene.reset();
    Run(Scene, 60);
    Double X0 = Scene.player.body.position.x;
    Run(Scene, 1, Press(Action::Dodge));
    Run(Scene, 20);
    CHECK(Abs(Scene.player.body.position.x - X0).raw() > 100);
  }

  {
    World Scene{Level(), PassiveData(Data)};
    Run(Scene, 60);
    Scene.enemy.position = Vector2(470, 640 - Scene.enemy.data.height.raw() / 2);
    int Turns = 0;
    double Last = 0;
    double Before = Scene.enemy.position.x.raw();
    for(int i = 0; i < 480; i++){
      Run(Scene, 1);
      double Move = Scene.enemy.position.x.raw() - Before;
      Before = Scene.enemy.position.x.raw();
      if(Abs(Double(Move)).raw() > 0.01){
        if(Last != 0 && (Move > 0) != (Last > 0))
          Turns++;
        Last = Move;
      }
    }
    CHECK(Scene.enemy.position.y.raw() > 680 && !Scene.enemy.airborne);
    CHECK(Turns <= 4);
  }

  {
    string Content = ResolveAssets("assets");
    Level Tower;
    CHECK(LoadLevel(Content + "/levels/l3_tower.dat", Content + "/objects", Tower));
    World Scene{Tower, PassiveData(Data)};
    Run(Scene, 60);
    double Best = 1e9;
    for(int i = 0; i < 3000; i++){
      Scene.player.body.position = Vector2(14 * 32, 24 * 32 - Scene.player.body.feet().raw());
      Scene.player.body.velocity = Vector2(0, 0);
      Run(Scene, 1);
      Best = min(Best, Scene.enemy.position.y.raw());
    }
    CHECK(Best < 24 * 32 + 60);
  }

  cout << (Checks - Failures) << " of " << Checks << " checks passed\n";
  return Failures == 0 ? 0 : 1;
}
