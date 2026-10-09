#pragma once
#include "Line.h"

/**
 * @brief Half line, fields `origin`, `direction`.
 */
struct Ray{
  // --- Data ---
  Point origin;
  Vector2 direction;

  // --- Constructors ---
  /**
   * @brief Constructs a default Ray.
   */
  Ray() : direction(1, 0) {}
  /**
   * @brief Builds the ray.
   *
   * @param _origin Origin point.
   * @param _direction Direction vector.
   */
  Ray(Point _origin, Vector2 _direction) : origin(_origin), direction(_direction) {}

  // --- Conversions ---
  /**
   * @brief Returns the full Line.
   *
   * @return The full Line.
   */
  Line toLine() const{
    return Line(origin, direction);
  }

  // --- Translation ---
  /**
   * @brief Computes `this + Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Ray operator+ (const Vector2&Offset) const{
    return Ray(origin + Offset, direction);
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Ray operator- (const Vector2&Offset) const{
    return Ray(origin - Offset, direction);
  }
  /**
   * @brief Computes `this += Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Ray& operator+= (const Vector2&Offset){
    origin += Offset;
    return *this;
  }
  /**
   * @brief Computes `this -= Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Ray& operator-= (const Vector2&Offset){
    origin -= Offset;
    return *this;
  }

  // --- Rotation ---
  /**
   * @brief Rotate (rotates the ray).
   *
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(Double Radians){
    direction.rotate(Radians);
  }
  /**
   * @brief Rotate (rotates the ray).
   *
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Degree&Angle){
    direction.rotate(Angle);
  }
  /**
   * @brief Rotate (rotates the ray).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(const Point&Pivot, Double Radians){
    origin.rotate(Pivot, Radians);
    direction.rotate(Radians);
  }
  /**
   * @brief Rotate (rotates the ray).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Point&Pivot, const Degree&Angle){
    rotate(Pivot, Angle.radians);
  }

  // --- Properties ---
  /**
   * @brief Returns the point at Time >= 0.
   *
   * @param Time Interpolation parameter, usually in [0, 1].
   * @return The point at Time >= 0.
   */
  Point at(Double Time) const{
    return origin + direction * Time;
  }
  /**
   * @brief Closest point (as for Line but on the half line).
   *
   * @param P The point to test.
   * @return A value of type `Point`.
   */
  Point closestPoint(const Point&P) const{
    Double Time = toLine().parameterOf(P);
    return at(Time < 0 ? Double(0) : Time);
  }
  /**
   * @brief Distance (as for Line but on the half line).
   *
   * @param P The point to test.
   * @return A value of type `Double`.
   */
  Double distance(const Point&P) const{
    return closestPoint(P).distance(P);
  }
  /**
   * @brief Contains (as for Line but on the half line).
   *
   * @param P The point to test.
   * @param Tol Tolerance used for the comparison.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool contains(const Point&P, Double Tol = GeometryEpsilon) const{
    return distance(P) <= Tol;
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Ray&Other) const{
    if(origin.distance(Other.origin) > GeometryEpsilon) return false;
    Double Cross = direction.cross(Other.direction);
    if(Cross * Cross > GeometryEpsilon * GeometryEpsilon * direction.lengthSquared() * Other.direction.lengthSquared()) return false;
    return direction.dot(Other.direction) > 0;
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Ray&Other) const{
    return !(*this == Other);
  }
};

// --- Free functions ---
/**
 * @brief Returns the shape rotated around its origin (for Segment: around `a`).
 *
 * @param Input First argument. Accepted types: Line, Ray, Segment.
 * @param Radians Angle (radians, or a `Degree`).
 * @return The shape rotated around its origin (for Segment: around `a`).
 */
inline Ray Rotate(Ray Input, Double Radians){
  Input.rotate(Radians);
  return Input;
}

/**
 * @brief Returns the shape rotated around its origin (for Segment: around `a`).
 *
 * @param Input First argument. Accepted types: Line, Ray, Segment.
 * @param Angle Angle (radians, or a `Degree`).
 * @return The shape rotated around its origin (for Segment: around `a`).
 */
inline Ray Rotate(Ray Input, const Degree&Angle){
  Input.rotate(Angle);
  return Input;
}

/**
 * @brief Returns the shape rotated around Origin.
 *
 * @param Input First argument. Accepted types: Point, Line, Ray, Segment.
 * @param Origin Origin point.
 * @param Radians Angle (radians, or a `Degree`).
 * @return The shape rotated around Origin.
 */
inline Ray RotateOrigin(Ray Input, const Point&Origin, Double Radians){
  Input.rotate(Origin, Radians);
  return Input;
}

/**
 * @brief Returns the shape rotated around Origin.
 *
 * @param Input First argument. Accepted types: Point, Line, Ray, Segment.
 * @param Origin Origin point.
 * @param Angle Angle (radians, or a `Degree`).
 * @return The shape rotated around Origin.
 */
inline Ray RotateOrigin(Ray Input, const Point&Origin, const Degree&Angle){
  Input.rotate(Origin, Angle);
  return Input;
}
