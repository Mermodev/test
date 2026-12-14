#pragma once
#include <vector>
#include "../../../lib/Math/Math.h"
#include "../../../engine/Hitbox.h"
#include "../Enemy.h"

// --- Scripted player ---
/**
 * @brief The play style of a scripted opponent used for training and for tests. `reply` holds the preferences (parry, block, dodge, counter, nothing)
 * for answering an enemy attack. `skill` is the standard deviation of the parry timing in frames, `reaction` the time it needs to answer.
 */
struct PlayStyle{
  string name = "mixed";
  Double preferredDistance = 80;
  Double attackRate = 1.0;
  Double punishChance = 0.5;
  Double heavyShare = 0.3;
  Double reaction = 0.25;
  Double skill = 3;
  Double mistake = 0.08;
  vector<Double> reply = {0.2, 0.2, 0.25, 0.15, 0.2};
};

/**
 * @brief Indices of `PlayStyle::reply`.
 */
enum SimReply{
  SimParry = 0,
  SimBlock = 1,
  SimDodge = 2,
  SimCounter = 3,
  SimNothing = 4
};

/**
 * @brief The fixed styles used by tests and for the held-out evaluation: a parrier, a blocker, a dodger, a counter-attacker, a greedy player that never defends.
 *
 * @return The list of styles.
 */
inline vector<PlayStyle> DefaultStyles(){
  PlayStyle Parrier;
  Parrier.name = "parrier";
  Parrier.reply = {0.8, 0.05, 0.05, 0.05, 0.05};
  Parrier.skill = 2;
  PlayStyle Blocker;
  Blocker.name = "blocker";
  Blocker.reply = {0.05, 0.8, 0.05, 0.05, 0.05};
  Blocker.attackRate = 0.6;
  PlayStyle Dodger;
  Dodger.name = "dodger";
  Dodger.reply = {0.05, 0.05, 0.8, 0.05, 0.05};
  Dodger.attackRate = 0.6;
  PlayStyle Counter;
  Counter.name = "counter";
  Counter.reply = {0.05, 0.05, 0.1, 0.75, 0.05};
  PlayStyle Greedy;
  Greedy.name = "greedy";
  Greedy.reply = {0, 0, 0, 0.1, 0.9};
  Greedy.attackRate = 1.6;
  Greedy.punishChance = 0.9;
  return {Parrier, Blocker, Dodger, Counter, Greedy};
}

/**
 * @brief Draws a random style of the simulated population: sparse random reply preferences (a Dirichlet-like draw), timing skill 1.5 to 6 frames,
 * random reaction time, aggression and heavy share.
 *
 * @param Rng Random generator.
 * @param Index Number used to name the style.
 * @return The style.
 */
inline PlayStyle RandomStyle(Random& Rng, int Index){
  PlayStyle S;
  S.name = "pop" + to_string(Index);
  Double Sum = 0;
  for(Double& W : S.reply){
    Double U = Max(Double(Rng.nextUnit()), Double(1e-6));
    W = -Log(Max(Double(Rng.nextUnit()), Double(1e-6))) * Pow(U, Double(1) / Double(0.6));
    Sum += W;
  }
  for(Double& W : S.reply)
    W = Sum > 0 ? W / Sum : Double(0.2);
  S.skill = Double(1.5) + Rng.nextUnit() * Double(4.5);
  S.reaction = Double(0.15) + Rng.nextUnit() * Double(0.2);
  S.attackRate = Double(0.5) + Rng.nextUnit() * Double(1.2);
  S.punishChance = Double(0.3) + Rng.nextUnit() * Double(0.6);
  S.heavyShare = Rng.nextUnit() * Double(0.5);
  S.mistake = Rng.nextUnit() * Double(0.15);
  return S;
}

/**
 * @brief The player of the headless simulator: a small side-view fighter (move, light and heavy attack, dodge, parry, block, stagger meter) driven by a
 * `PlayStyle`. It follows the same rules as the test game's player (`ResolvePlayerDefense`) but has no rendering or level.
 */
struct SimPlayer{
  enum class Mode{Free, Windup, Active, Recovery, Dodge, Parry, Block, Hurt, Stagger, Dead};
  PlayStyle style;
  PlayerRules rules;
  DecayTable decay;
  Meter meter;
  Vector2 position;
  Vector2 velocity;
  int facing = 1;
  Double health = 100;
  Mode mode = Mode::Free;
  Double timer = 0;
  Double age = 0;
  Double decisionClock = 0;
  bool heavy = false;
  int swing = 0;
  Double invulnerable = 0;
  int answeredSerial = -1;
  Double reactAt = 0;
  Double actionAt = -1;
  int pendingReply = -1;
  Hitbox shape = Hitbox::Rect(0, 0, 24, 48);

  SimPlayer(){
    decay = PlayerDecayTable(rules);
  }

  Hitbox hitbox() const{
    return shape.placed(position, 1);
  }

  Double damage() const{
    return heavy ? Double(28) : Double(10);
  }

  Hitbox attackShape() const{
    return Hitbox::Rect(heavy ? 54 : 42, 0, heavy ? 68 : 52, heavy ? 48 : 36).placed(position, facing);
  }

  Double windup() const{
    return heavy ? Double(0.24) : Double(0.07);
  }

  Double active() const{
    return heavy ? Double(0.12) : Double(0.10);
  }

  Double recovery() const{
    return heavy ? Double(0.36) : Double(0.20);
  }

  bool alive() const{
    return mode != Mode::Dead;
  }

  /**
   * @brief Resolves a strike of the enemy like the game's player does.
   *
   * @param Hit The strike.
   * @param Out Receives the outcome.
   * @param Left Left arena limit.
   * @param Right Right arena limit.
   * @return `false` if nothing happened (dodged or dead).
   */
  bool takeStrike(const Strike& Hit, DefenseOutcome& Out, Double Left, Double Right){
    if(mode == Mode::Dead || invulnerable > 0){
      Out = DefenseOutcome();
      Out.result = DefenseResult::Dodged;
      return false;
    }
    PlayerStance Stance;
    Stance.parrying = mode == Mode::Parry && age < rules.parryStance;
    Stance.parryElapsed = age;
    Stance.blocking = mode == Mode::Block;
    Out = ResolvePlayerDefense(Hit, Stance, meter, rules);
    if(Out.result == DefenseResult::Parried){
      invulnerable = 0.2;
      return true;
    }
    health -= Out.damage;
    if(Out.result == DefenseResult::Blocked)
      invulnerable = 0.25;
    else{
      invulnerable = 0.9;
      mode = Mode::Hurt;
      timer = 0.35;
      age = 0;
      position.x = Clamp(position.x + Hit.direction * Hit.knockback * 0.12, Left + 12, Right - 12);
    }
    if(health <= 0){
      health = 0;
      mode = Mode::Dead;
    }
    else if(meter.staggered()){
      mode = Mode::Stagger;
      age = 0;
    }
    return true;
  }

  /**
   * @brief Turns the player's state into what the enemy is allowed to see.
   *
   * @param Left Left limit of the arena.
   * @param Right Right limit of the arena.
   * @param Floor Ground level.
   * @return The percept.
   */
  Percept percept(Double Left, Double Right, Double Floor) const{
    Percept P;
    P.body = hitbox();
    P.velocity = velocity;
    P.alive = mode != Mode::Dead;
    P.hp = health / 100;
    P.arenaLeft = Left;
    P.arenaRight = Right;
    P.hasGround = true;
    P.groundY = Floor;
    P.meter = meter;
    P.canAct = mode == Mode::Free || mode == Mode::Windup || mode == Mode::Active || mode == Mode::Recovery || mode == Mode::Dodge || mode == Mode::Parry || mode == Mode::Block;
    P.dodging = mode == Mode::Dodge;
    P.attackMultiplier = heavy ? 2.0 : 1.0;
    P.attackDamage = damage();
    P.attackStarted = mode == Mode::Windup && age < 0.02;
    if(mode == Mode::Parry || mode == Mode::Block){
      P.phase = PlayerPhase::Defending;
      P.phaseRemaining = 0.2;
    }
    else if(mode == Mode::Windup){
      P.phase = PlayerPhase::Windup;
      P.phaseRemaining = Max(windup() - age, Double(0));
    }
    else if(mode == Mode::Active){
      P.phase = PlayerPhase::Active;
      P.phaseRemaining = Max(windup() + active() - age, Double(0));
    }
    else if(mode == Mode::Recovery || mode == Mode::Dodge || mode == Mode::Hurt || mode == Mode::Stagger){
      P.phase = PlayerPhase::Recovering;
      P.phaseRemaining = Max(timer, Double(0));
    }
    else
      P.phase = Abs(velocity.x) > 20 ? PlayerPhase::Moving : PlayerPhase::Idle;
    return P;
  }
};

// --- Result and probe ---
/**
 * @brief What one simulated fight produced.
 */
struct FightResult{
  bool enemyWon = false;
  bool timeout = false;
  Double enemyHp = 0;
  Double playerHp = 0;
  Double seconds = 0;
  int enemyAttacks = 0;
  int enemyHits = 0;
  int playerHits = 0;
  int playerBreaks = 0;
  int enemyBreaks = 0;
  Double enemyDamage = 0;
  Double playerDamage = 0;
};

/**
 * @brief Running counters of the fight that the trainer reads between decisions to build rewards.
 */
struct SimProbe{
  Double playerHpLost = 0;
  Double enemyHpLost = 0;
  int playerBreaks = 0;
  int enemyBreaks = 0;
  Double time = 0;
  bool playerDead = false;
  bool enemyDead = false;
};

// --- Simulator ---
/**
 * @brief Runs one fight of an enemy with a brain against a scripted `SimPlayer` at a fixed 60 steps per second, without any rendering.
 * It is the training environment: the same `Enemy` class as in the game, the same brain and the same combat rules, a simplified player.
 *
 * @param Foe The enemy (it should have a brain). It is reset first and finished (committed) at the end, unless `Commit` is false.
 * @param Style Play style of the scripted player.
 * @param Rng Random generator of the bot.
 * @param Probe Optional counters updated every step.
 * @param MaxSeconds Longest fight, then it ends as a timeout (a timeout does not commit).
 * @param Commit `false` leaves the commit to the caller (the trainer does it to control the career).
 * @return The result.
 */
inline FightResult SimulateFight(Enemy& Foe, const PlayStyle& Style, Random& Rng, SimProbe* Probe = nullptr, Double MaxSeconds = 90, bool Commit = true){
  const Double Dt = Double(1) / 60;
  const Double Left = 40, Right = 920, Floor = 480;
  Foe.reset();
  Foe.groundY = Floor;
  Foe.position = Vector2(700, Floor - Foe.data.height / 2);
  Foe.facing = -1;
  SimPlayer P;
  P.style = Style;
  P.position = Vector2(300, Floor - 24);
  HitTracker PlayerHits;
  HitTracker EnemyHits;
  FightResult R;
  SimProbe Local;
  SimProbe& Pr = Probe ? *Probe : Local;
  Pr = SimProbe();
  Double Time = 0;
  int Serial = 0;
  EnemyState Before = Foe.state;
  auto Clampx = [&](Double X){
    return Clamp(X, Left + 12, Right - 12);
  };
  while(Time < MaxSeconds && Foe.alive() && P.alive()){
    Time += Dt;
    Pr.time = Time;
    P.facing = Foe.position.x >= P.position.x ? 1 : -1;
    P.timer -= Dt;
    P.age += Dt;
    if(P.invulnerable > 0)
      P.invulnerable -= Dt;
    bool WasBroken = P.meter.staggered();
    P.meter.tick(Dt, P.decay, P.rules.resetFraction * P.rules.staggerMax);
    (void)WasBroken;
    Double EnemyHpBefore = Foe.health;
    bool EnemyBrokenBefore = Foe.meter.staggered();
    Foe.update(Dt, P.percept(Left, Right, Floor));
    if(Foe.state == EnemyState::Windup && Before != EnemyState::Windup){
      Serial++;
      R.enemyAttacks++;
      P.reactAt = Time + Max(Style.reaction + Rng.nextNormal() * Double(0.03), Double(0.05));
      P.pendingReply = -1;
    }
    Before = Foe.state;
    bool Threat = Foe.state == EnemyState::Windup || Foe.state == EnemyState::Active;
    bool Exposed = Foe.state == EnemyState::Recovery || Foe.state == EnemyState::Stunned;
    if(P.meter.staggered() && P.mode != SimPlayer::Mode::Stagger && P.mode != SimPlayer::Mode::Dead){
      P.mode = SimPlayer::Mode::Stagger;
      P.age = 0;
    }
    if(P.mode == SimPlayer::Mode::Stagger && !P.meter.staggered()){
      P.mode = SimPlayer::Mode::Free;
      P.velocity.x = 0;
    }
    if(P.mode == SimPlayer::Mode::Free){
      Double Dist = Abs(Foe.position.x - P.position.x);
      P.velocity.x = Dist > Style.preferredDistance + 10 ? Double(160) * P.facing : (Dist < Style.preferredDistance - 10 ? Double(-160) * P.facing : Double(0));
      P.position.x = Clampx(P.position.x + P.velocity.x * Dt);
      Hitbox Wall = Foe.body();
      Vector2 Push;
      if(P.hitbox().penetration(Wall, Push))
        P.position.x += Push.x;
      if(Threat && P.answeredSerial != Serial && Time >= P.reactAt){
        P.answeredSerial = Serial;
        const EnemyAttackData* Att = Foe.currentAttack();
        Double Mult = Att ? Att->parryMultiplier : Double(1);
        if(Rng.chance(Style.mistake))
          P.pendingReply = SimNothing;
        else
          P.pendingReply = Rng.weightedIndex(Style.reply);
        Double Remaining = Foe.state == EnemyState::Windup ? Max(Foe.timer, Double(0)) : Double(0);
        if(P.pendingReply == SimParry){
          Double Window = EffectiveWindow(P.rules.baseWindow, Mult, P.rules);
          Double Err = Rng.nextNormal() * Style.skill;
          P.actionAt = Time + Max(Double(0), Remaining - (Window / 2 + Err) / 60);
        }
        else if(P.pendingReply == SimBlock)
          P.actionAt = Time + Max(Double(0), Remaining - Double(0.1));
        else if(P.pendingReply == SimDodge)
          P.actionAt = Time + Max(Double(0), Remaining - Double(0.2) + Rng.nextNormal() * Double(0.04));
        else
          P.actionAt = Time;
      }
      if(P.pendingReply >= 0 && P.pendingReply != SimNothing && Time >= P.actionAt){
        int Reply = P.pendingReply;
        P.pendingReply = -1;
        if(Reply == SimParry){
          P.mode = SimPlayer::Mode::Parry;
          P.age = 0;
          P.timer = 0.45;
        }
        else if(Reply == SimBlock){
          P.mode = SimPlayer::Mode::Block;
          P.age = 0;
          P.timer = 1.2;
        }
        else if(Reply == SimDodge){
          P.mode = SimPlayer::Mode::Dodge;
          P.age = 0;
          P.timer = 0.35;
          P.invulnerable = 0.25;
          P.velocity.x = Double(-300) * P.facing;
        }
        else if(Reply == SimCounter && Dist < 110){
          P.heavy = Rng.chance(Style.heavyShare);
          P.mode = SimPlayer::Mode::Windup;
          P.age = 0;
          P.swing++;
        }
      }
      P.decisionClock -= Dt;
      if(P.mode == SimPlayer::Mode::Free && P.decisionClock <= 0){
        P.decisionClock = 0.15;
        if(Dist < 100 && !Threat){
          Double Chance = Exposed ? Style.punishChance : Style.attackRate * Double(0.15);
          if(Rng.chance(Min(Double(1), Chance))){
            P.heavy = Rng.chance(Style.heavyShare);
            P.mode = SimPlayer::Mode::Windup;
            P.age = 0;
            P.swing++;
          }
        }
      }
    }
    else if(P.mode == SimPlayer::Mode::Windup && P.age >= P.windup()){
      P.mode = SimPlayer::Mode::Active;
      P.age = 0;
    }
    else if(P.mode == SimPlayer::Mode::Active && P.age >= P.active()){
      P.mode = SimPlayer::Mode::Recovery;
      P.age = 0;
      P.timer = P.recovery();
    }
    else if((P.mode == SimPlayer::Mode::Recovery || P.mode == SimPlayer::Mode::Hurt) && P.timer <= 0){
      P.mode = SimPlayer::Mode::Free;
      P.velocity.x = 0;
    }
    else if(P.mode == SimPlayer::Mode::Dodge){
      P.position.x = Clampx(P.position.x + P.velocity.x * Dt);
      if(P.timer <= 0){
        P.mode = SimPlayer::Mode::Free;
        P.velocity.x = 0;
      }
    }
    else if(P.mode == SimPlayer::Mode::Parry && P.timer <= 0)
      P.mode = SimPlayer::Mode::Free;
    else if(P.mode == SimPlayer::Mode::Block && (P.timer <= 0 || (!Threat && P.age > 0.3)))
      P.mode = SimPlayer::Mode::Free;
    if(P.mode == SimPlayer::Mode::Active && !PlayerHits.has(P.swing) && P.attackShape().overlaps(Foe.body())){
      PlayerHits.mark(P.swing);
      Strike Out;
      Out.area = P.attackShape();
      Out.damage = P.damage();
      Out.knockback = P.heavy ? 300 : 170;
      Out.direction = P.facing;
      Out.team = Team::Player;
      Out.swing = P.swing;
      Out.sigmaBlock = P.heavy ? 20 : 10;
      Out.sigmaParry = P.heavy ? 5 : 3;
      Out.sigmaRecoil = P.heavy ? 10 : 6;
      Out.parryMultiplier = P.heavy ? 2.0 : 1.0;
      DefenseOutcome O = Foe.receive(Out);
      if(O.result == DefenseResult::Parried){
        P.meter.add(O.recoil, P.rules.staggerMax, P.rules.staggerDuration, P.rules.staggerMax);
        P.mode = P.meter.staggered() ? SimPlayer::Mode::Stagger : SimPlayer::Mode::Hurt;
        P.timer = 0.35;
        P.age = 0;
      }
      else if(O.damage > 0)
        R.playerHits++;
    }
    Strike Incoming;
    if(Foe.activeAttack(Incoming) && !EnemyHits.has(Incoming.swing) && P.alive() && Incoming.area.overlaps(P.hitbox())){
      DefenseOutcome O;
      if(P.takeStrike(Incoming, O, Left, Right)){
        EnemyHits.mark(Incoming.swing);
        Foe.strikeResolved(O);
        if(O.damage > 0)
          R.enemyHits++;
      }
    }
    Pr.enemyHpLost += Max(EnemyHpBefore - Foe.health, Double(0));
    if(!EnemyBrokenBefore && Foe.meter.staggered())
      Pr.enemyBreaks++;
    if(P.mode == SimPlayer::Mode::Stagger && P.age == 0 && P.meter.staggered())
      Pr.playerBreaks++;
  }
  R.seconds = Time;
  R.enemyHp = Foe.health;
  R.playerHp = P.health;
  R.enemyWon = !P.alive();
  R.timeout = Foe.alive() && !R.enemyWon;
  R.enemyDamage = Pr.enemyHpLost;
  R.playerDamage = Double(100) - P.health;
  R.playerBreaks = Pr.playerBreaks;
  R.enemyBreaks = Pr.enemyBreaks;
  Pr.playerHpLost = Double(100) - P.health;
  Pr.playerDead = !P.alive();
  Pr.enemyDead = !Foe.alive();
  if(R.timeout){
    Foe.reset();
    if(Foe.brain)
      Foe.brain->log = FightLog();
  }
  else if(Commit)
    Foe.finishFight(!R.enemyWon);
  return R;
}
