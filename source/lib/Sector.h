#pragma once

// ============================================================
// Sector
// ------------------------------------------------------------
// LIBRARY PURPOSE: Circular sectors used by the enemy zone system.
// ============================================================


#include "Vector2.h"
#include "Polygon.h"

struct Sector
{
    Vector2 Center;
    float InnerRadius = 0.0f;
    float OuterRadius = 0.0f;
    float StartAngle = 0.0f;
    float EndAngle = 0.0f;

    // TIME: O(1) for sector parameter checks.
    // Checks whether a point is inside the shape.
    // TODO: Implement this function.
    bool contains(const Vector2& Point) const {}

    // Builds a finite polygon approximation of the circular sector.
    // TIME: O(S), MEMORY: O(S).
    // Approximates the sector with a polygon.
    // TODO: Implement this function.
    Polygon approximate(std::size_t Segments) const {}

    // Returns the shape area.
    // TODO: Implement this function.
    float area() const {}
};
