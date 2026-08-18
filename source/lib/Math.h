#pragma once

// ============================================================
// Math
// ------------------------------------------------------------
// LIBRARY PURPOSE: Small math helpers used throughout the project.
// ============================================================


#include <cmath>
#include <cstdint>
#include <limits>
#include "Constants.h"

namespace Math
{
    template <typename T>
    // Returns the smaller value.
    // TODO: Implement this function.
    constexpr T min(T A, T B) {}

    template <typename T>
    // Returns the larger value.
    // TODO: Implement this function.
    constexpr T max(T A, T B) {}

    template <typename T>
    // Clamps a value between two limits.
    // TODO: Implement this function.
    constexpr T clamp(T Value, T Min, T Max) {}

    // Converts degrees to radians.
    // TODO: Implement this function.
    float toRadians(float Degrees) {}
    // Converts radians to degrees.
    // TODO: Implement this function.
    float toDegrees(float Radians) {}
    // Raises a value to a power.
    // ALGORITHM: Exponentiation by squaring for integer powers. TIME: O(log N), MEMORY: O(1).
    // TODO: Implement this function.
    float fastPower(float Base, int Exponent) {}
    // Raises a value to a power.
    // ALGORITHM: Exponentiation by squaring for integer powers. TIME: O(log N), MEMORY: O(1).
    // TODO: Implement this function.
    float fastPower(float Base, float Exponent) {}

    // ALGORITHM: Horner's method. TIME: O(N), MEMORY: O(1).
    // Handles evaluatePolynomial for this object.
    // ALGORITHM: Horner method. TIME: O(N), MEMORY: O(1).
    // TODO: Implement this function.
    float evaluatePolynomial(const float* Coefficients, std::size_t Count, float X) {}

    // Checks whether two values are close enough.
    // TODO: Implement this function.
    bool nearlyEqual(float A, float B, float Epsilon) {}
}
