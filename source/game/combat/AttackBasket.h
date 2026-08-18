#pragma once

// ============================================================
// AttackBasket
// ------------------------------------------------------------
// LIBRARY PURPOSE: The temporary pool of attacks an enemy can choose from.
// ============================================================


#include <vector>
#include "Attack.h"

struct AttackBasketConfig
{
    std::size_t Size = 4;
    std::size_t MaxOccurrences = 2;
    float RepeatDivisor = 3.0f;
    int ZeroScoreClearCount = 3;
};

class AttackBasket
{
public:
    // Sets up the attack basket.
    // TODO: Implement this function.
    void configure(const AttackBasketConfig& Config) {}
    // Builds the attack basket from usefulness values.
    // TODO: Implement this function.
    void fill(const std::vector<Attack>& Attacks, const std::vector<float>& Usefulness) {}
    // Chooses the next available attack.
    // TODO: Implement this function.
    const Attack* choose() const {}
    // Removes the selected attack.
    // TODO: Implement this function.
    void removeSelected() {}
    // Removes the current stored state.
    // TODO: Implement this function.
    void clear() {}
    // Checks whether there are no stored items.
    // TODO: Implement this function.
    bool empty() const {}
    // Checks whether the basket should be cleared.
    // TODO: Implement this function.
    bool shouldClear() const {}
    // Records another failed selection attempt.
    // TODO: Implement this function.
    void recordZeroScore() {}
    // Counts occurrences of an attack.
    // TODO: Implement this function.
    std::size_t count(const std::string& AttackId) const {}
};
