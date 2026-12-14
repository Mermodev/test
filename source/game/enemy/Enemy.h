#pragma once
#include <memory>
#include "EnemyData.h"
#include "AI/Brain.h"
#include "AI/Combat.h"

// --- Enemy state ---
/**
 * @brief What the enemy is doing. An attack goes Windup (telegraph), Active (hurts the player), Recovery (open for punishing), then Idle again.
 * Moving is a short repositioning chosen by the brain.
 */
enum class EnemyState{
  Idle,
  Windup,
  Active,
  Recovery,
  Stunned,
  Dead,
  Moving
};

/**
 * @brief What the enemy knows about the player each step, filled by the game. It is the `Percept` of the AI.
 */
using EnemySense = Percept;

// --- Enemy ---
/**
 * @brief The enemy. Its body and every attack are polygon hitboxes (`Hitbox`) whose origin is the enemy's position and that mirror with its facing.
 * Without a brain it turns towards the player and picks an attack that fits the distance. With a brain (`enableBrain`) it decides with the adaptive
 * AI: it attacks, waits or repositions, and it learns between fights (`finishFight`).
 * It knows nothing about rendering, input or the test level, the game feeds it a `Percept` and reads its hitboxes back.
 */
struct Enemy{
  // --- Data ---
  EnemyData data;
  Vector2 position;
  int facing = -1;
  Double health;
  EnemyState state = EnemyState::Idle;
  Double timer = 0;
  Double duration = 0;
  Double hurtTimer = 0;
  int attackIndex = -1;
  int moveIndex = -1;
  int moveDirection = 1;
  int swing = 0;
  Double sinceAttack = 2;
  shared_ptr<EnemyBrain> brain;
  Meter meter;
  DecayTable decay;
  Random defence;
  Double velocityY = 0;
  Double groundY = 0;
  Vector2 start;
  bool navigating = false;
  bool airborne = false;
  Double recoil = 0;
  Double parryFlash = 0;

  // --- Constructors ---
  /**
   * @brief Builds the enemy.
   *
   * @param _data Enemy data, see `LoadEnemyData`.
   * @param _position Position of the enemy: the origin of its hitboxes (the center of its body).
   */
  Enemy(const EnemyData& _data, Vector2 _position) : data(_data), position(_position), health(_data.health){
    if(data.bodyHitbox.empty())
      data.finish();
    decay = EnemyDecayTable(data.ai);
    defence = Random(11);
    groundY = position.y + data.height / 2;
    start = position;
    enter(EnemyState::Idle, data.reactionTime);
  }

  // --- Control ---
  /**
   * @brief Gives the enemy the adaptive brain.
   *
   * @param Store Learned model shared by the enemies of this type (`nullptr` makes a new one).
   * @param Net Decision network, `nullptr` for the analytic engine alone.
   * @param Seed Seed of the enemy's random generator.
   */
  void enableBrain(shared_ptr<ModelStore> Store = nullptr, shared_ptr<PolicyNet> Net = nullptr, uint64_t Seed = 1){
    brain = make_shared<EnemyBrain>(data, Store, Net, Seed);
    LogInfo("Enemy.h", "Enemy::enableBrain", "The adaptive brain is on.", {MakeVar("name", data.name)});
  }

  /**
   * @brief Puts the enemy back to full health and idle, keeping its position. A fight that was in progress is committed to the model first
   * when `Commit` is true.
   *
   * @param Commit `true` to commit the fight to the learned model before resetting.
   * @param EnemyDied Whether the enemy died (full learning weight) or the player did.
   */
  void reset(bool Commit = false, bool EnemyDied = false){
    if(brain){
      if(Commit)
        brain->endFight(EnemyDied);
      brain->log = FightLog();
      brain->attackTimes.clear();
      brain->clock = 0;
    }
    meter = Meter();
    position = start;
    navigating = false;
    navCooldown = 0;
    velocityY = 0;
    airborne = false;
    recoil = 0;
    parryFlash = 0;
    health = data.health;
    hurtTimer = 0;
    attackIndex = -1;
    moveIndex = -1;
    swing = 0;
    sinceAttack = 2;
    enter(EnemyState::Idle, data.reactionTime);
  }

  /**
   * @brief Commits what the fight taught the enemy (when it has a brain) and saves nothing; call it when the fight is over.
   *
   * @param EnemyDied `true` if the enemy died.
   */
  void finishFight(bool EnemyDied){
    if(brain)
      brain->endFight(EnemyDied);
  }

  /**
   * @brief Advances the enemy by one step.
   *
   * @param Dt Time step in seconds.
   * @param Sense What the enemy knows about the player.
   */
  void update(Double Dt, const EnemySense& Sense){
    if(state == EnemyState::Dead)
      return;
    if(hurtTimer > 0)
      hurtTimer -= Dt;
    parryFlash = Max(parryFlash - Dt, Double(0));
    timer -= Dt;
    sinceAttack += Dt;
    navCooldown = Max(navCooldown - Dt, Double(0));
    if(Sense.hasGround)
      groundY = Sense.groundY;
    meter.tick(Dt, decay, data.ai.resetFraction * data.ai.staggerMax);
    stepVertical(Dt, Sense);
    if(brain)
      brain->perceive(Dt, Sense, view());
    if(navigating){
      stepNavigation(Dt, Sense);
      return;
    }
    if(state == EnemyState::Stunned){
      if(timer <= 0 && !meter.staggered())
        enter(EnemyState::Idle, 0.1);
      return;
    }
    if(state == EnemyState::Idle){
      face(Sense);
      if(timer <= 0 && Sense.alive && startNavigation(Sense))
        return;
      if(timer <= 0 && Sense.alive)
        brain ? decide(Sense, Dt) : choose(Sense);
      return;
    }
    if(state == EnemyState::Moving){
      stepMove(Dt, Sense);
      return;
    }
    if(state == EnemyState::Active && data.attacks[attackIndex].advance != 0)
      advanceBy(data.attacks[attackIndex].advance / Max(data.attacks[attackIndex].active, Double(0.05)) * Dt, Sense);
    if(timer > 0)
      return;
    if(state == EnemyState::Windup){
      swing++;
      if(data.attacks[attackIndex].leap > 0 && !airborne){
        velocityY = -data.attacks[attackIndex].leap;
        airborne = true;
      }
      enter(EnemyState::Active, data.attacks[attackIndex].active);
    }
    else if(state == EnemyState::Active){
      if(brain)
        brain->winddownStarted();
      enter(EnemyState::Recovery, data.attacks[attackIndex].recovery);
    }
    else if(state == EnemyState::Recovery){
      sinceAttack = 0;
      if(brain)
        brain->attackEnded();
      enter(EnemyState::Idle, brain ? Double(0.05) : data.reactionTime);
    }
    else
      enter(EnemyState::Idle, data.reactionTime);
  }

  /**
   * @brief Receives a strike of the player with the spec's enemy defence (`ResolveEnemyDefense`): while it is idle or moving it may parry or block,
   * in its winddown the chances are reduced, in a windup or an active attack it cannot defend. A parry makes the player's attack recoil, a hit does damage
   * (3x on a staggered enemy, ending the stun) and the meter can stagger it. Damage that is at least the enemy's poise interrupts it.
   *
   * @param Hit The strike of the player.
   * @return The outcome (`recoil` is the stagger for the player when the enemy parried).
   */
  DefenseOutcome receive(const Strike& Hit){
    DefenseOutcome Out;
    if(state == EnemyState::Dead)
      return Out;
    bool Able = (state == EnemyState::Idle || (state == EnemyState::Moving && !airborne));
    bool Down = state == EnemyState::Recovery;
    Out = ResolveEnemyDefense(data.ai, meter, health / data.health, Able || Down, Down, Hit, brain ? brain->rng : defence, brain ? brain->rules : PlayerRules());
    if(Out.result == DefenseResult::Parried){
      parryFlash = 0.3;
      LogInfo("Enemy.h", "Enemy::receive", "The enemy parried the player.");
      return Out;
    }
    if(Out.result == DefenseResult::Blocked){
      parryFlash = 0.15;
      position.x += Hit.direction * Hit.knockback * 0.04;
    }
    if(Out.damage > 0){
      health -= Out.damage;
      hurtTimer = 0.15;
    }
    if(health <= 0){
      health = 0;
      leave();
      enter(EnemyState::Dead, 0);
      LogInfo("Enemy.h", "Enemy::receive", "The enemy was defeated.", {MakeVar("name", data.name)});
      return Out;
    }
    if(Out.result == DefenseResult::StaggerHit){
      leave();
      enter(EnemyState::Idle, 0.2);
      LogInfo("Enemy.h", "Enemy::receive", "A staggered enemy was hit: triple damage, the stun ends.", {MakeVar("damage", Out.damage)});
      return Out;
    }
    if(meter.staggered()){
      leave();
      enter(EnemyState::Stunned, data.ai.staggerDuration);
    }
    else if(Out.result == DefenseResult::Hit && Hit.damage >= data.poise && state != EnemyState::Active){
      leave();
      enter(EnemyState::Stunned, data.stunTime);
    }
    return Out;
  }

  /**
   * @brief Tells the enemy how its active strike ended (the game decides that, so the enemy can learn from it). A parry makes the enemy recoil:
   * its attack ends, the recoil stagger is added to its meter and it is open for a moment.
   *
   * @param O The outcome of the strike against the player.
   */
  void strikeResolved(const DefenseOutcome& O){
    if(brain)
      brain->attackOutcome(O);
    if(O.result != DefenseResult::Parried)
      return;
    meter.add(O.recoil, data.ai.staggerMax, data.ai.staggerDuration, data.ai.staggerMax);
    leave();
    if(meter.staggered())
      enter(EnemyState::Stunned, data.ai.staggerDuration);
    else
      enter(EnemyState::Recovery, 0.45);
    if(brain)
      brain->winddownStarted();
  }

  // --- Queries ---
  /**
   * @brief Returns the body hitbox in world space (origin at the position, mirrored with the facing), used to receive hits and to block the player.
   *
   * @return The body hitbox.
   */
  Hitbox body() const{
    return data.bodyHitbox.placed(position, facing);
  }

  /**
   * @brief Tells whether the enemy is still alive.
   *
   * @return `true` if the enemy has health left.
   */
  bool alive() const{
    return state != EnemyState::Dead;
  }

  /**
   * @brief Returns the current attack, or `nullptr` when the enemy is not attacking.
   *
   * @return The current attack data or `nullptr`.
   */
  const EnemyAttackData* currentAttack() const{
    if(attackIndex < 0 || (state != EnemyState::Windup && state != EnemyState::Active && state != EnemyState::Recovery))
      return nullptr;
    return &data.attacks[attackIndex];
  }

  /**
   * @brief Returns the hitbox the current attack covers, for the windup (telegraph) and the active part.
   *
   * @param Out Receives the hitbox in world space.
   * @return `true` if the enemy is in the windup or active part of an attack.
   */
  bool attackArea(Hitbox& Out) const{
    if(state != EnemyState::Windup && state != EnemyState::Active)
      return false;
    Out = areaOf(data.attacks[attackIndex]);
    return true;
  }

  /**
   * @brief Returns the damaging strike of the current attack, only while it is active.
   *
   * @param Out Receives the strike.
   * @return `true` if an attack is active and `Out` was filled.
   */
  bool activeAttack(Strike& Out) const{
    if(state != EnemyState::Active)
      return false;
    const EnemyAttackData& Attack = data.attacks[attackIndex];
    Out.area = areaOf(Attack);
    Out.damage = Attack.damage;
    Out.knockback = Attack.knockback;
    Out.direction = facing;
    Out.team = Team::Enemy;
    Out.swing = swing;
    Out.sigmaBlock = Attack.staggerBlock;
    Out.sigmaParry = Attack.staggerParry;
    Out.sigmaRecoil = Attack.parryRecoil;
    Out.parryMultiplier = Attack.parryMultiplier;
    return true;
  }

  /**
   * @brief Returns how far the enemy is through its current state, from 0 to 1.
   *
   * @return Progress of the current state.
   */
  Double progress() const{
    if(duration <= 0)
      return 1;
    return Clamp(Double(1) - timer / duration, Double(0), Double(1));
  }

  /**
   * @brief Returns the enemy's own view for the brain.
   *
   * @return Position, facing, HP fraction and phase.
   */
  EnemyView view() const{
    EnemyView V;
    V.meter = meter;
    V.position = position;
    V.facing = facing;
    V.hp = health / data.health;
    V.sinceAttack = sinceAttack;
    V.phaseRemaining = Max(timer, Double(0));
    switch(state){
      case EnemyState::Windup:
        V.phase = 1;
        break;
      case EnemyState::Active:
        V.phase = 2;
        break;
      case EnemyState::Recovery:
        V.phase = 3;
        break;
      case EnemyState::Stunned:
        V.phase = 4;
        break;
      default:
        V.phase = 0;
    }
    return V;
  }

private:
  vector<Surface> surfacesOf(const EnemySense& Sense) const{
    if(!Sense.surfaces.empty())
      return Sense.surfaces;
    Surface Floor;
    Floor.left = -1e9;
    Floor.right = 1e9;
    Floor.top = groundY;
    return {Floor};
  }

  bool standingOn(const Surface& S, const AABB& Box, Double Feet) const{
    Double Mid = (Box.min.x + Box.max.x) / 2;
    return Mid >= S.left && Mid <= S.right && Abs(Feet - S.top) <= 2;
  }

  void stepVertical(Double Dt, const EnemySense& Sense){
    if(state == EnemyState::Dead)
      return;
    vector<Surface> Surfaces = surfacesOf(Sense);
    Double Half = data.height / 2;
    AABB Box = body().bounds();
    Double Feet = position.y + Half;
    if(!airborne){
      for(const Surface& S : Surfaces)
        if(standingOn(S, Box, Feet)){
          position.y = S.top - Half;
          return;
        }
      airborne = true;
      velocityY = 0;
    }
    velocityY = Min(velocityY + data.ai.gravity * Dt, Double(1100));
    position.y += velocityY * Dt;
    Double NewFeet = position.y + Half;
    if(velocityY < 0)
      return;
    bool Found = false;
    Double Best = 0;
    Double Mid = (Box.min.x + Box.max.x) / 2;
    for(const Surface& S : Surfaces)
      if(Mid >= S.left && Mid <= S.right && Feet <= S.top + 1 && NewFeet >= S.top && (!Found || S.top < Best)){
        Found = true;
        Best = S.top;
      }
    if(Found){
      position.y = Best - Half;
      velocityY = 0;
      airborne = false;
    }
  }

  bool jumpEdge(const Surface& From, const Surface& To) const{
    Double Rise = From.top - To.top;
    Double Gap = Max(Max(To.left - From.right, From.left - To.right), Double(0));
    Double Most = data.ai.climbSpeed * data.ai.climbSpeed / (2 * data.ai.gravity) - 20;
    if(Rise > 0)
      return Rise <= Most && Gap <= 260;
    return Rise > -700 && Gap <= 200;
  }

  bool startNavigation(const EnemySense& Sense){
    if(airborne || !Sense.onGround || !Sense.alive || navCooldown > 0)
      return false;
    vector<Surface> Surfaces = surfacesOf(Sense);
    AABB Box = body().bounds();
    AABB Target = Sense.body.bounds();
    Double Feet = position.y + data.height / 2;
    if(Abs(Feet - Target.max.y) <= 56)
      return false;
    int Mine = -1, Theirs = -1;
    for(size_t i = 0; i < Surfaces.size(); i++){
      if(standingOn(Surfaces[i], Box, Feet))
        Mine = static_cast<int>(i);
      if(Abs(Surfaces[i].top - Target.max.y) <= 6 && Target.max.x > Surfaces[i].left && Target.min.x < Surfaces[i].right)
        Theirs = static_cast<int>(i);
    }
    if(Mine < 0 || Theirs < 0 || Mine == Theirs)
      return false;
    vector<int> From(Surfaces.size(), -2);
    vector<int> Queue = {Mine};
    From[Mine] = -1;
    for(size_t k = 0; k < Queue.size() && From[Theirs] == -2; k++)
      for(size_t j = 0; j < Surfaces.size(); j++)
        if(From[j] == -2 && jumpEdge(Surfaces[Queue[k]], Surfaces[j])){
          From[j] = Queue[k];
          Queue.push_back(static_cast<int>(j));
        }
    if(From[Theirs] == -2)
      return false;
    int Next = Theirs;
    while(From[Next] != Mine)
      Next = From[Next];
    const Surface& A = Surfaces[Mine];
    const Surface& B = Surfaces[Next];
    Double Rise = A.top - B.top;
    Double Lo = Max(A.left, B.left), Hi = Min(A.right, B.right);
    Double GoalX = Next == Theirs ? Sense.center().x : (B.left + B.right) / 2;
    navTarget = Clamp(GoalX, B.left + 24, B.right - 24);
    navDrop = Rise <= 0;
    if(navDrop)
      navLaunch = GoalX < (A.left + A.right) / 2 ? A.left - 8 : A.right + 8;
    else if(Lo < Hi)
      navLaunch = Clamp(position.x, Lo + 14, Hi - 14);
    else
      navLaunch = B.left > A.right ? A.right - 12 : A.left + 12;
    Double Need = Max(Rise, Double(0)) + 30;
    navJump = Sqrt(2 * data.ai.gravity * Need);
    Double Air = (navJump + Sqrt(Max(navJump * navJump - 2 * data.ai.gravity * Max(Rise, Double(0)), Double(0)))) / data.ai.gravity;
    Double Reach = Lo < Hi ? navLaunch : navTarget;
    navVx = Lo < Hi ? Double(0) : Clamp((Reach - navLaunch) / Max(Air, Double(0.1)), Double(-420), Double(420));
    if(Lo >= Hi)
      navVx = Clamp((navTarget - navLaunch) / Max(Air, Double(0.1)), Double(-420), Double(420));
    navStage = 0;
    navClock = 0;
    navStartY = position.y;
    navigating = true;
    leave();
    enter(EnemyState::Moving, 0);
    moveIndex = -1;
    LogInfo("Enemy.h", "Enemy::startNavigation", "The enemy goes to another platform.", {MakeVar("rise", Rise), MakeVar("drop", navDrop)});
    return true;
  }

  void stepNavigation(Double Dt, const EnemySense& Sense){
    navClock += Dt;
    Double Speed = data.ai.moveSpeed * 1.6;
    if(navStage == 0){
      Double Dir = navLaunch >= position.x ? 1 : -1;
      facing = static_cast<int>(Dir.raw());
      Double Step = Min(Speed * Dt, Abs(navLaunch - position.x));
      position.x += Dir * Step;
      if(navDrop && airborne)
        navStage = 1;
      else if(!navDrop && Abs(navLaunch - position.x) < 0.5){
        velocityY = -navJump;
        airborne = true;
        navStage = 1;
      }
    }
    else{
      if(navDrop){
        Double Left = navTarget - position.x;
        if(position.y > navStartY + 12)
          position.x += Clamp(Left, Double(-1), Double(1)) * Min(Speed * Dt, Abs(Left));
      }
      else
        position.x += navVx * Dt;
      if(!airborne){
        navigating = false;
        enter(EnemyState::Idle, 0.1);
        thinkClock = 0;
      }
    }
    AABB Local = data.bodyHitbox.bounds();
    position.x = Clamp(position.x, Sense.arenaLeft - Local.min.x * facing, Sense.arenaRight - Local.max.x * facing);
    if(navClock > 5 && navigating){
      navigating = false;
      navCooldown = 2;
      enter(EnemyState::Idle, 0.2);
    }
  }

  void advanceBy(Double Amount, const EnemySense& Sense){
    Double Before = position.x;
    position.x += Amount * facing;
    AABB Box = data.bodyHitbox.bounds();
    position.x = Clamp(position.x, Sense.arenaLeft - Box.min.x * facing, Sense.arenaRight - Box.max.x * facing);
    if(body().overlaps(Sense.body))
      position.x = Before;
  }

  void enter(EnemyState Next, Double Time){
    state = Next;
    duration = Time;
    timer = Time;
  }

  void leave(){
    if(brain && (state == EnemyState::Windup || state == EnemyState::Active || state == EnemyState::Recovery))
      brain->attackEnded();
  }

  void face(const EnemySense& Sense){
    facing = Sense.center().x >= position.x ? 1 : -1;
  }

  Hitbox areaOf(const EnemyAttackData& Attack) const{
    return Attack.hitbox.placed(position, facing);
  }

  void beginAttack(int Index, const EnemySense& Sense){
    attackIndex = Index;
    if(brain)
      brain->attackStarted(Index, Sense);
    enter(EnemyState::Windup, data.attacks[Index].windup);
  }

  void decide(const EnemySense& Sense, Double Dt){
    thinkClock -= Dt;
    if(thinkClock > 0)
      return;
    thinkClock = data.ai.slowTick;
    Decision D = brain->think(data.ai.slowTick, view());
    if(D.pick.kind == CandidateKind::Attack && D.pick.index >= 0)
      beginAttack(D.pick.index, Sense);
    else if(D.pick.kind == CandidateKind::Move && D.pick.index >= 0){
      moveIndex = D.pick.index;
      const EnemyMoveData& Move = data.moves[moveIndex];
      moveDirection = (Sense.center().x >= position.x ? 1 : -1) * (Move.radial >= 0 ? 1 : -1);
      if(Move.jump > 0 && !airborne){
        velocityY = -Move.jump;
        airborne = true;
      }
      enter(EnemyState::Moving, Move.duration);
    }
  }

  void stepMove(Double Dt, const EnemySense& Sense){
    const EnemyMoveData& Move = data.moves[moveIndex];
    Double Speed = Abs(Move.radial) / Max(Move.duration, Double(0.05));
    Double Before = position.x;
    position.x += Speed * moveDirection * Dt;
    AABB Box = data.bodyHitbox.bounds();
    position.x = Clamp(position.x, Sense.arenaLeft - Box.min.x * facing, Sense.arenaRight - Box.max.x * facing);
    if(body().overlaps(Sense.body)){
      position.x = Before;
      timer = 0;
    }
    if(timer <= 0 && !airborne){
      enter(EnemyState::Idle, 0.05);
      thinkClock = 0;
    }
  }

  void choose(const EnemySense& Sense){
    Double Dx = Abs(Sense.center().x - position.x);
    Double Dy = Abs(Sense.center().y - position.y);
    vector<Double> Weights(data.attacks.size(), Double(0));
    bool Any = false;
    for(size_t i = 0; i < data.attacks.size(); i++){
      const EnemyAttackData& Attack = data.attacks[i];
      if(Dx >= Attack.minRange && Dx <= Attack.maxRange && Dy <= data.height && Attack.weight > 0){
        Weights[i] = Attack.weight;
        Any = true;
      }
    }
    int Pick = Any ? GlobalRandom().weightedIndex(Weights) : -1;
    if(Pick < 0){
      timer = 0.1;
      return;
    }
    beginAttack(Pick, Sense);
  }

  Double thinkClock = 0;
  Double navLaunch = 0;
  Double navTarget = 0;
  Double navVx = 0;
  Double navJump = 0;
  Double navClock = 0;
  Double navCooldown = 0;
  Double navStartY = 0;
  int navStage = 0;
  bool navDrop = false;
};
