#pragma once

// ============================================================
// Vector2
// ------------------------------------------------------------
// LIBRARY PURPOSE: The 2D vector type and its basic operations.
// ============================================================


struct Vector2
{
    float X = 0.0f;
    float Y = 0.0f;

    // Returns the length.
    // TODO: Implement this function.
    float length() const {}
    // Returns the squared length.
    // TODO: Implement this function.
    float lengthSquared() const {}
    // Returns a unit-length copy.
    // TODO: Implement this function.
    Vector2 normalized() const {}
    // Returns the dot product.
    // TODO: Implement this function.
    float dot(const Vector2& Other) const {}
    // Returns the 2D cross product.
    // TODO: Implement this function.
    float cross(const Vector2& Other) const {}
    // Returns the distance to another point.
    // TODO: Implement this function.
    float distance(const Vector2& Other) const {}
    // Returns the squared distance.
    // TODO: Implement this function.
    float distanceSquared(const Vector2& Other) const {}
    // Returns the vector angle in degrees.
    // TODO: Implement this function.
    float angle() const {}
    // Returns the angle to another vector.
    // TODO: Implement this function.
    float angleTo(const Vector2& Other) const {}

    // Returns the result of this vector operation.
    // TODO: Implement this function.
    Vector2 operator+(const Vector2& Other) const {}
    // Returns the result of this vector operation.
    // TODO: Implement this function.
    Vector2 operator-(const Vector2& Other) const {}
    // Returns the result of this vector operation.
    // TODO: Implement this function.
    Vector2 operator*(float Scalar) const {}
    // Returns the result of this vector operation.
    // TODO: Implement this function.
    Vector2 operator/(float Scalar) const {}
};
