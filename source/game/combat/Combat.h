#pragma once

// ============================================================
// Combat
// ------------------------------------------------------------
// LIBRARY PURPOSE: The central combat update and resolution layer.
// ============================================================


#include "AttackSelector.h"
#include "Parry.h"
#include "Damage.h"

class Combat
{
public:
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
    // Resolves the current attack against its targets.
    // TODO: Implement this function.
    void resolveAttack(Attack& Attack) {}
    // Determines whether an attack is parried or deflected.
    // TODO: Implement this function.
    ParryResult resolveParry(Attack& Attack, float RemainingWindupPercent, float RandomValue) {}
    // Calculates final damage and poise damage.
    // TODO: Implement this function.
    DamageResult resolveDamage(float Damage, float Defense, float PoiseDamage, float Poise) {}
};
