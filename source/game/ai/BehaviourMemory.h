#pragma once

// ============================================================
// BehaviourMemory
// ------------------------------------------------------------
// LIBRARY PURPOSE: Shared long-term memory of combat observations.
// ============================================================


#include <unordered_map>
#include <string>

struct AttackMemory
{
    int TimesUsed = 0;
    int TimesPlayerHit = 0;
    int TimesPlayerParried = 0;
    int TimesEnemyHit = 0;
    int TimesEnemyParried = 0;
};

struct BehaviourMemory
{
    std::unordered_map<std::string, AttackMemory> Attacks;

    // Records that the player was hit.
    // TODO: Implement this function.
    void recordPlayerHit(const std::string& AttackId) {}
    // Records that the player parried.
    // TODO: Implement this function.
    void recordPlayerParry(const std::string& AttackId) {}
    // Records that the enemy was hit.
    // TODO: Implement this function.
    void recordEnemyHit(const std::string& AttackId) {}
    // Records that the enemy parried.
    // TODO: Implement this function.
    void recordEnemyParry(const std::string& AttackId) {}
    // Returns the object to its initial state.
    // TODO: Implement this function.
    void reset() {}
};
