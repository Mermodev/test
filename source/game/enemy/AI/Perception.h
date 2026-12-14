#pragma once
#include <deque>
#include "../../../lib/Math/Math.h"
#include "../../../engine/Hitbox.h"
#include "ValueEngine.h"

// --- Percept ---
/**
 * @brief A flat top the enemy can stand on: from `left` to `right` at height `top` (y grows downwards). The game lists every floor and platform top.
 */
struct Surface{
  Double left = 0;
  Double right = 0;
  Double top = 0;
};

/**
 * @brief What the game tells the enemy about the player every step. The enemy never reads the game's player object, only this.
 * `phase` describes the action in progress, `canAct` is false while the player is stunned, hurt, locked in an animation or dead (spec: decision-eligible).
 */
struct Percept{
  Hitbox body;
  Vector2 velocity;
  PlayerPhase phase = PlayerPhase::Idle;
  Double phaseRemaining = 0;
  bool alive = true;
  bool canAct = true;
  bool dodging = false;
  bool attackStarted = false;
  Double attackMultiplier = 1;
  Double attackDamage = 10;
  Double hp = 1;
  Meter meter;
  vector<Surface> surfaces;
  bool onGround = true;
  bool hasGround = false;
  Double groundY = 0;
  Double arenaLeft = -1e9;
  Double arenaRight = 1e9;

  Point center() const{
    return body.center();
  }
};

/**
 * @brief Ring buffer of the last second of percepts, so the enemy can react to what the player did a moment ago (the reaction delay)
 * instead of to the current frame. HP and meters are read exact, only actions in progress are delayed.
 */
class Perception{
public:
  /**
   * @brief Stores this step's percept.
   *
   * @param Dt Time step in seconds.
   * @param P The percept.
   */
  void push(Double Dt, const Percept& P){
    buffer.push_back(P);
    steps.push_back(Dt);
    total += Dt;
    while(total > 1.0 && buffer.size() > 1){
      total -= steps.front();
      steps.pop_front();
      buffer.pop_front();
    }
  }

  /**
   * @brief Returns the percept from about `Delay` seconds ago (the oldest one if the buffer is shorter).
   *
   * @param Delay Reaction delay in seconds.
   * @return The delayed percept.
   */
  const Percept& delayed(Double Delay) const{
    Double Back = 0;
    for(size_t i = buffer.size(); i > 0; i--){
      if(Back >= Delay)
        return buffer[i - 1];
      Back += steps[i - 1];
    }
    return buffer.front();
  }

  bool empty() const{
    return buffer.empty();
  }

  const Percept& latest() const{
    return buffer.back();
  }

private:
  deque<Percept> buffer;
  deque<Double> steps;
  Double total = 0;
};
