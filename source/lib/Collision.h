#pragma once

// ============================================================
// Collision
// ------------------------------------------------------------
// LIBRARY PURPOSE: Fast collision tests and broad-phase checks.
// ============================================================


#include <vector>
#include "Polygon.h"
#include "Rectangle.h"
#include "Circle.h"

struct CollisionResult
{
    bool Hit = false;
    Vector2 Normal;
    float Depth = 0.0f;
    Vector2 Point;
};

namespace Collision
{
    // ALGORITHM: AABB broad phase. TIME: O(1), MEMORY: O(1).
    // Checks cheap bounding-box overlap.
    // ALGORITHM: Axis-aligned bounding-box test. TIME: O(1), MEMORY: O(1).
    // TODO: Implement this function.
    bool boundingBoxIntersects(const Rectangle& A, const Rectangle& B) {}

    // ALGORITHM: Convex SAT. TIME: O(N+M), MEMORY: O(1) auxiliary.
    // Checks two convex polygons for collision.
    // ALGORITHM: Separating Axis Theorem. TIME: O(N+M), MEMORY: O(1) auxiliary.
    // TODO: Implement this function.
    CollisionResult convexPolygons(const Polygon& A, const Polygon& B) {}

    // ALGORITHM: broad phase then convex decomposition + SAT.
    // TIME: O(N^2 + K^2) depending on decomposition pieces; MEMORY: O(N).
    // Checks two general polygons for collision.
    // TODO: Implement this function.
    CollisionResult polygons(const Polygon& A, const Polygon& B) {}

    // Checks a circle against a polygon.
    // TODO: Implement this function.
    CollisionResult circlePolygon(const Circle& Circle, const Polygon& Polygon) {}
}
