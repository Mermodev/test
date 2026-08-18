#pragma once

// ============================================================
// ZoneScoring
// ------------------------------------------------------------
// LIBRARY PURPOSE: Combines zone coverage and behaviour into attack scores.
// ============================================================


#include "Zone.h"
#include "AttackContext.h"
#include "../ai/Behaviour.h"
#include "../ai/BehaviourMemory.h"

struct ScoreModifiers
{
    float EnemyBeingHit = 1.0f;
    float EnemyHitting = 1.0f;
    float Other = 1.0f;
};

class ZoneScoring
{
public:
    // TIME: O(Z), MEMORY: O(Z) for output.
    std::vector<float> calculate(
        const ZoneMap& Zones,
        const Behaviour& Behaviour,
        const BehaviourMemory& Memory,
        const ScoreModifiers& Modifiers,
        float HP
    ) const;

    // Applies the configured score basis.
    // TODO: Implement this function.
    float applyBasis(float Score, float Basis) const {}
};
