#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "../../../lib/Math/Math.h"
#include "../EnemyData.h"
#include "Perception.h"
#include "Decider.h"
#include "Combat.h"

// --- Enemy view ---
/**
 * @brief What the brain needs to know about the enemy's own body, given by `Enemy` every step.
 * `phase` is 0 idle, 1 windup, 2 active, 3 winddown, 4 stunned.
 */
struct EnemyView{
  Meter meter;
  Vector2 position;
  int facing = 1;
  Double hp = 1;
  int phase = 0;
  Double phaseRemaining = 0;
  Double sinceAttack = 2;
};

// --- Brain ---
/**
 * @brief The enemy's adaptive brain: the modules of the spec's table in one place. It perceives (ring buffer), logs decision-eligible observations,
 * keeps the enemy's own stagger meter, holds the basket, evaluates the candidates with the `ValueEngine`, runs the `PolicyNet` (if usable) and lets the
 * `Decider` choose. The learned model is shared (`shared_ptr<ModelStore>`) and only changes in `endFight`, never during a fight.
 * It knows nothing about rendering or the test level.
 */
class EnemyBrain{
public:
  EnemyData data;
  shared_ptr<ModelStore> store;
  shared_ptr<PolicyNet> net;
  CoverTable cover;
  PlayerRules rules;
  ValueEngine engine;
  Perception perception;
  Basket basket;
  Decider decider;
  Random rng;
  Decision last;
  Double gRate = 1;
  Double slowClock = 0;
  Double clock = 0;
  vector<Double> attackTimes;
  vector<Double> lastAttackTimes;
  FightLog log;
  function<void(const Situation&, const DecideInput&, const Decision&)> onDecision;

  /**
   * @brief Builds the brain of one enemy.
   *
   * @param _data Enemy data.
   * @param _store Shared learned model of this enemy type (a new empty one when `nullptr`).
   * @param _net Decision network (analytic engine only when `nullptr` or unusable).
   * @param Seed Seed of the enemy's own random generator (spec: determinism and replay).
   */
  EnemyBrain(const EnemyData& _data, shared_ptr<ModelStore> _store = nullptr, shared_ptr<PolicyNet> _net = nullptr, uint64_t Seed = 1) : data(_data), store(_store), net(_net), engine(&data, nullptr, &cover), rng(Seed){
    CellGrid Grid;
    if(!store)
      store = make_shared<ModelStore>(Grid, data.ai);
    cover.build(store->grid, data.attacks, data.ai.referenceReach, rules.playerRadius);
    engine = ValueEngine(&data, store.get(), &cover, rules);
    occupancy.assign(store->grid.cells(), Double(0));
    LogInfo("Brain.h", "EnemyBrain::EnemyBrain", "Brain created.", {MakeVar("name", data.name), MakeVar("attacks", data.attacks.size()), MakeVar("network", net && net->usable())});
  }

  EnemyBrain(const EnemyBrain&) = delete;
  EnemyBrain& operator=(const EnemyBrain&) = delete;

  // --- Every step ---
  /**
   * @brief Per-step work of the spec's frame order: store the percept, record eligible observations, advance the enemy's own meter and the basket clocks.
   *
   * @param Dt Time step.
   * @param P What the game says about the player.
   * @param Me The enemy's own state.
   */
  void perceive(Double Dt, const Percept& P, const EnemyView& Me){
    perception.push(Dt, P);
    clock += Dt;
    view = Me;
    CellWeights Here = engine.cellsAt(P.center() - Point(Me.position.x, Me.position.y), Me.facing);
    if(P.canAct && P.alive && Here.inRange())
      for(const auto& W : Here.w)
        occupancy[W.first] += W.second * Dt;
    if(P.attackStarted && P.canAct && Here.inRange()){
      int Bin = P.attackMultiplier <= 0 ? 0 : (P.attackMultiplier <= 0.6 ? 1 : (P.attackMultiplier <= 1.0 ? 2 : 3));
      log.attackStarts.push_back({Here, Bin});
      attackTimes.push_back(clock);
      log.playerAttackDamage += P.attackDamage;
      log.playerAttackCount++;
    }
    if(!pending)
      return;
    if(P.canAct)
      couldAct = true;
    if(P.canAct && reply == ReplyNone){
      if(P.dodging)
        reply = ReplyDodge;
      else if(P.phase == PlayerPhase::Defending)
        reply = ReplyBlock;
      else if(P.phase == PlayerPhase::Windup || P.phase == PlayerPhase::Active)
        reply = ReplyCounter;
    }
    if(exposure && P.canAct){
      exposed = true;
      if(P.attackStarted)
        punishedDamage = Max(punishedDamage, P.attackDamage);
    }
  }

  // --- Attack life cycle (called by the enemy) ---
  /**
   * @brief Tells the brain an attack starts its windup: opens a pending observation keyed by the attack and the cells the player is predicted in.
   *
   * @param A Attack index.
   * @param P Current percept.
   */
  void attackStarted(int A, const Percept& P){
    pending = true;
    couldAct = P.canAct;
    reply = ReplyNone;
    hasError = false;
    errorFrames = 0;
    outcome = Outcome::Dodged;
    exposure = false;
    exposed = false;
    punishedDamage = 0;
    attack = A;
    Vector2 Off = P.center() - Point(view.position.x, view.position.y);
    Vector2 Predicted(Off.x + P.velocity.x * data.attacks[A].windup, Off.y + P.velocity.y * data.attacks[A].windup);
    cells = engine.cellsAt(Predicted, view.facing);
  }

  /**
   * @brief Tells the brain how the strike of the current attack ended for the player. A parry attempt (with a timing error) makes the reply `Parry`
   * and records the error for the skill estimate, a block makes it `Block`.
   *
   * @param O The outcome from `ResolvePlayerDefense`.
   */
  void attackOutcome(const DefenseOutcome& O){
    if(!pending)
      return;
    if(O.result == DefenseResult::Parried)
      outcome = Outcome::Parried;
    else if(O.result == DefenseResult::Blocked)
      outcome = Outcome::Blocked;
    else
      outcome = Outcome::Hit;
    if(O.hasError){
      reply = ReplyParry;
      hasError = true;
      errorFrames = O.errorFrames;
    }
    else if(O.result == DefenseResult::Blocked && reply != ReplyParry)
      reply = ReplyBlock;
  }

  /**
   * @brief Tells the brain the active part is over and the winddown (exposure to a punish) starts.
   */
  void winddownStarted(){
    exposure = true;
  }

  /**
   * @brief Tells the brain the whole attack is over: closes the observation (only when the player could act at some point) and adds it to the fight log.
   */
  void attackEnded(){
    if(!pending)
      return;
    pending = false;
    exposure = false;
    if(!couldAct || !cells.inRange()){
      LogInfo("Brain.h", "EnemyBrain::attackEnded", "Attack not recorded: the player could not act (spec: eligible observations only).");
      return;
    }
    const EnemyAttackData& Att = data.attacks[attack];
    Observation O;
    O.attackKey = Att.name;
    O.familyKey = Att.family;
    O.cells = cells;
    O.reply = reply;
    O.hasParryError = hasError;
    O.parryError = errorFrames;
    O.outcome = outcome;
    O.exposed = exposed;
    O.punished = exposed && punishedDamage > 0;
    O.punishDamage = punishedDamage;
    log.replies.push_back(O);
  }

  // --- Decision ---
  /**
   * @brief Makes a decision at the slow tick: burst mode if the player is staggered, otherwise intent, basket and selection.
   *
   * @param Dt Time since the previous call, for the dwell clock.
   * @param Me The enemy's own state.
   * @return The decision. `pick.kind` is `Attack` (index into attacks), `Move` (index into moves) or `Wait`.
   */
  Decision think(Double Dt, const EnemyView& Me){
    view = Me;
    const Percept& Now = perception.latest();
    Double Delay = rng.normalClamped(data.ai.reactionDelay, Double(0.02), data.ai.reactionDelay - 0.04, data.ai.reactionDelay + 0.04);
    const Percept& Seen = perception.delayed(Delay);
    Situation S = situation(Now, Seen, Me);
    if(S.playerMeter.staggered()){
      int A = engine.burst(S);
      Decision D;
      D.burst = true;
      D.intent = A >= 0 ? Intent::Attack : Intent::Reposition;
      if(A >= 0)
        D.pick = {CandidateKind::Attack, A};
      else
        D.pick = {CandidateKind::Move, closestMove()};
      last = D;
      return D;
    }
    basket.update(Dt, engine, S, rng);
    if(basket.empty() && basket.sinceReroll > data.ai.rerollCooldown)
      basket.draw(engine, S, rng);
    DecideInput In;
    vector<int> Unique;
    for(int A : basket.items)
      if(find(Unique.begin(), Unique.end(), A) == Unique.end())
        Unique.push_back(A);
    Double BestN = 0, BestV = -1e18;
    bool Allowed = false;
    for(int A : Unique){
      Evaluation E = engine.attack(A, S);
      In.candidates.push_back({CandidateKind::Attack, A});
      In.evaluations.push_back(E);
      In.analytic.push_back(E.value);
      In.wobble.push_back(data.attacks[A].wobble);
      Allowed = Allowed || (E.reachable && E.coverage > 0.02);
      if(E.value > BestV){
        BestV = E.value;
        BestN = E.read.n;
      }
    }
    Double BestMove = -1e18;
    for(size_t J = 0; J < data.moves.size(); J++){
      Double V = engine.move(int(J), S, basket.items);
      In.candidates.push_back({CandidateKind::Move, int(J)});
      In.evaluations.push_back(Evaluation());
      In.analytic.push_back(V);
      In.wobble.push_back(1);
      BestMove = Max(BestMove, V);
    }
    Double VWait = engine.wait(S);
    In.candidates.push_back({CandidateKind::Wait, -1});
    In.evaluations.push_back(Evaluation());
    In.analytic.push_back(VWait);
    In.wobble.push_back(1);
    In.analyticWait = VWait;
    In.analyticMove = BestMove;
    In.attackAllowed = Allowed;
    In.effectiveCount = BestN + 1;
    In.useNet = net && net->usable();
    if(In.useNet){
      vector<vector<float>> Actions;
      for(size_t i = 0; i < In.candidates.size(); i++){
        const Candidate& C = In.candidates[i];
        Double Copies = C.kind == CandidateKind::Attack ? Double(basket.copies(C.index)) / data.ai.basketMaxCopies : Double(0);
        Actions.push_back(BuildActionFeatures(C, In.evaluations[i], data, Copies, decider.repetition(data.ai, C)));
      }
      vector<float> Profile;
      for(const Double& V : store->profile(engine.cellsAt(S.offset, S.facing)))
        Profile.push_back(static_cast<float>(V.raw()));
      In.net = net->forward(BuildStateFeatures(S, data, rules), Profile, Actions);
      In.useNet = net->usable();
      if(In.useNet)
        cachedPAttack = In.net.pAttack;
    }
    Decision D = decider.decide(In, data, Dt, rng);
    if(onDecision)
      onDecision(S, In, D);
    if(D.pick.kind == CandidateKind::Attack && D.pick.index >= 0){
      basket.consume(D.pick.index);
      decider.remember(D.pick);
      const EnemyAttackData& Att = data.attacks[D.pick.index];
      Double Cycle = Att.windup + Att.active + Att.recovery + data.ai.gap;
      for(const ExplainRow& R : D.rows)
        if(R.candidate == D.pick)
          gRate = Max(data.ai.gRateFloor, gRate * 0.8 + 0.2 * Max(R.final_, Double(0)) / Cycle);
    }
    else if(D.pick.kind == CandidateKind::Move)
      decider.remember(D.pick);
    LogInfo("Brain.h", "EnemyBrain::think", "Decision made.", {MakeVar("intent", static_cast<int>(D.intent)), MakeVar("kind", static_cast<int>(D.pick.kind)), MakeVar("index", D.pick.index), MakeVar("offScript", D.offScript)});
    last = D;
    return D;
  }

  /**
   * @brief Windup cancel check for a cancelable attack, when a player attack is visible after the reaction delay.
   *
   * @param A Attack in windup.
   * @param ElapsedSeconds Time spent in the windup.
   * @param ActIn Seconds left until the active part.
   * @return `true` if the enemy should cancel.
   */
  bool wantsCancel(int A, Double ElapsedSeconds, Double ActIn, const EnemyView& Me){
    const Percept& Seen = perception.delayed(data.ai.reactionDelay);
    if(Seen.phase != PlayerPhase::Windup)
      return false;
    Situation S = situation(perception.latest(), Seen, Me);
    return engine.shouldCancel(A, S, ElapsedSeconds, Seen.attackMultiplier, Seen.phaseRemaining, ActIn);
  }

  // --- End of fight ---
  /**
   * @brief Commits the fight log into the shared model (lazy forgetting, timing errors, tables), then clears the log. In a game this runs on a worker
   * thread and the new model is swapped in; here it is a direct call between fights.
   *
   * @param EnemyDied `true` if the enemy died, `false` if the player died.
   * @param Crowd Number of enemies committing together after a player death.
   */
  void endFight(bool EnemyDied, int Crowd = 1){
    attackEnded();
    for(int c = 0; c < store->grid.cells(); c++)
      if(occupancy[c] > 0){
        CellWeights One;
        One.w.push_back({c, Double(1)});
        log.occupancy.push_back({One, occupancy[c]});
      }
    store->commit(log, EnemyDied, Crowd);
    log = FightLog();
    lastAttackTimes = attackTimes;
    attackTimes.clear();
    clock = 0;
    occupancy.assign(store->grid.cells(), Double(0));
    basket = Basket();
    decider = Decider();
    gRate = Max(Double(1), data.ai.gRateFloor);
  }

  /**
   * @brief Returns the explain rows of the last decision as text (the explain panel of the spec).
   *
   * @return Multi-line text.
   */
  string explain() const{
    ostringstream Out;
    for(const ExplainRow& R : last.rows){
      string Name = R.candidate.kind == CandidateKind::Attack ? data.attacks[R.candidate.index].name : (R.candidate.kind == CandidateKind::Move ? data.moves[R.candidate.index].name : string("wait"));
      Out << Name << "  V=" << R.analytic.raw() << " net=" << R.network.raw() << " fin=" << R.final_.raw() << " p=" << R.probability.raw();
      if(R.candidate.kind == CandidateKind::Attack)
        Out << "  hit=" << R.evaluation.pHit.raw() << " blk=" << R.evaluation.pBlock.raw() << " par=" << R.evaluation.pParry.raw() << " dod=" << R.evaluation.pDodge.raw();
      Out << "\n";
    }
    return Out.str();
  }

private:
  EnemyView view;
  vector<Double> occupancy;
  bool pending = false;
  bool couldAct = false;
  bool exposure = false;
  bool exposed = false;
  int reply = ReplyNone;
  bool hasError = false;
  Double errorFrames = 0;
  Outcome outcome = Outcome::Dodged;
  Double punishedDamage = 0;
  int attack = -1;
  CellWeights cells;
  Double cachedPAttack = -1;

  int closestMove() const{
    int Best = 0;
    for(size_t J = 1; J < data.moves.size(); J++)
      if(data.moves[J].radial > data.moves[Best].radial)
        Best = int(J);
    return Best;
  }

  Situation situation(const Percept& Now, const Percept& Seen, const EnemyView& Me) const{
    Situation S;
    S.offset = Now.center() - Point(Me.position.x, Me.position.y);
    S.playerVelocity = Now.velocity;
    S.facing = Me.facing;
    S.phase = Seen.phase;
    S.phaseRemaining = Seen.phaseRemaining;
    S.playerHp = Now.hp;
    S.enemyHp = Me.hp;
    S.playerMeter = Now.meter;
    S.enemyMeter = Me.meter;
    S.enemyPhase = Me.phase;
    S.enemyPhaseRemaining = Me.phaseRemaining;
    S.enemySinceAttack = Me.sinceAttack;
    S.pAttack = cachedPAttack;
    S.gRate = gRate;
    return S;
  }
};
