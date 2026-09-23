#pragma once

// ============================================================
// Circle
// ------------------------------------------------------------
// LIBRARY PURPOSE: Circle geometry and intersection helpers.
// ============================================================


#include "Vector2.h"

struct Circle
{
    Vector2 Center;
    float Radius = 0.0f;

    // Returns the shape area.
    // TODO: Implement this function.
    float area() const {}
    // Checks whether a point is inside the shape.
    // TODO: Implement this function.
    bool contains(const Vector2& Point) const {}
    // Checks whether two shapes intersect.
    // TODO: Implement this function.
    bool intersects(const Circle& Other) const {}
};
