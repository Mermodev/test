#pragma once
#include "../Core/Core.h"
#include "Arc.h"

/**
 * @brief Pie slice, fields `center`, `radius`, `startAngle`, `sweep`.
 */
struct Sector{
  // --- Data (a positive sweep goes counter clockwise) ---
  Point center;
  Double radius;
  Double startAngle;
  Double sweep;

  // --- Constructors ---
  /**
   * @brief Constructs a default Sector.
   */
  Sector() : radius(0), startAngle(0), sweep(0) {}
  /**
   * @brief Builds it.
   *
   * @param _center Center point.
   * @param _radius Radius.
   * @param _startAngle Start angle (radians, or a `Degree`).
   * @param _sweep Sweep angle (positive = counter clockwise).
   */
  Sector(Point _center, Double _radius, Double _startAngle, Double _sweep) : center(_center), radius(_radius), startAngle(_startAngle), sweep(_sweep){
    if(radius < 0){
      LogError("Sector.h", "Sector(Point, Double, Double, Double)", "Radius must not be negative.", {DEBUG_VAR(_radius)});
      radius = 0;
    }
    if(Abs(sweep) > TwoPi){
      LogError("Sector.h", "Sector(Point, Double, Double, Double)", "Sweep must not exceed a full turn.", {DEBUG_VAR(_sweep)});
      sweep = Clamp(sweep, -TwoPi, TwoPi);
    }
  }
  /**
   * @brief Builds it.
   *
   * @param _center Center point.
   * @param _radius Radius.
   * @param _startAngle Start angle (radians, or a `Degree`).
   * @param _sweep Sweep angle (positive = counter clockwise).
   */
  Sector(Point _center, Double _radius, const Degree& _startAngle, const Degree& _sweep) : Sector(_center, _radius, _startAngle.radians, _sweep.radians) {}

  // --- Conversions ---
  /**
   * @brief Returns the arc.
   *
   * @return The arc.
   */
  Arc arc() const{
    return Arc(center, radius, startAngle, sweep);
  }
  /**
   * @brief Returns the circle.
   *
   * @return The circle.
   */
  Circle circle() const{
    return Circle(center, radius);
  }

  // --- Measures ---
  /**
   * @brief Returns the area.
   *
   * @return The area.
   */
  Double area() const{
    return radius * radius * Abs(sweep) / 2;
  }
  /**
   * @brief Returns the arc length.
   *
   * @return The arc length.
   */
  Double arcLength() const{
    return Abs(sweep) * radius;
  }
  /**
   * @brief Returns the perimeter.
   *
   * @return The perimeter.
   */
  Double perimeter() const{
    return arcLength() + (Abs(sweep) >= TwoPi - GeometryEpsilon ? Double(0) : 2 * radius);
  }
  /**
   * @brief Returns the centroid.
   *
   * @return The centroid.
   */
  Point centroid() const{
    Double Half = Abs(sweep) / 2;
    if(Half <= GeometryEpsilon)
      return center + Vector2::fromAngle(startAngle) * (2 * radius / 3);
    Double Distance = 2 * radius * Sin(Half) / (3 * Half);
    return center + Vector2::fromAngle(startAngle + sweep / 2) * Distance;
  }
  /**
   * @brief Returns the bounding AABB.
   *
   * @return The bounding AABB.
   */
  AABB bounds() const{
    AABB Out = arc().bounds();
    Out.expandToInclude(center);
    return Out;
  }

  // --- Containment ---
  /**
   * @brief Contains (work on the filled sector).
   *
   * @param P The point to test.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool contains(const Point& P) const{
    Vector2 Offset = P - center;
    if(Offset.length() > radius + GeometryEpsilon)
      return false;
    if(Offset.length() <= GeometryEpsilon)
      return true;
    return arc().containsAngle(Offset.angle());
  }

  // --- Closest point ---
  /**
   * @brief Closest point (work on the filled sector).
   *
   * @param P The point to test.
   * @return A value of type `Point`.
   */
  Point closestPoint(const Point& P) const{
    if(contains(P))
      return P;
    Arc Round = arc();
    Point Best = Round.closestPoint(P);
    Point Other = Segment(center, Round.startPoint()).closestPoint(P);
    if(Other.distanceSquared(P) < Best.distanceSquared(P))
      Best = Other;
    Other = Segment(center, Round.endPoint()).closestPoint(P);
    if(Other.distanceSquared(P) < Best.distanceSquared(P))
      Best = Other;
    return Best;
  }
  /**
   * @brief Distance (work on the filled sector).
   *
   * @param P The point to test.
   * @return A value of type `Double`.
   */
  Double distance(const Point& P) const{
    return closestPoint(P).distance(P);
  }

  // --- Transformation ---
  /**
   * @brief Computes `this + Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Sector operator+ (const Vector2& Offset) const{
    return Sector(center + Offset, radius, startAngle, sweep);
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Sector operator- (const Vector2& Offset) const{
    return Sector(center - Offset, radius, startAngle, sweep);
  }
  /**
   * @brief Rotate (rotates it).
   *
   * @param Radians Angle in radians.
   */
  void rotate(Double Radians){
    startAngle += Radians;
  }
  /**
   * @brief Rotate (rotates it).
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
  bool operator== (const Sector& Other) const{
    return center.approxEquals(Other.center) && Equal(radius, Other.radius, GeometryEpsilon) && Equal(startAngle, Other.startAngle, GeometryEpsilon) && Equal(sweep, Other.sweep, GeometryEpsilon);
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Sector& Other) const{
    return !(*this == Other);
  }
};
