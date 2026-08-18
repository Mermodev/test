#pragma once

// ============================================================
// Enemy
// ------------------------------------------------------------
// LIBRARY PURPOSE: A runtime enemy instance and its state.
// ============================================================


#include <string>
#include "EnemyType.h"
#include "EnemyStats.h"
#include "../movement/Movement.h"
#include "../combat/Attack.h"
#include "../ai/Behaviour.h"
#include "../../engine/Physics.h"

struct Enemy
{
    std::string Id;
    EnemyType Type = EnemyType::Unknown;
    EnemyStats Stats;
    PhysicsBody Body;
    HitboxSet Hitboxes;
    MovementConfig MovementConfig;
    Behaviour Behaviour;
    Vector2 Position;

    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
    // Applies damage to the object.
    // TODO: Implement this function.
    void applyDamage(float Damage) {}
    // Removes poise from the object.
    // TODO: Implement this function.
    void losePoise(float Amount) {}
    // Checks whether the object is alive.
    // TODO: Implement this function.
    bool isAlive() const {}
};
