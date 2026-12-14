// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#pragma once
#include "../lib/Math/Math.h"
#include "../engine/Hitbox.h"
#include "Physics.h"
#include "Input.h"
#include "Level.h"
#include "../game/enemy/AI/Combat.h"

// --- Constants ---
inline const Double PlayerRunSpeed = 260;
inline const Double PlayerJumpSpeed = 660;
inline const Double PlayerJumpCut = 220;
inline const Double PlayerDodgeSpeed = 640;
inline const Double PlayerDodgeTime = 0.26;
inline const Double PlayerDodgeInvulnerable = 0.3;
inline const Double PlayerDodgeCooldown = 0.55;
inline const Double PlayerHurtTime = 0.25;
inline const Double PlayerHurtInvulnerable = 0.9;
inline const Double PlayerParriedTime = 0.1;
inline const Double PlayerParryRecovery = 0.12;
inline const Double PlayerAirDecay = 400;

// --- States ---
/**
 * @brief What the player is doing.
 */
enum class PlayerState{
  Free,
  Attack,
  Dodge,
  Hurt,
  Parry,
  Block,
  Stagger,
  Dead
};

/**
 * @brief Which attack the player is performing.
 */
enum class AttackKind{
  None,
  Light,
  Heavy
};

/**
 * @brief Which part of an attack the player is in.
 */
enum class AttackPhase{
  None,
  Windup,
  Active,
  Recovery
};

/**
 * @brief Numbers of one player attack. Times are in seconds, the hitbox is a box placed in front of the player.
 */
struct PlayerAttack{
  Double windup;
  Double active;
  Double recovery;
  Double damage;
  Double knockback;
  Double reach;
  Double offsetY;
  Double width;
  Double height;
  Double sigmaBlock = 10;
  Double sigmaParry = 3;
  Double sigmaRecoil = 6;
  Double multiplier = 1;

  /**
   * @brief Returns the hitbox of the attack in the player's local space (the player's position is the origin, +x is forward).
   *
   * @return The attack hitbox.
   */
  Hitbox shape() const{
    return Hitbox::Rect(reach, offsetY, width, height);
  }
};

/**
 * @brief Returns the numbers of the quick attack.
 *
 * @return The light attack.
 */
inline PlayerAttack LightAttack(){
  return {0.07, 0.10, 0.20, 10, 170, 42, 0, 52, 36};
}

/**
 * @brief Returns the numbers of the slow, strong attack. Its damage is above the test enemy's poise, so it can interrupt the enemy.
 *
 * @return The heavy attack.
 */
inline PlayerAttack HeavyAttack(){
  return {0.24, 0.12, 0.36, 28, 300, 54, 0, 68, 48, 20, 5, 10, 2.0};
}

// --- Player ---
/**
 * @brief The test player: runs, jumps, attacks (light and heavy), dodges with a short invulnerable roll and can be hurt.
 * It knows nothing about the window, `update` only needs an `InputState` and the level.
 */
struct Player{
  // --- Data ---
  Body body;
  int facing = 1;
  Double health = 100;
  Double maxHealth = 100;
  PlayerState state = PlayerState::Free;
  AttackKind attackKind = AttackKind::None;
  Double timer = 0;
  Double invulnerable = 0;
  Double dodgeCooldown = 0;
  Double coyote = 0;
  Double jumpBuffer = 0;
  int swing = 0;
  Meter meter;
  PlayerRules rules;
  DecayTable decay;
  Double parryFlash = 0;
  Double hurtTime = PlayerHurtTime;

  // --- Constructors ---
  /**
   * @brief Builds the player standing at a position.
   *
   * @param Feet Point on the ground below the middle of the player.
   */
  explicit Player(Vector2 Feet){
    body.shape = Hitbox::Rect(0, 0, 24, 48);
    decay = PlayerDecayTable(rules);
    reset(Feet);
  }

  // --- Control ---
  /**
   * @brief Puts the player back to full health at a position.
   *
   * @param Feet Point on the ground below the middle of the player.
   */
  void reset(Vector2 Feet){
    body.position = Vector2(Feet.x, Feet.y - body.feet());
    body.velocity = Vector2(0, 0);
    body.onGround = false;
    health = maxHealth;
    state = PlayerState::Free;
    attackKind = AttackKind::None;
    timer = 0;
    invulnerable = 0;
    dodgeCooldown = 0;
    coyote = 0;
    jumpBuffer = 0;
    facing = 1;
    meter = Meter();
    parryFlash = 0;
    hurtTime = PlayerHurtTime;
  }

  /**
   * @brief Advances the player by one step.
   *
   * @param Dt Time step in seconds.
   * @param In Input of this step.
   * @param Solids Solid hitboxes near the player (level tiles and the enemy body).
   * @param Tops Optional one way platform tops of the level (hold Down to drop through them).
   */
  void update(Double Dt, const InputState& In, const vector<Hitbox>& Solids, const vector<AABB>* Tops = nullptr){
    if(state == PlayerState::Dead){
      body.velocity.x = Approach(body.velocity.x, 0, 1500 * Dt);
      StepBody(body, Dt, Solids, Tops, false);
      return;
    }
    timer += Dt;
    parryFlash = Max(parryFlash - Dt, Double(0));
    meter.tick(Dt, decay, rules.resetFraction * rules.staggerMax);
    if(meter.staggered() && state != PlayerState::Stagger){
      state = PlayerState::Stagger;
      attackKind = AttackKind::None;
      timer = 0;
      LogInfo("Player.h", "Player::update", "The player is staggered.");
    }
    invulnerable = Max(invulnerable - Dt, Double(0));
    dodgeCooldown = Max(dodgeCooldown - Dt, Double(0));
    jumpBuffer = Max(jumpBuffer - Dt, Double(0));
    if(In.isPressed(Action::Jump))
      jumpBuffer = 0.12;
    coyote = body.onGround ? Double(0.1) : Max(coyote - Dt, Double(0));
    Double Dir = 0;
    if(In.isHeld(Action::Right))
      Dir += 1;
    if(In.isHeld(Action::Left))
      Dir -= 1;
    if(state == PlayerState::Free)
      updateFree(Dt, In, Dir);
    else if(state == PlayerState::Attack)
      updateAttack(Dt, In, Dir);
    else if(state == PlayerState::Dodge)
      updateDodge();
    else if(state == PlayerState::Parry)
      updateParry(Dt, In, Dir);
    else if(state == PlayerState::Block)
      updateBlock(Dt, In);
    else if(state == PlayerState::Stagger){
      body.velocity.x = Approach(body.velocity.x, 0, 1500 * Dt);
      if(!meter.staggered())
        state = PlayerState::Free;
    }
    else if(timer >= hurtTime)
      state = PlayerState::Free;
    if(state == PlayerState::Hurt)
      body.velocity.x = Approach(body.velocity.x, 0, 900 * Dt);
    StepBody(body, Dt, Solids, Tops, In.isHeld(Action::Down));
  }

  /**
   * @brief Resolves a strike from the enemy with the spec's rules (`ResolvePlayerDefense`): parry (inside the window), block, hit, the 3x hit on a
   * staggered player, or nothing while invulnerable (dodging, just hurt, just parried). Applies damage, stagger and knockback.
   *
   * @param Hit The strike that touched the player.
   * @param Out Receives the outcome (for the enemy's learning and its recoil).
   * @return `false` if nothing happened (dodged or dead), `true` if the strike was resolved.
   */
  bool takeStrike(const Strike& Hit, DefenseOutcome& Out){
    if(state == PlayerState::Dead || invulnerable > 0){
      Out = DefenseOutcome();
      Out.result = DefenseResult::Dodged;
      return false;
    }
    PlayerStance Stance;
    Stance.parrying = state == PlayerState::Parry && timer < rules.parryStance;
    Stance.parryElapsed = timer;
    Stance.blocking = state == PlayerState::Block;
    Out = ResolvePlayerDefense(Hit, Stance, meter, rules);
    if(Out.result == DefenseResult::Parried){
      invulnerable = 0.2;
      parryFlash = 0.25;
      body.velocity.x = -Hit.direction * 60;
      return true;
    }
    health -= Out.damage;
    if(Out.result == DefenseResult::Blocked){
      body.velocity.x = Hit.direction * Hit.knockback * 0.3;
      invulnerable = 0.25;
    }
    else{
      invulnerable = PlayerHurtInvulnerable;
      attackKind = AttackKind::None;
      timer = 0;
      body.velocity.x = Hit.direction * Hit.knockback;
      body.velocity.y = -220;
      hurtTime = PlayerHurtTime;
      state = PlayerState::Hurt;
    }
    if(health <= 0){
      health = 0;
      state = PlayerState::Dead;
      LogInfo("Player.h", "Player::takeStrike", "The player died.");
    }
    else if(meter.staggered()){
      state = PlayerState::Stagger;
      timer = 0;
    }
    return true;
  }

  /**
   * @brief Applies a hit from the enemy and returns whether it landed (a shortcut of `takeStrike` for callers that do not need the outcome).
   *
   * @param Hit The strike that touched the player.
   * @return `true` if the strike was resolved (hit, blocked, parried), `false` if it was dodged or the player is dead.
   */
  bool takeHit(const Strike& Hit){
    DefenseOutcome Out;
    return takeStrike(Hit, Out);
  }

  /**
   * @brief The enemy parried the player's attack: the player takes the attacker's recoil stagger and is thrown off balance for a moment.
   *
   * @param Recoil Stagger added to the player's meter (`sigma_R` of the attack).
   */
  void parriedByEnemy(Double Recoil){
    if(state == PlayerState::Dead)
      return;
    meter.add(Recoil, rules.staggerMax, rules.staggerDuration, rules.staggerMax);
    attackKind = AttackKind::None;
    state = meter.staggered() ? PlayerState::Stagger : PlayerState::Hurt;
    hurtTime = PlayerParriedTime;
    timer = 0;
    body.velocity.x = -facing * 120;
    LogInfo("Player.h", "Player::parriedByEnemy", "The player was parried.", {DEBUG_VAR(Recoil)});
  }

  // --- Queries ---
  /**
   * @brief Returns the body hitbox in world space, used to receive hits.
   *
   * @return The body hitbox.
   */
  Hitbox hitbox() const{
    return body.hitbox();
  }

  /**
   * @brief Tells whether the player is alive.
   *
   * @return `true` while the player has health left.
   */
  bool alive() const{
    return state != PlayerState::Dead;
  }

  /**
   * @brief Tells whether a hit would land right now.
   *
   * @return `true` if the player is alive and not invulnerable.
   */
  bool vulnerable() const{
    return state != PlayerState::Dead && invulnerable <= 0;
  }

  /**
   * @brief Returns the numbers of the attack in progress.
   *
   * @return The current attack, the light one when the player is not attacking.
   */
  PlayerAttack attack() const{
    return attackKind == AttackKind::Heavy ? HeavyAttack() : LightAttack();
  }

  /**
   * @brief Returns which part of an attack the player is in.
   *
   * @return The phase, `AttackPhase::None` when the player is not attacking.
   */
  AttackPhase attackPhase() const{
    if(state != PlayerState::Attack)
      return AttackPhase::None;
    PlayerAttack A = attack();
    if(timer < A.windup)
      return AttackPhase::Windup;
    if(timer < A.windup + A.active)
      return AttackPhase::Active;
    return AttackPhase::Recovery;
  }

  /**
   * @brief Returns the hitbox the attack covers, also during the windup, so it can be drawn. Its origin is the player's position and it is mirrored with the facing.
   *
   * @return The attack area in world space.
   */
  Hitbox attackArea() const{
    return attack().shape().placed(body.position, facing);
  }

  /**
   * @brief Returns the damaging strike of the attack, only while it is active.
   *
   * @param Out Receives the strike.
   * @return `true` if an attack is active and `Out` was filled.
   */
  bool attackStrike(Strike& Out) const{
    if(attackPhase() != AttackPhase::Active)
      return false;
    PlayerAttack A = attack();
    Out.area = attackArea();
    Out.damage = A.damage;
    Out.knockback = A.knockback;
    Out.direction = facing;
    Out.team = Team::Player;
    Out.swing = swing;
    Out.sigmaBlock = A.sigmaBlock;
    Out.sigmaParry = A.sigmaParry;
    Out.sigmaRecoil = A.sigmaRecoil;
    Out.parryMultiplier = A.multiplier;
    return true;
  }

private:
  void updateFree(Double Dt, const InputState& In, Double Dir){
    Double Accel = body.onGround ? Double(2800) : Double(1700);
    if(Dir == 0)
      Accel = body.onGround ? Double(3200) : Double(500);
    body.velocity.x = Approach(body.velocity.x, Dir * PlayerRunSpeed, Accel * Dt);
    if(Dir != 0)
      facing = Dir > 0 ? 1 : -1;
    if(jumpBuffer > 0 && coyote > 0){
      body.velocity.y = -PlayerJumpSpeed;
      jumpBuffer = 0;
      coyote = 0;
    }
    if(!In.isHeld(Action::Jump) && body.velocity.y < -PlayerJumpCut)
      body.velocity.y = -PlayerJumpCut;
    if(In.isPressed(Action::Dodge) && dodgeCooldown <= 0)
      startDodge(Dir);
    else if(In.isPressed(Action::Parry))
      startParry();
    else if(In.isHeld(Action::Block))
      startBlock();
    else if(In.isPressed(Action::Heavy))
      startAttack(AttackKind::Heavy);
    else if(In.isPressed(Action::Attack))
      startAttack(AttackKind::Light);
  }

  void updateAttack(Double Dt, const InputState& In, Double Dir){
    PlayerAttack A = attack();
    body.velocity.x = Approach(body.velocity.x, 0, (body.onGround ? Double(2400) : PlayerAirDecay) * Dt);
    if(timer >= A.windup + A.active && In.isPressed(Action::Dodge) && dodgeCooldown <= 0){
      startDodge(Dir);
      return;
    }
    if(timer >= A.windup + A.active && In.isPressed(Action::Parry)){
      startParry();
      return;
    }
    if(timer >= A.windup + A.active + A.recovery){
      state = PlayerState::Free;
      attackKind = AttackKind::None;
    }
  }

  void updateDodge(){
    if(timer >= PlayerDodgeTime){
      state = PlayerState::Free;
      body.velocity.x *= 0.3;
      return;
    }
    body.velocity.x = facing * PlayerDodgeSpeed * (Double(1) - timer / PlayerDodgeTime * 0.5);
  }

  void startParry(){
    state = PlayerState::Parry;
    attackKind = AttackKind::None;
    timer = 0;
    if(body.onGround)
      body.velocity.x *= 0.3;
  }

  void startBlock(){
    state = PlayerState::Block;
    attackKind = AttackKind::None;
    timer = 0;
  }

  void updateParry(Double Dt, const InputState& In, Double Dir){
    body.velocity.x = Approach(body.velocity.x, 0, (body.onGround ? Double(2400) : PlayerAirDecay) * Dt);
    if(timer < rules.parryStance)
      return;
    if(In.isHeld(Action::Block)){
      state = PlayerState::Block;
      timer = 0;
    }
    else if(In.isPressed(Action::Dodge) && dodgeCooldown <= 0)
      startDodge(Dir);
    else if(In.isPressed(Action::Heavy))
      startAttack(AttackKind::Heavy);
    else if(In.isPressed(Action::Attack))
      startAttack(AttackKind::Light);
    else if(timer >= rules.parryStance + PlayerParryRecovery)
      state = PlayerState::Free;
  }

  void updateBlock(Double Dt, const InputState& In){
    body.velocity.x = Approach(body.velocity.x, 0, (body.onGround ? Double(2400) : PlayerAirDecay) * Dt);
    if(!In.isHeld(Action::Block))
      state = PlayerState::Free;
  }

  void startAttack(AttackKind Kind){
    state = PlayerState::Attack;
    attackKind = Kind;
    timer = 0;
    swing++;
  }

  void startDodge(Double Dir){
    state = PlayerState::Dodge;
    attackKind = AttackKind::None;
    timer = 0;
    if(Dir != 0)
      facing = Dir > 0 ? 1 : -1;
    body.velocity.x = facing * PlayerDodgeSpeed;
    invulnerable = Max(invulnerable, Double(PlayerDodgeInvulnerable));
    dodgeCooldown = PlayerDodgeCooldown;
  }
};
