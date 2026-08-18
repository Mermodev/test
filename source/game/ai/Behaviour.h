#pragma once

// ============================================================
// Behaviour
// ------------------------------------------------------------
// LIBRARY PURPOSE: Enemy behaviour curves and their evaluations.
// ============================================================


#include <vector>
#include "../../lib/Polynomial.h"

struct Behaviour
{
    Polynomial Aggression;
    Polynomial AttackDesire;
    float Basis = 1.0f;

    // Evaluates aggression at the current HP.
    // TODO: Implement this function.
    float evaluateAggression(float HP) const {}
    // Evaluates attack desire at the current HP.
    // TODO: Implement this function.
    float evaluateAttackDesire(float HP) const {}
    // Applies the fixed score basis.
    // TODO: Implement this function.
    float scoreBasis(float Score) const {}
};
