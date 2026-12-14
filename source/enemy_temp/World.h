// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#pragma once
#include <string>
#include <vector>
#include "../lib/Math/Math.h"
#include "../game/enemy/Enemy.h"
#include "../engine/Hitbox.h"
#include "Physics.h"
#include "Input.h"
#include "Level.h"
#include "Player.h"

// --- Sparks ---
/**
 * @brief A short flash shown where a hit landed. Only used for drawing.
 */
struct Spark{
  Vector2 position;
  Double age = 0;
  bool onEnemy = true;
};

// --- World ---
/**
 * @brief The level, the player and the enemy together, plus the rules between them (the enemy blocks the player, hits are matched with hurt bodies).
 * It has no window code, so tests and bots can run it directly with `step`.
 */
struct World{
  // --- Data ---
  Level level;
  Player player;
  Enemy enemy;
  HitTracker playerHits;
  HitTracker enemyHits;
  vector<Spark> sparks;
  Double time = 0;
  bool committed = false;
  string travelTo;
  string travelSpawn;

  // --- Constructors ---
  /**
   * @brief Builds the world with the player and the enemy at the level's start marks.
   *
   * @param _level Level to play in.
   * @param Data Enemy data, see `LoadEnemyData`.
   */
  World(const Level& _level, const EnemyData& Data) : level(_level), player(_level.playerFeet), enemy(Data, Vector2(_level.enemyFeet.x, _level.enemyFeet.y - Data.height / 2)) {}

  // --- Control ---
  /**
   * @brief Starts over: full health, start positions, no running attacks.
   */
  void reset(){
    player.reset(level.playerFeet);
    enemy.reset();
    playerHits.reset();
    enemyHits.reset();
    sparks.clear();
    time = 0;
    committed = false;
  }

  /**
   * @brief Advances the whole world by one fixed step.
   *
   * @param Dt Time step in seconds.
   * @param In Input of this step.
   */
  void step(Double Dt, const InputState& In){
    if(In.isPressed(Action::Restart)){
      reset();
      return;
    }
    time += Dt;
    if(In.isPressed(Action::Interact) && player.alive()){
      const Prop* Door = level.portalAt(player.hitbox().bounds());
      if(Door != nullptr && !Door->target.empty()){
        travelTo = Door->target;
        travelSpawn = Door->spawn;
        LogInfo("World.h", "World::step", "The player takes a portal.", {MakeVar("to", travelTo), MakeVar("spawn", travelSpawn)});
      }
    }
    vector<Hitbox> Solids = level.solidsNear(player.hitbox().bounds());
    if(enemy.alive())
      Solids.push_back(enemy.body());
    player.update(Dt, In, Solids, &level.tops);
    if(player.body.position.y > level.height() + 200)
      player.reset(level.playerFeet);
    enemy.update(Dt, percept());
    resolveCombat();
    if(!committed && (playerDead() || enemyDead())){
      committed = true;
      enemy.finishFight(enemyDead());
    }
    for(Spark& S : sparks)
      S.age += Dt;
    for(size_t i = sparks.size(); i > 0; i--)
      if(sparks[i - 1].age > 0.2)
        sparks.erase(sparks.begin() + (i - 1));
  }

  // --- Queries ---
  /**
   * @brief Builds what the enemy is allowed to know about the player, in the enemy's own terms (see `Percept`).
   *
   * @return The percept of this moment.
   */
  Percept percept() const{
    Percept P;
    P.body = player.hitbox();
    P.velocity = player.body.velocity;
    P.alive = player.alive();
    P.hp = player.health / player.maxHealth;
    P.arenaLeft = level.tile;
    P.arenaRight = level.width() - level.tile;
    P.canAct = player.state == PlayerState::Free || player.state == PlayerState::Attack || player.state == PlayerState::Dodge || player.state == PlayerState::Parry || player.state == PlayerState::Block;
    P.meter = player.meter;
    P.hasGround = true;
    P.groundY = level.enemyFeet.y;
    P.onGround = player.body.onGround;
    for(const AABB& Top : level.tops){
      Surface Flat;
      Flat.left = Top.min.x;
      Flat.right = Top.max.x;
      Flat.top = Top.min.y;
      P.surfaces.push_back(Flat);
    }
    P.dodging = player.state == PlayerState::Dodge;
    PlayerAttack Move = player.attack();
    P.attackMultiplier = player.attackKind == AttackKind::Heavy ? 2.0 : 1.0;
    P.attackDamage = Move.damage;
    AttackPhase Phase = player.attackPhase();
    if(player.state == PlayerState::Parry || player.state == PlayerState::Block){
      P.phase = PlayerPhase::Defending;
      P.phaseRemaining = 0.2;
    }
    else if(Phase == AttackPhase::Windup){
      P.phase = PlayerPhase::Windup;
      P.phaseRemaining = Move.windup - player.timer;
    }
    else if(Phase == AttackPhase::Active){
      P.phase = PlayerPhase::Active;
      P.phaseRemaining = Move.windup + Move.active - player.timer;
    }
    else if(Phase == AttackPhase::Recovery || player.state == PlayerState::Dodge || player.state == PlayerState::Hurt || player.state == PlayerState::Stagger){
      P.phase = PlayerPhase::Recovering;
      P.phaseRemaining = Move.windup + Move.active + Move.recovery - player.timer;
    }
    else
      P.phase = Abs(player.body.velocity.x) > 20 ? PlayerPhase::Moving : PlayerPhase::Idle;
    P.attackStarted = Phase == AttackPhase::Windup && player.timer < 0.02;
    return P;
  }

  /**
   * @brief Tells whether the player stands in a portal that leads somewhere.
   *
   * @return `true` if pressing the interact key would take a portal.
   */
  bool nearPortal() const{
    const Prop* Door = level.portalAt(player.hitbox().bounds());
    return Door != nullptr && !Door->target.empty();
  }

  /**
   * @brief Tells whether the player is dead.
   *
   * @return `true` if the player has no health left.
   */
  bool playerDead() const{
    return !player.alive();
  }

  /**
   * @brief Tells whether the enemy is defeated.
   *
   * @return `true` if the enemy has no health left.
   */
  bool enemyDead() const{
    return !enemy.alive();
  }

private:
  void addSpark(const Hitbox& Source, const Hitbox& Target, bool OnEnemy){
    Spark S;
    Point A = Source.bounds().intersection(Target.bounds()).center();
    S.position = Vector2(A.x, A.y);
    S.onEnemy = OnEnemy;
    sparks.push_back(S);
  }

  void resolveCombat(){
    Strike Hit;
    if(enemy.alive() && player.attackStrike(Hit) && !playerHits.has(Hit.swing) && StrikeHits(Hit, enemy.body())){
      playerHits.mark(Hit.swing);
      DefenseOutcome Result = enemy.receive(Hit);
      if(Result.result == DefenseResult::Parried)
        player.parriedByEnemy(Result.recoil);
      addSpark(Hit.area, enemy.body(), true);
    }
    Strike Incoming;
    if(enemy.activeAttack(Incoming) && !enemyHits.has(Incoming.swing) && player.vulnerable() && StrikeHits(Incoming, player.hitbox())){
      DefenseOutcome Result;
      if(player.takeStrike(Incoming, Result)){
        enemyHits.mark(Incoming.swing);
        enemy.strikeResolved(Result);
        addSpark(Incoming.area, player.hitbox(), false);
      }
    }
  }
};
