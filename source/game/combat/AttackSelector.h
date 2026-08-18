#pragma once

// ============================================================
// AttackSelector
// ------------------------------------------------------------
// LIBRARY PURPOSE: Attack selection using usefulness and combat state.
// ============================================================


#include <vector>
#include "Attack.h"
#include "AttackBasket.h"
#include "ZoneMap.h"
#include "ZoneScoring.h"

class AttackSelector
{
public:
    // Starts this system and prepares its resources.
    // TODO: Implement this function.
    void initialize(const AttackBasketConfig& Config) {}
    const Attack* choose(
        const std::vector<Attack>& Attacks,
        ZoneMap& Zones,
        const Behaviour& Behaviour,
        const BehaviourMemory& Memory,
        const HitboxSet& PlayerHitboxes,
        const Transform& PlayerTransform
    );

    // Handles clearBasket for this object.
    // TODO: Implement this function.
    void clearBasket() {}
};
