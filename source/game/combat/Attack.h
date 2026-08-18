#pragma once

// ============================================================
// Attack
// ------------------------------------------------------------
// LIBRARY PURPOSE: An attack and its windup, active, down, and recovery phases.
// ============================================================


#include <string>
#include "../../lib/Hitbox.h"
#include "../../lib/Polynomial.h"

enum class AttackPhase
{
    Ready,
    Windup,
    Active,
    Down,
    Recovery,
    Finished
};

struct Attack
{
    std::string Id;
    float Damage = 0.0f;
    float WindupTime = 0.0f;
    float ActiveTime = 0.0f;
    float DownTime = 0.0f;
    float RecoveryTime = 0.0f;
    float ParryModifier = 1.0f;
    float DeflectModifier = 1.0f;
    float PoiseDamage = 0.0f;
    float Hitstop = 0.0f;
    bool CanParry = true;
    bool CanDeflect = true;
    HitboxSet Hitboxes;

    AttackPhase Phase = AttackPhase::Ready;
    float PhaseTime = 0.0f;

    // Starts the current action or phase.
    // TODO: Implement this function.
    void begin() {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
    // Finishes the current action or phase.
    // TODO: Implement this function.
    void finish() {}
    // Checks whether the attack has finished.
    // TODO: Implement this function.
    bool isFinished() const {}
    // Returns progress through the attack windup.
    // TODO: Implement this function.
    float windupProgress() const {}
};
