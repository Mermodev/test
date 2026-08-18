#pragma once

// ============================================================
// Geometry
// ------------------------------------------------------------
// LIBRARY PURPOSE: General geometry calculations and polygon operations.
// ============================================================


#include "Vector2.h"
#include "Polygon.h"
#include "Circle.h"
#include "Rectangle.h"

namespace Geometry
{
    // Returns the area of a triangle.
    // TODO: Implement this function.
    float triangleArea(const Vector2& A, const Vector2& B, const Vector2& C) {}

    // ALGORITHM: Shoelace formula. TIME: O(N), MEMORY: O(1).
    // Returns the polygon area.
    // ALGORITHM: Shoelace formula. TIME: O(N), MEMORY: O(1).
    // TODO: Implement this function.
    float polygonArea(const Polygon& Polygon) {}

    // ALGORITHM: Sutherland-Hodgman for convex clipping.
    // TIME: O(N*M), MEMORY: O(N+M).
    // Clips one polygon against another.
    // ALGORITHM: Sutherland-Hodgman polygon clipping. TIME: O(N*M), MEMORY: O(N).
    // TODO: Implement this function.
    Polygon clipPolygon(const Polygon& Subject, const Polygon& Clip) {}

    // ALGORITHM: AABB rejection before exact polygon clipping.
    // TIME: O(1) rejection, O(N*M) worst case exact.
    // Returns the overlapping area.
    // TODO: Implement this function.
    float intersectionArea(const Polygon& A, const Polygon& B) {}

    // Returns the overlapping area.
    // TODO: Implement this function.
    float intersectionArea(const Rectangle& A, const Polygon& B) {}
    // Returns the overlapping area.
    // TODO: Implement this function.
    float intersectionArea(const Circle& A, const Polygon& B) {}

    // Checks whether a point is inside a polygon.
    // ALGORITHM: Ray casting. TIME: O(N), MEMORY: O(1).
    // TODO: Implement this function.
    bool pointInPolygon(const Vector2& Point, const Polygon& Polygon) {}
    // Wraps an angle into the standard range.
    // ALGORITHM: Modular angle normalization. TIME: O(1), MEMORY: O(1).
    // TODO: Implement this function.
    float normalizeAngle(float Degrees) {}
    // Returns the shortest signed angle difference.
    // TODO: Implement this function.
    float shortestAngleDelta(float From, float To) {}
    // Rotates a point around the origin.
    // TODO: Implement this function.
    Vector2 rotate(const Vector2& Point, float Degrees) {}
}
