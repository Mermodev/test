#pragma once

// ============================================================
// Damage
// ------------------------------------------------------------
// LIBRARY PURPOSE: Damage and poise calculations.
// ============================================================


struct DamageResult
{
    float HealthDamage = 0.0f;
    float PoiseDamage = 0.0f;
    bool Staggered = false;
};

class Damage
{
public:
    // Handles calculate for this object.
    // TODO: Implement this function.
    DamageResult calculate(float Damage, float Defense, float PoiseDamage, float Poise) {}
};
