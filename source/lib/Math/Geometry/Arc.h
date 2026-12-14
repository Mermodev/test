#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"
#include "Circle.h"
#include "Segment.h"

/**
 * @brief Part of a circle, fields `center`, `radius`, `startAngle`, `sweep` (positive = counter clockwise).
 */
struct Arc{
  // --- Data (a positive sweep goes counter clockwise) ---
  Point center;
  Double radius;
  Double startAngle;
  Double sweep;

  // --- Constructors ---
  /**
   * @brief Constructs a default Arc.
   */
  Arc() : radius(0), startAngle(0), sweep(0) {}
  /**
   * @brief Builds the arc.
   *
   * @param _center Center point.
   * @param _radius Radius.
   * @param _startAngle Start angle (radians, or a `Degree`).
   * @param _sweep Sweep angle (positive = counter clockwise).
   */
  Arc(Point _center, Double _radius, Double _startAngle, Double _sweep) : center(_center), radius(_radius), startAngle(_startAngle), sweep(_sweep){
    if(radius < 0){
      LogError("Arc.h", "Arc(Point, Double, Double, Double)", "Radius must not be negative.", {DEBUG_VAR(_radius)});
      radius = 0;
    }
    if(Abs(sweep) > TwoPi){
      LogError("Arc.h", "Arc(Point, Double, Double, Double)", "Sweep must not exceed a full turn.", {DEBUG_VAR(_sweep)});
      sweep = Clamp(sweep, -TwoPi, TwoPi);
    }
  }
  /**
   * @brief Builds the arc.
   *
   * @param _center Center point.
   * @param _radius Radius.
   * @param _startAngle Start angle (radians, or a `Degree`).
   * @param _sweep Sweep angle (positive = counter clockwise).
   */
  Arc(Point _center, Double _radius, const Degree& _startAngle, const Degree& _sweep) : Arc(_center, _radius, _startAngle.radians, _sweep.radians) {}

  // The arc starts at A, goes through B and ends at C.
  /**
   * @brief Builds the arc from A through B to C.
   *
   * @param A First point or value.
   * @param B Second point or value.
   * @param C Third point or value.
   * @return A value of type `Arc`.
   */
  static Arc fromThreePoints(Point A, Point B, Point C){
    Circle Round = Circle::circumscribed(A, B, C);
    if(Round.radius <= 0)
      return Arc();
    Double AngleA = (A - Round.center).angle();
    Double AngleB = (B - Round.center).angle();
    Double AngleC = (C - Round.center).angle();
    Double Counter = WrapAngleTwoPi(AngleC - AngleA);
    Double ToB = WrapAngleTwoPi(AngleB - AngleA);
    return Arc(Round.center, Round.radius, AngleA, ToB <= Counter ? Counter : Counter - TwoPi);
  }

  // --- Properties ---
  /**
   * @brief Returns the end angle.
   *
   * @return The end angle.
   */
  Double endAngle() const{
    return startAngle + sweep;
  }
  /**
   * @brief Returns the arc length.
   *
   * @return The arc length.
   */
  Double length() const{
    return Abs(sweep) * radius;
  }
  /**
   * @brief Returns the point at Time in [0, 1] along the arc.
   *
   * @param Time Interpolation parameter, usually in [0, 1].
   * @return The point at Time in [0, 1] along the arc.
   */
  Point pointAt(Double Time) const{
    return center + Vector2::fromAngle(startAngle + sweep * Time) * radius;
  }
  /**
   * @brief Returns the start point.
   *
   * @return The start point.
   */
  Point startPoint() const{
    return pointAt(0);
  }
  /**
   * @brief Returns the end point.
   *
   * @return The end point.
   */
  Point endPoint() const{
    return pointAt(1);
  }
  /**
   * @brief Returns the mid point.
   *
   * @return The mid point.
   */
  Point midPoint() const{
    return pointAt(0.5);
  }
  /**
   * @brief Returns the Segment between the ends.
   *
   * @return The Segment between the ends.
   */
  Segment chord() const{
    return Segment(startPoint(), endPoint());
  }
  /**
   * @brief Returns the full Circle.
   *
   * @return The full Circle.
   */
  Circle circle() const{
    return Circle(center, radius);
  }

  // --- Containment ---
  /**
   * @brief Tests if the angle is inside the sweep.
   *
   * @param Radians Angle in radians.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool containsAngle(Double Radians) const{
    if(Abs(sweep) >= TwoPi - GeometryEpsilon)
      return true;
    Double Offset = sweep >= 0 ? WrapAngleTwoPi(Radians - startAngle) : WrapAngleTwoPi(startAngle - Radians);
    return Offset <= Abs(sweep) + GeometryEpsilon || Offset >= TwoPi - GeometryEpsilon;
  }
  /**
   * @brief Tests if P lies on the arc.
   *
   * @param P The point to test.
   * @param Tol Tolerance used for the comparison.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool contains(const Point& P, Double Tol = GeometryEpsilon) const{
    Vector2 Offset = P - center;
    if(Abs(Offset.length() - radius) > Tol)
      return false;
    return containsAngle(Offset.angle());
  }

  // --- Closest point ---
  /**
   * @brief Returns the closest point on the arc.
   *
   * @param P The point to test.
   * @return The closest point on the arc.
   */
  Point closestPoint(const Point& P) const{
    Vector2 Offset = P - center;
    if(Offset.length() <= GeometryEpsilon)
      return startPoint();
    if(containsAngle(Offset.angle()))
      return center + Offset.scaledTo(radius);
    Point First = startPoint(), Second = endPoint();
    return First.distanceSquared(P) <= Second.distanceSquared(P) ? First : Second;
  }
  /**
   * @brief Returns the distance to the arc.
   *
   * @param P The point to test.
   * @return The distance to the arc.
   */
  Double distance(const Point& P) const{
    return closestPoint(P).distance(P);
  }

  // --- Bounds ---
  /**
   * @brief Returns the bounding AABB.
   *
   * @return The bounding AABB.
   */
  AABB bounds() const{
    AABB Out(startPoint(), endPoint());
    for(int i = 0; i < 4; i++){
      Double Angle = HalfPi * i;
      if(containsAngle(Angle))
        Out.expandToInclude(center + Vector2::fromAngle(Angle) * radius);
    }
    return Out;
  }

  // --- Transformation ---
  /**
   * @brief Computes `this + Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Arc operator+ (const Vector2& Offset) const{
    return Arc(center + Offset, radius, startAngle, sweep);
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Arc operator- (const Vector2& Offset) const{
    return Arc(center - Offset, radius, startAngle, sweep);
  }
  /**
   * @brief Rotate (rotates the arc).
   *
   * @param Radians Angle in radians.
   */
  void rotate(Double Radians){
    startAngle += Radians;
  }
  /**
   * @brief Rotate (rotates the arc).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Radians Angle in radians.
   */
  void rotate(const Point& Pivot, Double Radians){
    center.rotate(Pivot, Radians);
    startAngle += Radians;
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Arc& Other) const{
    return center.approxEquals(Other.center) && Equal(radius, Other.radius, GeometryEpsilon) && Equal(startAngle, Other.startAngle, GeometryEpsilon) && Equal(sweep, Other.sweep, GeometryEpsilon);
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Arc& Other) const{
    return !(*this == Other);
  }
};
