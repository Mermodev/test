#pragma once

// ============================================================
// Segment
// ------------------------------------------------------------
// LIBRARY PURPOSE: Line segment geometry and measurements.
// ============================================================


#include "Vector2.h"

struct Segment
{
    Vector2 A;
    Vector2 B;

    // Returns the length.
    // TODO: Implement this function.
    float length() const {}
    // Handles direction for this object.
    // TODO: Implement this function.
    Vector2 direction() const {}
};
