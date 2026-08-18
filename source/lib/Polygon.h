#pragma once

// ============================================================
// Polygon
// ------------------------------------------------------------
// LIBRARY PURPOSE: Polygon geometry and convex decomposition.
// ============================================================


#include <vector>
#include "Vector2.h"
#include "Rectangle.h"

struct Polygon
{
    std::vector<Vector2> Vertices;

    // Returns the polygon area with winding sign.
    // ALGORITHM: Shoelace formula. TIME: O(N), MEMORY: O(1).
    // TODO: Implement this function.
    float signedArea() const {}
    // Returns the shape area.
    // TODO: Implement this function.
    float area() const {}
    // Returns the polygon centre of mass.
    // TODO: Implement this function.
    Vector2 centroid() const {}
    // Returns the shape bounds.
    // TODO: Implement this function.
    Rectangle boundingBox() const {}
    // Checks whether a point is inside the shape.
    // TODO: Implement this function.
    bool contains(const Vector2& Point) const {}

    // ALGORITHM: Separating Axis Theorem for convex polygons.
    // TIME: O(N + M), MEMORY: O(N + M).
    // Handles intersectsConvex for this object.
    // TODO: Implement this function.
    bool intersectsConvex(const Polygon& Other) const {}

    // ALGORITHM: Convex decomposition. TIME: O(N^2) target for simple polygons,
    // MEMORY: O(N) target.
    // Splits a concave polygon into convex pieces.
    // ALGORITHM: Convex decomposition. Target TIME: O(N^2), MEMORY: O(N).
    // TODO: Implement this function.
    std::vector<Polygon> decomposeConvex() const {}

    // Returns the polygon after a transform.
    // TODO: Implement this function.
    Polygon transformed(const Transform& Transform) const {}
};
