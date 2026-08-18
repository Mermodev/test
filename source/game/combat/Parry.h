#pragma once

// ============================================================
// Parry
// ------------------------------------------------------------
// LIBRARY PURPOSE: Parry and deflect timing and combat effects.
// ============================================================


#include "Attack.h"

enum class ParryResult
{
    None,
    Hit,
    Deflected,
    Parried
};

class Parry
{
public:
    // Resolves static collisions for a body.
    // TODO: Implement this function.
    ParryResult resolve(const Attack& Attack, float RemainingWindupPercent, float RandomValue) const {}
    // Applies a successful parry.
    // TODO: Implement this function.
    void applyParry(Attack& Attack) {}
    // Applies a successful deflection.
    // TODO: Implement this function.
    void applyDeflect(Attack& Attack) {}
};
