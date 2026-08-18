#pragma once

// ============================================================
// Player
// ------------------------------------------------------------
// LIBRARY PURPOSE: The runtime player state and actions.
// ============================================================


#include "PlayerState.h"
#include "../../engine/Physics.h"
#include "../../game/movement/Movement.h"
#include "../../game/combat/Attack.h"

struct Player
{
    Vector2 Position;
    PhysicsBody Body;
    HitboxSet Hitboxes;
    MovementConfig MovementConfig;
    PlayerState State = PlayerState::Normal;
    float HP = 0.0f;
    float MaxHP = 0.0f;
    float Poise = 0.0f;
    float MaxPoise = 0.0f;

    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
    // Applies damage to the object.
    // TODO: Implement this function.
    void applyDamage(float Damage) {}
    // Removes poise from the object.
    // TODO: Implement this function.
    void losePoise(float Amount) {}
    // Checks whether the player can act.
    // TODO: Implement this function.
    bool canAct() const {}
};
