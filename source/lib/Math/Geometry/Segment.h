#pragma once
#include "Line.h"
#include "Ray.h"

/**
 * @brief Fields `a`, `b`.
 */
struct Segment{
  // --- Data ---
  Point a, b;

  // --- Constructors ---
  /**
   * @brief Constructs a default Segment.
   */
  Segment() {}
  /**
   * @brief Builds it.
   *
   * @param _a First point or value.
   * @param _b Second point or value.
   */
  Segment(Point _a, Point _b) : a(_a), b(_b) {}

  // --- Properties ---
  /**
   * @brief Returns the direction.
   *
   * @return The direction.
   */
  Vector2 direction() const{
    return b - a;
  }
  /**
   * @brief Returns the length.
   *
   * @return The length.
   */
  Double length() const{
    return a.distance(b);
  }
  /**
   * @brief Returns the length squared.
   *
   * @return The length squared.
   */
  Double lengthSquared() const{
    return a.distanceSquared(b);
  }
  /**
   * @brief Returns the center.
   *
   * @return The center.
   */
  Point center() const{
    return Midpoint(a, b);
  }
  /**
   * @brief Returns the normal.
   *
   * @return The normal.
   */
  Vector2 normal() const{
    return direction().perpendicular().normalized();
  }
  /**
   * @brief Returns the point at Time in [0, 1].
   *
   * @param Time Interpolation parameter, usually in [0, 1].
   * @return The point at Time in [0, 1].
   */
  Point at(Double Time) const{
    return a + direction() * Time;
  }
  /**
   * @brief Closest point (test against a point).
   *
   * @param P The point to test.
   * @return A value of type `Point`.
   */
  Point closestPoint(const Point&P) const{
    Double Denominator = lengthSquared();
    if(Denominator == 0){
      LogWarning("Segment.h", "Segment::closestPoint", "The segment has zero length, its start is returned.", {DEBUG_VAR(a.x), DEBUG_VAR(a.y), DEBUG_VAR(P.x), DEBUG_VAR(P.y)});
      return a;
    }
    Double Time = (P - a).dot(direction()) / Denominator;
    return at(Clamp(Time, Double(0), Double(1)));
  }
  /**
   * @brief Distance (test against a point).
   *
   * @param P The point to test.
   * @return A value of type `Double`.
   */
  Double distance(const Point&P) const{
    return closestPoint(P).distance(P);
  }
  /**
   * @brief Contains (test against a point).
   *
   * @param P The point to test.
   * @param Tol Tolerance used for the comparison.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool contains(const Point&P, Double Tol = GeometryEpsilon) const{
    return distance(P) <= Tol;
  }

  // --- Conversions ---
  /**
   * @brief To line (convert it).
   *
   * @return A value of type `Line`.
   */
  Line toLine() const{
    return Line(a, b);
  }
  /**
   * @brief To ray (convert it).
   *
   * @return A value of type `Ray`.
   */
  Ray toRay() const{
    return Ray(a, b - a);
  }

  // --- Translation ---
  /**
   * @brief Computes `this + Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Segment operator+ (const Vector2&Offset) const{
    return Segment(a + Offset, b + Offset);
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Segment operator- (const Vector2&Offset) const{
    return Segment(a - Offset, b - Offset);
  }
  /**
   * @brief Computes `this += Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Segment& operator+= (const Vector2&Offset){
    a += Offset;
    b += Offset;
    return *this;
  }
  /**
   * @brief Computes `this -= Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Segment& operator-= (const Vector2&Offset){
    a -= Offset;
    b -= Offset;
    return *this;
  }

  // --- Rotation ---
  /**
   * @brief Rotate (rotates it).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(const Point&Pivot, Double Radians){
    a.rotate(Pivot, Radians);
    b.rotate(Pivot, Radians);
  }
  /**
   * @brief Rotate (rotates it).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Point&Pivot, const Degree&Angle){
    rotate(Pivot, Angle.radians);
  }
  /**
   * @brief Rotate (rotates it).
   *
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(Double Radians){
    rotate(a, Radians);
  }
  /**
   * @brief Rotate (rotates it).
   *
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Degree&Angle){
    rotate(a, Angle.radians);
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Segment&Other) const{
    if(a.distance(Other.a) <= GeometryEpsilon && b.distance(Other.b) <= GeometryEpsilon) return true;
    return a.distance(Other.b) <= GeometryEpsilon && b.distance(Other.a) <= GeometryEpsilon;
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Segment&Other) const{
    return !(*this == Other);
  }
};

// --- Free functions ---
/**
 * @brief Returns the shape rotated around its origin (for Segment: around `a`).
 *
 * @param Input First argument.
 * @param Radians Angle (radians, or a `Degree`).
 * @return The shape rotated around its origin (for Segment: around `a`).
 */
inline Segment Rotate(Segment Input, Double Radians){
  Input.rotate(Radians);
  return Input;
}

/**
 * @brief Returns the shape rotated around its origin (for Segment: around `a`).
 *
 * @param Input First argument.
 * @param Angle Angle (radians, or a `Degree`).
 * @return The shape rotated around its origin (for Segment: around `a`).
 */
inline Segment Rotate(Segment Input, const Degree&Angle){
  Input.rotate(Angle);
  return Input;
}

/**
 * @brief Returns the shape rotated around Origin.
 *
 * @param Input First argument.
 * @param Origin Origin point.
 * @param Radians Angle (radians, or a `Degree`).
 * @return The shape rotated around Origin.
 */
inline Segment RotateOrigin(Segment Input, const Point&Origin, Double Radians){
  Input.rotate(Origin, Radians);
  return Input;
}

/**
 * @brief Returns the shape rotated around Origin.
 *
 * @param Input First argument.
 * @param Origin Origin point.
 * @param Angle Angle (radians, or a `Degree`).
 * @return The shape rotated around Origin.
 */
inline Segment RotateOrigin(Segment Input, const Point&Origin, const Degree&Angle){
  Input.rotate(Origin, Angle);
  return Input;
}
