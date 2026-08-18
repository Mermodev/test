#pragma once

// ============================================================
// Stagger
// ------------------------------------------------------------
// LIBRARY PURPOSE: Checks for poise-based stagger states.
// ============================================================


struct Stagger
{
    float Duration = 0.0f;
    float PoiseDamage = 0.0f;

    // Checks whether poise loss causes a stagger.
    // TODO: Implement this function.
    bool shouldStagger(float Poise, float MaxPoise) const {}
};
