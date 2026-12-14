#pragma once
#include "../../../lib/Math/Math.h"
#include "../../../engine/Hitbox.h"
#include "Rules.h"

// --- Results ---
/**
 * @brief How a strike ended for the defender (spec: outcome classes). `StaggerHit` is the single 3x hit on a staggered target.
 */
enum class DefenseResult{
  Dodged,
  Hit,
  Blocked,
  Parried,
  StaggerHit
};

/**
 * @brief What the player was doing at the moment a strike arrived. `parryElapsed` is the time since the parry stance began.
 */
struct PlayerStance{
  bool parrying = false;
  Double parryElapsed = 0;
  bool blocking = false;
  bool invulnerable = false;
};

/**
 * @brief The outcome of a strike against the player or the enemy. `damage` is what the defender loses, `recoil` is the stagger the attacker takes
 * (only when parried), `hasError` and `errorFrames` describe a parry attempt (frames, positive = late) for the timing skill.
 */
struct DefenseOutcome{
  DefenseResult result = DefenseResult::Hit;
  Double damage = 0;
  Double recoil = 0;
  bool hasError = false;
  Double errorFrames = 0;
};

// --- Player defence ---
/**
 * @brief Resolves a strike against the player with the rules of the spec and updates the player's meter.
 * A parry succeeds when the strike lands inside the effective window of the stance (`EffectiveWindow`), a failed attempt falls through as a hit,
 * a block always works and lets `meter / max` of the damage through, a hit adds `eta_h sigma_B`, a parry adds `sigma_P` capped below the maximum.
 * A staggered player takes one 3x hit that ends the stun.
 *
 * @param Hit The strike.
 * @param Stance What the player was doing.
 * @param Meter The player's stagger meter (changed).
 * @param Rules Player rules.
 * @return The outcome.
 */
inline DefenseOutcome ResolvePlayerDefense(const Strike& Hit, const PlayerStance& Stance, Meter& PlayerMeter, const PlayerRules& Rules){
  DefenseOutcome Out;
  if(Stance.invulnerable){
    Out.result = DefenseResult::Dodged;
    return Out;
  }
  if(PlayerMeter.staggered()){
    Out.result = DefenseResult::StaggerHit;
    Out.damage = Hit.damage * 3;
    PlayerMeter.stun = 0;
    PlayerMeter.value = Rules.resetFraction * Rules.staggerMax;
    PlayerMeter.tau = 0;
    return Out;
  }
  if(Stance.parrying){
    Double Window = EffectiveWindow(Rules.baseWindow, Hit.parryMultiplier, Rules);
    Double Frames = Stance.parryElapsed * 60;
    Out.hasError = Window > 0;
    Out.errorFrames = Frames - Window / 2;
    if(Window > 0 && Frames <= Window){
      Out.result = DefenseResult::Parried;
      Out.recoil = Hit.sigmaRecoil;
      PlayerMeter.add(Hit.sigmaParry, Rules.staggerMax, Rules.staggerDuration, Rules.staggerMax - 1);
      return Out;
    }
  }
  if(Stance.blocking){
    Out.result = DefenseResult::Blocked;
    Out.damage = Hit.damage * Clamp(PlayerMeter.value / Rules.staggerMax, Double(0), Double(1));
    PlayerMeter.add(Hit.sigmaBlock * Rules.blockStagger, Rules.staggerMax, Rules.staggerDuration, Rules.staggerMax);
    return Out;
  }
  Out.result = DefenseResult::Hit;
  Out.damage = Hit.damage;
  PlayerMeter.add(Hit.sigmaBlock * Rules.hitStaggerRatio, Rules.staggerMax, Rules.staggerDuration, Rules.staggerMax);
  return Out;
}

// --- Enemy defence ---
/**
 * @brief Resolves a strike against the enemy: the parry roll, then the block roll, then a hit (spec: enemy defence). In the winddown the chances are
 * multiplied by `winddownParryMul` and `winddownBlockMul`. An enemy that cannot defend (committed to an attack) takes the hit. A staggered enemy takes the
 * single 3x hit. The enemy's meter is updated with the same rules as the player's.
 *
 * @param Ai Enemy parameters.
 * @param EnemyMeter The enemy's stagger meter (changed).
 * @param HpFraction Enemy HP as a fraction, 0 to 1.
 * @param Able `true` if the enemy can defend right now (guarding or idle).
 * @param Winddown `true` if it is in the winddown of its own attack.
 * @param Hit The strike.
 * @param Rng Random generator of the enemy.
 * @param Rules Player rules (stagger ratio of a hit).
 * @return The outcome.
 */
inline DefenseOutcome ResolveEnemyDefense(const EnemyAi& Ai, Meter& EnemyMeter, Double HpFraction, bool Able, bool Winddown, const Strike& Hit, Random& Rng, const PlayerRules& Rules){
  (void)HpFraction;
  DefenseOutcome Out;
  if(EnemyMeter.staggered()){
    Out.result = DefenseResult::StaggerHit;
    Out.damage = Hit.damage * 3;
    EnemyMeter.stun = 0;
    EnemyMeter.value = Ai.resetFraction * Ai.staggerMax;
    EnemyMeter.tau = 0;
    return Out;
  }
  Double X = EnemyMeter.value / Ai.staggerMax;
  if(Able){
    Double PParry = ScaledParry(ParryChance(Ai, X), Hit.parryMultiplier);
    Double PBlock = BlockChance(Ai, X);
    if(Winddown){
      PParry *= Ai.winddownParryMul;
      PBlock *= Ai.winddownBlockMul;
    }
    if(Rng.chance(Clamp(PParry, Double(0), Double(1)))){
      Out.result = DefenseResult::Parried;
      Out.recoil = Hit.sigmaRecoil;
      EnemyMeter.add(Hit.sigmaParry, Ai.staggerMax, Ai.staggerDuration, Ai.staggerMax);
      return Out;
    }
    if(Rng.chance(Clamp(PBlock, Double(0), Double(1)))){
      Out.result = DefenseResult::Blocked;
      Out.damage = Hit.damage * Seepage(Ai, X);
      EnemyMeter.add(Hit.sigmaBlock, Ai.staggerMax, Ai.staggerDuration, Ai.staggerMax);
      return Out;
    }
  }
  Out.result = DefenseResult::Hit;
  Out.damage = Hit.damage;
  EnemyMeter.add(Hit.sigmaBlock * Rules.hitStaggerRatio, Ai.staggerMax, Ai.staggerDuration, Ai.staggerMax);
  return Out;
}
