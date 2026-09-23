#pragma once

// ============================================================
// Transform
// ------------------------------------------------------------
// LIBRARY PURPOSE: Position, rotation, and scale information for world objects.
// ============================================================


#include "Vector2.h"

struct Transform
{
    Vector2 Position;
    float Rotation = 0.0f;
    Vector2 Scale = {1.0f, 1.0f};

    // Transforms a local point into world space.
    // TODO: Implement this function.
    Vector2 transformPoint(const Vector2& Point) const {}
    // Transforms a world point back into local space.
    // TODO: Implement this function.
    Vector2 inverseTransformPoint(const Vector2& Point) const {}
};
