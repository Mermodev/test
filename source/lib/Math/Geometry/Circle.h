#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"
#include "Orientation.h"

/**
 * @brief Fields `center`, `radius`.
 */
struct Circle{
  // --- Data ---
  Point center;
  Double radius;

  // --- Constructors ---
  /**
   * @brief Constructs a default Circle.
   */
  Circle() : radius(0) {}
  /**
   * @brief Builds the circle.
   *
   * @param _center Center point.
   * @param _radius Radius.
   */
  Circle(Point _center, Double _radius) : center(_center), radius(_radius){
    if(radius < 0){
      LogError("Circle.h", "Circle(Point, Double)", "Radius must not be negative.", {DEBUG_VAR(_radius)});
      radius = 0;
    }
  }

  /**
   * @brief Returns the circle with AB as diameter.
   *
   * @param A First point or value.
   * @param B Second point or value.
   * @return The circle with AB as diameter.
   */
  static Circle fromDiameter(Point A, Point B){
    return Circle(Midpoint(A, B), A.distance(B) / 2);
  }

  /**
   * @brief Returns the circle through three points.
   *
   * @param A First point or value.
   * @param B Second point or value.
   * @param C Third point or value.
   * @return The circle through three points.
   */
  static Circle circumscribed(Point A, Point B, Point C){
    Double D = 2 * (A.x * (B.y - C.y) + B.x * (C.y - A.y) + C.x * (A.y - B.y));
    if(Abs(D) <= GeometryEpsilon){
      LogError("Circle.h", "Circle::circumscribed(Point, Point, Point)", "The points are collinear.", {MakeVar("A.x", A.x), MakeVar("A.y", A.y), MakeVar("B.x", B.x), MakeVar("B.y", B.y), MakeVar("C.x", C.x), MakeVar("C.y", C.y)});
      return Circle();
    }
    Double A2 = A.x * A.x + A.y * A.y;
    Double B2 = B.x * B.x + B.y * B.y;
    Double C2 = C.x * C.x + C.y * C.y;
    Point Center((A2 * (B.y - C.y) + B2 * (C.y - A.y) + C2 * (A.y - B.y)) / D, (A2 * (C.x - B.x) + B2 * (A.x - C.x) + C2 * (B.x - A.x)) / D);
    return Circle(Center, Center.distance(A));
  }

  // --- Properties ---
  /**
   * @brief Returns the diameter.
   *
   * @return The diameter.
   */
  Double diameter() const{
    return 2 * radius;
  }
  /**
   * @brief Returns the area.
   *
   * @return The area.
   */
  Double area() const{
    return Pi * radius * radius;
  }
  /**
   * @brief Returns the circumference.
   *
   * @return The circumference.
   */
  Double circumference() const{
    return 2 * radius * Pi;
  }
  /**
   * @brief Returns the point of the outline at the angle.
   *
   * @param Radians Angle in radians.
   * @return The point of the outline at the angle.
   */
  Point pointAt(Double Radians) const{
    return center + Vector2::fromAngle(Radians) * radius;
  }
  /**
   * @brief Returns the bounding AABB.
   *
   * @return The bounding AABB.
   */
  AABB bounds() const{
    return AABB::fromCenter(center, Vector2(radius, radius));
  }

  // --- Containment ---
  /**
   * @brief Tests if `A` is inside or on the circle.
   *
   * @param A The point to test.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool contains(const Point& A) const{
    return !Greater((A - center).length(), radius, GeometryEpsilon);
  }
  /**
   * @brief Tests if `A` is on the outline.
   *
   * @param A The point to test.
   * @param Tol Tolerance used for the comparison.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool onBoundary(const Point& A, Double Tol = GeometryEpsilon) const{
    return Abs((A - center).length() - radius) <= Tol;
  }

  // --- Closest point ---
  /**
   * @brief Returns the closest point of the outline.
   *
   * @param A The point to test.
   * @return The closest point of the outline.
   */
  Point closestPoint(const Point& A) const{
    Vector2 Offset = A - center;
    if(Offset.length() <= GeometryEpsilon)
      return pointAt(0);
    return center + Offset.scaledTo(radius);
  }
  /**
   * @brief Returns the distance to the disk (0 inside).
   *
   * @param A The point to test.
   * @return The distance to the disk (0 inside).
   */
  Double distance(const Point& A) const{
    return Max(Double(0), (A - center).length() - radius);
  }

  // --- Translation ---
  /**
   * @brief Computes `this + Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Circle operator+ (const Vector2& Offset) const{
    return Circle(center + Offset, radius);
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Circle operator- (const Vector2& Offset) const{
    return Circle(center - Offset, radius);
  }
  /**
   * @brief Computes `this += Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Circle& operator+= (const Vector2& Offset){
    center += Offset;
    return *this;
  }
  /**
   * @brief Computes `this -= Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Circle& operator-= (const Vector2& Offset){
    center -= Offset;
    return *this;
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Circle& Other) const{
    return center.approxEquals(Other.center) && Equal(radius, Other.radius, GeometryEpsilon);
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Circle& Other) const{
    return !(*this == Other);
  }
};
