#pragma once

// ============================================================
// Random
// ------------------------------------------------------------
// LIBRARY PURPOSE: Random number generation helpers.
// ============================================================


#include <cstdint>

class Random
{
public:
    // Sets the random generator seed.
    // TODO: Implement this function.
    void seed(std::uint64_t Seed) {}
    // Returns the next random unsigned integer.
    // TODO: Implement this function.
    std::uint32_t nextUInt() {}
    // Returns the next random float.
    // TODO: Implement this function.
    float nextFloat() {}
    // Returns a random value in the requested range.
    // TODO: Implement this function.
    float range(float Min, float Max) {}
    // Returns a random value in the requested range.
    // TODO: Implement this function.
    int range(int Min, int Max) {}
    // Runs a probability check.
    // TODO: Implement this function.
    bool chance(float Probability) {}
};
