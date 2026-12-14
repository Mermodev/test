#pragma once
#include <vector>
#include "../../../lib/Math/Math.h"
#include "../EnemyData.h"
#include "Rules.h"
#include "CellMapper.h"
#include "CoverTable.h"
#include "ModelStore.h"

// --- Situation ---
/**
 * @brief What the player is doing, in the classes of the network's state features.
 */
enum class PlayerPhase{
  Idle,
  Moving,
  Defending,
  Windup,
  Active,
  Recovering
};

/**
 * @brief Everything the value engine and the network need to know about the current moment. Player features that describe an action in progress
 * come from the delayed snapshot, HP and meters are exact. `offset` is the player's center minus the enemy's center in world units.
 */
struct Situation{
  Vector2 offset;
  Vector2 playerVelocity;
  int facing = 1;
  PlayerPhase phase = PlayerPhase::Idle;
  Double phaseRemaining = 0;
  Double playerHp = 1;
  Double enemyHp = 1;
  Meter playerMeter;
  Meter enemyMeter;
  Double playerSinceAttack = 2;
  Double enemySinceAttack = 2;
  Double pAttack = -1;
  Double gRate = 1;
  int enemyPhase = 0;
  Double enemyPhaseRemaining = 0;
};

/**
 * @brief The engine's full evaluation of one attack, also used by the explain panel.
 */
struct Evaluation{
  Double coverage = 0;
  Double pHit = 0, pBlock = 0, pParry = 0, pDodge = 0;
  Double gain = 0, risk = 0, expected = 0, worst = 0, interrupt = 0, value = 0;
  Double confidence = 0;
  ReplyRead read;
  Double parrySuccess = 0;
  Double timeToReach = 0;
  bool reachable = false;
};

// --- Value engine ---
/**
 * @brief The analytic world model of the spec: expected net worth `V` in HP points for attacks, waiting and movement, the windup cancel test and the
 * burst-mode pick. It is the teacher of the network, the veto at runtime and a complete AI by itself. It only reads the model store.
 */
class ValueEngine{
public:
  const EnemyData* data = nullptr;
  const ModelStore* store = nullptr;
  const CoverTable* cover = nullptr;
  PlayerRules rules;
  DecayTable playerDecay;
  DecayTable enemyDecay;

  /**
   * @brief Builds the engine. The pointers must stay valid while it is used.
   *
   * @param _data Enemy data.
   * @param _store Learned model (swap it with `setStore` after a commit).
   * @param _cover Coverage table.
   * @param _rules Player rules.
   */
  ValueEngine(const EnemyData* _data, const ModelStore* _store, const CoverTable* _cover, const PlayerRules& _rules = PlayerRules()) : data(_data), store(_store), cover(_cover), rules(_rules){
    playerDecay = PlayerDecayTable(rules);
    enemyDecay = EnemyDecayTable(data->ai);
  }

  void setStore(const ModelStore* _store){
    store = _store;
  }

  /**
   * @brief Soft cell weights of the player at a predicted offset.
   *
   * @param Offset Offset from the enemy to the player in world units.
   * @param Facing Facing of the enemy.
   * @return The weights.
   */
  CellWeights cellsAt(Vector2 Offset, int Facing) const{
    return MapCells(cover->grid, Offset, Facing, data->ai.referenceReach);
  }

  Double lamS() const{
    return data->ai.lambda * data->ai.staggerValue;
  }

  Double playerPhiGain(const Situation& S, Double Delta, Double Cap, Double Dt) const{
    return DeltaPhiEffective(S.playerMeter.value, S.playerMeter.tau, Delta, Cap, Dt, playerDecay, rules.staggerMax, data->ai.phiExp);
  }

  Double enemyPhiGain(const Situation& S, Double Delta, Double Dt) const{
    return DeltaPhiEffective(S.enemyMeter.value, S.enemyMeter.tau, Delta, data->ai.staggerMax, Dt, enemyDecay, data->ai.staggerMax, data->ai.phiExp);
  }

  Double personalityA(const Situation& S) const{
    return data->ai.aCurve.at(S.enemyHp * 100);
  }

  Double personalityC(const Situation& S) const{
    return data->ai.cCurve.at(S.enemyHp * 100);
  }

  /**
   * @brief Probability that the player starts an attack within `H` seconds (constant hazard from the reference horizon).
   *
   * @param S Situation (uses `pAttack` when the network gave one, otherwise the aggression table).
   * @param H Horizon in seconds.
   * @return The probability.
   */
  Double playerAttackWithin(const Situation& S, Double H) const{
    Double Ref = S.pAttack >= 0 ? S.pAttack : store->playerAttackProbability(cellsAt(S.offset, S.facing), data->ai.referenceHorizon);
    Ref = Clamp(Ref, Double(0), Double(0.999));
    return Double(1) - Pow(Double(1) - Ref, H / data->ai.referenceHorizon);
  }

  Double hitLoss(const Situation& S) const{
    return store->playerDamage() + lamS() * enemyPhiGain(S, rules.hitStaggerRatio * rules.meanBlockBuildup, data->ai.gap);
  }

  /**
   * @brief Evaluates attack `A`: outcome probabilities, gain, risk, expected value `E`, worst case `W`, interrupt risk and `V = (1-beta) E + beta W - interrupt`.
   *
   * @param A Attack index.
   * @param S Situation.
   * @return The evaluation.
   */
  Evaluation attack(int A, const Situation& S) const{
    const EnemyAi& Ai = data->ai;
    const EnemyAttackData& Att = data->attacks[A];
    Evaluation Out;
    Double Reach = Att.hitbox.bounds().max.x + Att.advance;
    Double Dist = Abs(S.offset.x);
    Out.timeToReach = Max(Double(0), Dist - Reach - rules.playerRadius) / Ai.moveSpeed;
    Double TAct = Out.timeToReach + Att.windup;
    Vector2 Predicted(S.offset.x + S.playerVelocity.x * TAct, S.offset.y + S.playerVelocity.y * TAct);
    CellWeights W = cellsAt(Predicted, S.facing);
    Out.coverage = cover->runtime(A, W);
    Out.reachable = W.inRange();
    Out.read = store->read(Att.name, Att.family, W);
    Out.confidence = Log(Double(1) + Out.read.n) / Log(Double(1) + 50);
    Double Weff = EffectiveWindow(rules.baseWindow, Att.parryMultiplier, rules);
    Out.parrySuccess = store->skill(Weff);
    bool Staggered = S.playerMeter.staggered();
    Double D = Att.damage;
    Double Dt = Att.windup + Att.active + Att.recovery + Ai.gap;
    Double FrWind = Att.recovery * 60;
    Double XP = S.playerMeter.value / rules.staggerMax;
    Double SigB = Att.staggerBlock;
    Double LamS = lamS();
    Double Hp = rules.staggerMax - 1;
    Double GPar = LamS * playerPhiGain(S, Att.staggerParry, Hp, Dt);
    Double GBlk = D * XP + LamS * playerPhiGain(S, SigB, rules.staggerMax, Dt);
    Double GHit = Staggered ? D * 3 : D + LamS * playerPhiGain(S, Att.hitStagger(), rules.staggerMax, Dt);
    Double RPar = LamS * enemyPhiGain(S, Att.parryRecoil, Dt);
    Double PunD = store->punishDamage();
    Double ACur = personalityA(S);
    Double CCur = personalityC(S);
    auto Evaluate = [&](Double PP, Double PB, Double PD, Double PK, Double PunishP, Double& PHit, Double& PBlk, Double& PPar, Double& PDod, Double& Gain, Double& Risk){
      if(Staggered)
        PP = PB = PD = 0;
      Double Parried = PP * Out.parrySuccess;
      Double InHit = Max(Double(0), Double(1) - Parried - PB - PD);
      PHit = Out.coverage * InHit;
      PBlk = Out.coverage * PB;
      PPar = Out.coverage * Parried;
      PDod = (Double(1) - Out.coverage) + Out.coverage * PD;
      Gain = PHit * GHit + PBlk * GBlk + PPar * GPar;
      Double Exposure = PDod + PBlk + PPar;
      Risk = PPar * RPar + Exposure * PunishP * PunD * FrWind / 30 + PHit * PK * PunD;
      return ACur * Gain - CCur * Risk;
    };
    Double Gain, Risk;
    Out.expected = Evaluate(Out.read.p[ReplyParry], Out.read.p[ReplyBlock], Out.read.p[ReplyDodge], Out.read.p[ReplyCounter], Out.read.punish, Out.pHit, Out.pBlock, Out.pParry, Out.pDodge, Gain, Risk);
    Out.gain = Gain;
    Out.risk = Risk;
    Out.worst = Out.expected;
    Double Scratch[6];
    for(int R = 0; R < ReplyCount; R++){
      if(Out.read.p[R] < Ai.plausible)
        continue;
      Double Pp[5] = {0, 0, 0, 0, 0};
      Pp[R] = 1;
      Double PunishP = Out.read.punish >= Ai.plausible ? Double(1) : Out.read.punish;
      Double E = Evaluate(Pp[ReplyParry], Pp[ReplyBlock], Pp[ReplyDodge], Pp[ReplyCounter], PunishP, Scratch[0], Scratch[1], Scratch[2], Scratch[3], Scratch[4], Scratch[5]);
      Out.worst = Min(Out.worst, E);
    }
    Double H = Att.windup + Att.active;
    Double PSave = Att.cancelable ? ScaledParry(ParryChance(Ai, S.enemyMeter.value / Ai.staggerMax), 1) : Double(0);
    Out.interrupt = CCur * playerAttackWithin(S, H) * (Double(1) - PSave) * hitLoss(S);
    Out.value = (Double(1) - Ai.beta) * Out.expected + Ai.beta * Out.worst - Out.interrupt;
    return Out;
  }

  /**
   * @brief Value of waiting with the guard up, relative to taking the player's attack undefended.
   *
   * @param S Situation.
   * @return `V(wait)` in HP points.
   */
  Double wait(const Situation& S) const{
    const EnemyAi& Ai = data->ai;
    Double Xe = S.enemyMeter.value / Ai.staggerMax;
    Double Pp = ParryChance(Ai, Xe);
    array<Double, 4> Mix = store->mixAt(cellsAt(S.offset, S.facing));
    Double Bins[4] = {0, 0.6, 1.0, 2.0};
    Double Succ = 0;
    for(int b = 0; b < 4; b++)
      Succ += Mix[b] * ScaledParry(Pp, Bins[b]);
    Double H = Ai.referenceHorizon;
    Double PAtt = playerAttackWithin(S, H);
    Double GPar = lamS() * playerPhiGain(S, rules.meanParryRecoil, rules.staggerMax - 1, H) + Ai.kappaCounter * store->playerDamage();
    Double Loss = hitLoss(S);
    Double A = personalityA(S);
    Double C = personalityC(S);
    Double GainWait = Succ * (A * GPar + C * Loss) + (Double(1) - Succ) * BlockChance(Ai, Xe) * C * Loss * (Double(1) - Seepage(Ai, Xe));
    Double Tempo = (Double(1) - PAtt) * Ai.idleWait * S.gRate;
    return PAtt * GainWait - Tempo;
  }

  /**
   * @brief Value of a movement: the discounted best attack from the cell it ends in, minus the exposure while moving, plus the retreat incentive.
   *
   * @param J Movement index.
   * @param S Situation.
   * @param Basket Attack indices that may be used from the destination.
   * @return `V(move_j)` in HP points.
   */
  Double move(int J, const Situation& S, const vector<int>& Basket) const{
    const EnemyAi& Ai = data->ai;
    const EnemyMoveData& M = data->moves[J];
    Situation After = S;
    Double Toward = S.offset.x * S.facing >= 0 ? Double(1) : Double(-1);
    After.offset.x = S.offset.x - Toward * S.facing * M.radial;
    After.offset.x += S.playerVelocity.x * M.duration;
    After.offset.y += S.playerVelocity.y * M.duration;
    Double Best = 0;
    bool Any = false;
    for(int A : Basket){
      Double V = attack(A, After).value;
      if(!Any || V > Best){
        Best = V;
        Any = true;
      }
    }
    Double C = personalityC(S);
    Double Cool = C * lamS() * (StaggerPotential(S.enemyMeter.value / Ai.staggerMax, Ai.phiExp) - StaggerPotential(Max(Double(0), S.enemyMeter.value - (enemyDecay.at(S.enemyMeter.tau + M.duration) - enemyDecay.at(S.enemyMeter.tau))) / Ai.staggerMax, Ai.phiExp));
    Double Exposure = C * playerAttackWithin(S, M.duration) * hitLoss(S) * (M.jump > 0 ? Double(0.5) : Double(1));
    return Ai.psi * (Any ? Best : Double(0)) - Exposure + Cool;
  }

  /**
   * @brief Burst mode: the player is staggered, the first hit ends the stun and does 3x damage, so pick the one attack that lands inside the remaining stun.
   *
   * @param S Situation (uses the player's remaining stun).
   * @return Attack index, or -1 when nothing is feasible (then close the distance).
   */
  int burst(const Situation& S) const{
    int Best = -1;
    Double BestScore = -1;
    for(size_t A = 0; A < data->attacks.size(); A++){
      Evaluation E = attack(int(A), S);
      Double THit = E.timeToReach + data->attacks[A].windup;
      if(THit > S.playerMeter.stun - data->ai.burstMargin)
        continue;
      Double Score = data->attacks[A].damage * 3 * E.coverage;
      if(Score > BestScore){
        BestScore = Score;
        Best = int(A);
      }
    }
    return Best;
  }

  /**
   * @brief Windup cancel test: when a player attack becomes visible during a cancelable windup and lands before ours, compare cancelling into a parry with committing.
   *
   * @param A Attack in windup.
   * @param S Situation.
   * @param ElapsedSeconds Time already spent in the windup.
   * @param PlayerMultiplier Parry multiplier of the visible player attack.
   * @param ImpactIn Seconds until the player's attack lands.
   * @param ActIn Seconds until our active frames start.
   * @return `true` if the enemy should cancel.
   */
  bool shouldCancel(int A, const Situation& S, Double ElapsedSeconds, Double PlayerMultiplier, Double ImpactIn, Double ActIn) const{
    if(!data->attacks[A].cancelable || ImpactIn >= ActIn)
      return false;
    const EnemyAi& Ai = data->ai;
    Double Xe = S.enemyMeter.value / Ai.staggerMax;
    Double Pp = ParryChance(Ai, Xe);
    Double PStar = ScaledParry(Pp, PlayerMultiplier);
    Double C = personalityC(S);
    Double AA = personalityA(S);
    Double Loss = hitLoss(S);
    Double GPar = lamS() * playerPhiGain(S, rules.meanParryRecoil, rules.staggerMax - 1, Ai.referenceHorizon) + Ai.kappaCounter * store->playerDamage();
    Double VCancel = PStar * (AA * GPar + C * Loss) + (Double(1) - PStar) * BlockChance(Ai, Xe) * C * Loss * (Double(1) - Seepage(Ai, Xe)) - ElapsedSeconds * S.gRate;
    Double VCommit = attack(A, S).value - C * Loss;
    return VCancel > VCommit;
  }
};
