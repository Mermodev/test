#pragma once

// ============================================================
// Adaptation
// ------------------------------------------------------------
// LIBRARY PURPOSE: Turns remembered behaviour into decision modifiers.
// ============================================================


#include "Behaviour.h"
#include "BehaviourMemory.h"

class Adaptation
{
public:
    // Calculates the learned modifier for an attack.
    // TODO: Implement this function.
    float getAttackModifier(const BehaviourMemory& Memory, const std::string& AttackId) const {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(Behaviour& Behaviour, const BehaviourMemory& Memory) {}
    // Returns the object to its initial state.
    // TODO: Implement this function.
    void reset(Behaviour& Behaviour, BehaviourMemory& Memory) {}
};
