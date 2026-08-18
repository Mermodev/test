#pragma once

// ============================================================
// Polynomial
// ------------------------------------------------------------
// LIBRARY PURPOSE: Polynomial data used by enemy behaviour curves.
// ============================================================


#include <vector>
#include <cstddef>

struct Polynomial
{
    std::vector<float> Coefficients;

    // Evaluates the polynomial at a value.
    // TODO: Implement this function.
    float evaluate(float X) const {}
    // Normalizes the polynomial coefficients.
    // TODO: Implement this function.
    void normalize() {}
    // Returns the polynomial degree.
    // TODO: Implement this function.
    std::size_t degree() const {}
    // Checks whether there are no stored items.
    // TODO: Implement this function.
    bool empty() const {}
};
