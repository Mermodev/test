#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "Vector2.h"

/**
 * @brief Axis aligned box with fields `min`, `max`.
 */
struct AABB{
  // --- Data ---
  Point min, max;

  // --- Constructors ---
  /**
   * @brief Constructs a default AABB.
   */
  AABB() {}
  /**
   * @brief Builds the box containing both points.
   *
   * @param A First point or value.
   * @param B Second point or value.
   */
  AABB(Point A, Point B) : min(Min(A.x, B.x), Min(A.y, B.y)), max(Max(A.x, B.x), Max(A.y, B.y)) {}

  /**
   * @brief Builds from center and half size.
   *
   * @param Center Center point.
   * @param HalfSize Half of the width and height.
   * @return A value of type `AABB`.
   */
  static AABB fromCenter(Point Center, Vector2 HalfSize){
    if(HalfSize.x < 0 || HalfSize.y < 0){
      LogError("AABB.h", "AABB::fromCenter(Point, Vector2)", "Half size must not be negative.", {MakeVar("HalfSize.x", HalfSize.x), MakeVar("HalfSize.y", HalfSize.y)});
      return AABB(Center, Center);
    }
    return AABB(Center - HalfSize, Center + HalfSize);
  }

  /**
   * @brief Builds the box around all points.
   *
   * @param Points Input points.
   * @return A value of type `AABB`.
   */
  static AABB fromPoints(const vector<Point>& Points){
    if(Points.empty()){
      LogError("AABB.h", "AABB::fromPoints(vector<Point>)", "Point list cannot be empty.", {MakeVar("Points.size()", Points.size())});
      return AABB();
    }
    AABB Out(Points[0], Points[0]);
    for(const Point& P : Points)
      Out.expandToInclude(P);
    return Out;
  }

  // --- Properties ---
  /**
   * @brief Returns the width.
   *
   * @return The width.
   */
  Double width() const{
    return max.x - min.x;
  }
  /**
   * @brief Returns the height.
   *
   * @return The height.
   */
  Double height() const{
    return max.y - min.y;
  }
  /**
   * @brief Returns the size.
   *
   * @return The size.
   */
  Vector2 size() const{
    return Vector2(width(), height());
  }
  /**
   * @brief Returns the center.
   *
   * @return The center.
   */
  Point center() const{
    return Midpoint(min, max);
  }
  /**
   * @brief Returns the area.
   *
   * @return The area.
   */
  Double area() const{
    return width() * height();
  }
  /**
   * @brief Returns the perimeter.
   *
   * @return The perimeter.
   */
  Double perimeter() const{
    return 2 * (width() + height());
  }
  /**
   * @brief Returns the 4 corners.
   *
   * @return The 4 corners.
   */
  array<Point, 4> corners() const{
    return {min, Point(max.x, min.y), max, Point(min.x, max.y)};
  }

  // --- Containment ---
  /**
   * @brief Contains (tests containment).
   *
   * @param P The point to test.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool contains(const Point& P) const{
    return P.x >= min.x - GeometryEpsilon && P.x <= max.x + GeometryEpsilon && P.y >= min.y - GeometryEpsilon && P.y <= max.y + GeometryEpsilon;
  }
  /**
   * @brief Contains (tests containment).
   *
   * @param Other The point to test.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool contains(const AABB& Other) const{
    return contains(Other.min) && contains(Other.max);
  }
  /**
   * @brief Tests overlap.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool overlaps(const AABB& Other) const{
    return min.x <= Other.max.x + GeometryEpsilon && Other.min.x <= max.x + GeometryEpsilon && min.y <= Other.max.y + GeometryEpsilon && Other.min.y <= max.y + GeometryEpsilon;
  }

  // --- Combining ---
  /**
   * @brief Returns the overlapping box.
   *
   * @param Other The other object.
   * @return The overlapping box.
   */
  AABB intersection(const AABB& Other) const{
    if(!overlaps(Other)){
      LogWarning("AABB.h", "AABB::intersection(AABB)", "The boxes do not overlap.", {MakeVar("min.x", min.x), MakeVar("min.y", min.y), MakeVar("max.x", max.x), MakeVar("max.y", max.y), MakeVar("Other.min.x", Other.min.x), MakeVar("Other.min.y", Other.min.y), MakeVar("Other.max.x", Other.max.x), MakeVar("Other.max.y", Other.max.y)});
      return AABB();
    }
    return AABB(Point(Max(min.x, Other.min.x), Max(min.y, Other.min.y)), Point(Min(max.x, Other.max.x), Min(max.y, Other.max.y)));
  }
  /**
   * @brief Returns the box containing both.
   *
   * @param Other The other object.
   * @return The box containing both.
   */
  AABB merged(const AABB& Other) const{
    return AABB(Point(Min(min.x, Other.min.x), Min(min.y, Other.min.y)), Point(Max(max.x, Other.max.x), Max(max.y, Other.max.y)));
  }
  /**
   * @brief Returns the box grown by Amount on every side.
   *
   * @param Amount Amount to grow by.
   * @return The box grown by Amount on every side.
   */
  AABB expanded(Double Amount) const{
    if(width() + 2 * Amount < 0 || height() + 2 * Amount < 0){
      LogError("AABB.h", "AABB::expanded(Double)", "The box would have a negative size.", {DEBUG_VAR(Amount)});
      return *this;
    }
    return AABB(Point(min.x - Amount, min.y - Amount), Point(max.x + Amount, max.y + Amount));
  }
  /**
   * @brief Grows the box to include P.
   *
   * @param P The point to test.
   */
  void expandToInclude(const Point& P){
    min = Point(Min(min.x, P.x), Min(min.y, P.y));
    max = Point(Max(max.x, P.x), Max(max.y, P.y));
  }

  // --- Closest point ---
  /**
   * @brief Returns the closest point of the box.
   *
   * @param P The point to test.
   * @return The closest point of the box.
   */
  Point closestPoint(const Point& P) const{
    return Point(Clamp(P.x, min.x, max.x), Clamp(P.y, min.y, max.y));
  }
  /**
   * @brief Returns the distance to the box (0 inside).
   *
   * @param P The point to test.
   * @return The distance to the box (0 inside).
   */
  Double distance(const Point& P) const{
    return closestPoint(P).distance(P);
  }

  // --- Translation ---
  /**
   * @brief Computes `this + Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  AABB operator+ (const Vector2& Offset) const{
    return AABB(min + Offset, max + Offset);
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  AABB operator- (const Vector2& Offset) const{
    return AABB(min - Offset, max - Offset);
  }
  /**
   * @brief Computes `this += Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  AABB& operator+= (const Vector2& Offset){
    min += Offset;
    max += Offset;
    return *this;
  }
  /**
   * @brief Computes `this -= Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  AABB& operator-= (const Vector2& Offset){
    min -= Offset;
    max -= Offset;
    return *this;
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const AABB& Other) const{
    return min.approxEquals(Other.min) && max.approxEquals(Other.max);
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const AABB& Other) const{
    return !(*this == Other);
  }
};
