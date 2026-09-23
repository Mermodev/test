#pragma once

// ============================================================
// Vector2
// ------------------------------------------------------------
// LIBRARY PURPOSE: Small 2D vectors used for positions, movement,
//                  velocity and other game-space calculations.
// ============================================================

#include <cmath>

struct Vector2
{
    float X = 0.0f;
    float Y = 0.0f;

    // Returns the vector length.
    float length() const { return std::sqrt(X * X + Y * Y); }
    // Returns the squared vector length.
    float lengthSquared() const { return X * X + Y * Y; }
    // Returns a normalized copy, or zero for a zero vector.
    Vector2 normalized() const
    {
        float Len = length();
        if(Len == 0.0f)
            return {};
        return {X / Len, Y / Len};
    }
    // Returns the dot product.
    float dot(const Vector2& Other) const { return X * Other.X + Y * Other.Y; }
    // Returns the 2D cross product.
    float cross(const Vector2& Other) const { return X * Other.Y - Y * Other.X; }
    // Returns the distance to another point.
    float distance(const Vector2& Other) const { return (*this - Other).length(); }
    // Returns the squared distance to another point.
    float distanceSquared(const Vector2& Other) const { return (*this - Other).lengthSquared(); }
    // Returns the vector angle in degrees.
    float angle() const { return std::atan2(Y, X) * 180.0f / 3.14159265358979323846f; }
    // Returns the angle to another vector in degrees.
    float angleTo(const Vector2& Other) const { return (Other - *this).angle(); }

    // Adds two vectors.
    Vector2 operator+(const Vector2& Other) const { return {X + Other.X, Y + Other.Y}; }
    // Subtracts two vectors.
    Vector2 operator-(const Vector2& Other) const { return {X - Other.X, Y - Other.Y}; }
    // Multiplies a vector by a scalar.
    Vector2 operator*(float Scalar) const { return {X * Scalar, Y * Scalar}; }
    // Divides a vector by a scalar.
    Vector2 operator/(float Scalar) const { return {X / Scalar, Y / Scalar}; }
    // Adds another vector in place.
    Vector2& operator+=(const Vector2& Other) { X += Other.X; Y += Other.Y; return *this; }
    // Subtracts another vector in place.
    Vector2& operator-=(const Vector2& Other) { X -= Other.X; Y -= Other.Y; return *this; }
};
