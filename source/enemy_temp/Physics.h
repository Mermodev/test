// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#pragma once
#include <vector>
#include "../lib/Math/Math.h"
#include "../engine/Hitbox.h"

// --- Constants ---
inline const Double Gravity = 2000;
inline const Double MaxFallSpeed = 1100;

// --- Body ---
/**
 * @brief A moving object with gravity. `position` is the origin of `shape`, the local hitbox (see `Hitbox`).
 * `onGround` and `hitWall` are set by `StepBody`.
 */
struct Body{
  Vector2 position;
  Vector2 velocity;
  Hitbox shape;
  bool onGround = false;
  bool hitWall = false;

  /**
   * @brief Returns the hitbox of the body in world space.
   *
   * @return The world space hitbox.
   */
  Hitbox hitbox() const{
    return shape.placed(position, 1);
  }

  /**
   * @brief Returns how far the lowest point of the shape is below the position, so a body can be put on the ground.
   *
   * @return The distance from the position to the feet.
   */
  Double feet() const{
    return shape.bounds().max.y;
  }
};

// --- Stepping ---
/**
 * @brief Moves a body for one time step: applies gravity, moves along x then along y and pushes the body out of solid hitboxes against its own movement.
 * Sets `onGround` when the body lands on something and `hitWall` when it runs into something sideways.
 *
 * @param Target Body to move.
 * @param Dt Time step in seconds.
 * @param Solids Solid hitboxes in world space near the body (see `Level::solidsNear`).
 * @param Tops Optional one way platform tops (boxes of zero height): the body lands on them when it falls from above and passes through them otherwise.
 * @param Drop `true` to fall through the tops.
 */
inline void StepBody(Body& Target, Double Dt, const vector<Hitbox>& Solids, const vector<AABB>* Tops = nullptr, bool Drop = false){
  Target.hitWall = false;
  Target.position.x += Target.velocity.x * Dt;
  for(const Hitbox& Solid : Solids){
    Double Push;
    Double Sign = Target.velocity.x > 0 ? Double(-1) : (Target.velocity.x < 0 ? Double(1) : (Target.position.x < Solid.center().x ? Double(-1) : Double(1)));
    if(Target.hitbox().pushAlong(Solid, Vector2(Sign, 0), Push)){
      Target.position.x += Sign * Push;
      Target.velocity.x = 0;
      Target.hitWall = true;
    }
  }
  Target.onGround = false;
  Double FeetBefore = Target.hitbox().bounds().max.y;
  Target.velocity.y = Min(Target.velocity.y + Gravity * Dt, Double(MaxFallSpeed));
  Target.position.y += Target.velocity.y * Dt;
  for(const Hitbox& Solid : Solids){
    Double Push;
    Double Sign = Target.velocity.y > 0 ? Double(-1) : Double(1);
    if(Target.hitbox().pushAlong(Solid, Vector2(0, Sign), Push)){
      Target.position.y += Sign * Push;
      if(Target.velocity.y > 0)
        Target.onGround = true;
      Target.velocity.y = 0;
    }
  }
  if(Tops != nullptr && !Drop && Target.velocity.y >= 0)
    for(const AABB& Top : *Tops){
      AABB Bounds = Target.hitbox().bounds();
      if(FeetBefore <= Top.min.y + 1 && Bounds.max.y >= Top.min.y && Bounds.max.x > Top.min.x && Bounds.min.x < Top.max.x){
        Target.position.y -= Bounds.max.y - Top.min.y;
        Target.velocity.y = 0;
        Target.onGround = true;
      }
    }
}

/**
 * @brief Moves a value towards a target by at most a step. Useful for acceleration and friction.
 *
 * @param Value Current value.
 * @param Target Value to reach.
 * @param Step Largest change allowed.
 * @return The new value.
 */
inline Double Approach(Double Value, Double Target, Double Step){
  if(Value < Target)
    return Min(Value + Step, Target);
  return Max(Value - Step, Target);
}
