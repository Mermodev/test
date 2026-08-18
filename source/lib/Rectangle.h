#pragma once

// ============================================================
// Rectangle
// ------------------------------------------------------------
// LIBRARY PURPOSE: Axis-aligned rectangle geometry.
// ============================================================


#include "Vector2.h"

struct Rectangle
{
    Vector2 Min;
    Vector2 Max;

    // Handles width for this object.
    // TODO: Implement this function.
    float width() const {}
    // Handles height for this object.
    // TODO: Implement this function.
    float height() const {}
    // Returns the shape area.
    // TODO: Implement this function.
    float area() const {}
    // Handles center for this object.
    // TODO: Implement this function.
    Vector2 center() const {}
    // Checks whether a point is inside the shape.
    // TODO: Implement this function.
    bool contains(const Vector2& Point) const {}
    // Checks whether two shapes intersect.
    // TODO: Implement this function.
    bool intersects(const Rectangle& Other) const {}
    // Returns the overlapping rectangle.
    // TODO: Implement this function.
    Rectangle intersection(const Rectangle& Other) const {}
    // Expands the rectangle to include a point.
    // TODO: Implement this function.
    void expand(const Vector2& Point) {}
};
