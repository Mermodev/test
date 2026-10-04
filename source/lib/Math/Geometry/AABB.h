#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "Vector2.h"

struct AABB{
  // --- Data ---
  Point min, max;

  // --- Constructors ---
  AABB() {}
  AABB(Point A, Point B) : min(Min(A.x, B.x), Min(A.y, B.y)), max(Max(A.x, B.x), Max(A.y, B.y)) {}

  static AABB fromCenter(Point Center, Vector2 HalfSize){
    if(HalfSize.x < 0 || HalfSize.y < 0){
      LogError("AABB.h", "AABB::fromCenter(Point, Vector2)", "Half size must not be negative.");
      return AABB(Center, Center);
    }
    return AABB(Center - HalfSize, Center + HalfSize);
  }

  static AABB fromPoints(const vector<Point>& Points){
    if(Points.empty()){
      LogError("AABB.h", "AABB::fromPoints(vector<Point>)", "Point list cannot be empty.");
      return AABB();
    }
    AABB Out(Points[0], Points[0]);
    for(const Point& P : Points)
      Out.expandToInclude(P);
    return Out;
  }

  // --- Properties ---
  Double width() const{
    return max.x - min.x;
  }
  Double height() const{
    return max.y - min.y;
  }
  Vector2 size() const{
    return Vector2(width(), height());
  }
  Point center() const{
    return Midpoint(min, max);
  }
  Double area() const{
    return width() * height();
  }
  Double perimeter() const{
    return 2 * (width() + height());
  }
  array<Point, 4> corners() const{
    return {min, Point(max.x, min.y), max, Point(min.x, max.y)};
  }

  // --- Containment ---
  bool contains(const Point& P) const{
    return P.x >= min.x - GeometryEpsilon && P.x <= max.x + GeometryEpsilon && P.y >= min.y - GeometryEpsilon && P.y <= max.y + GeometryEpsilon;
  }
  bool contains(const AABB& Other) const{
    return contains(Other.min) && contains(Other.max);
  }
  bool overlaps(const AABB& Other) const{
    return min.x <= Other.max.x + GeometryEpsilon && Other.min.x <= max.x + GeometryEpsilon && min.y <= Other.max.y + GeometryEpsilon && Other.min.y <= max.y + GeometryEpsilon;
  }

  // --- Combining ---
  AABB intersection(const AABB& Other) const{
    if(!overlaps(Other)){
      LogError("AABB.h", "AABB::intersection(AABB)", "The boxes do not overlap.");
      return AABB();
    }
    return AABB(Point(Max(min.x, Other.min.x), Max(min.y, Other.min.y)), Point(Min(max.x, Other.max.x), Min(max.y, Other.max.y)));
  }
  AABB merged(const AABB& Other) const{
    return AABB(Point(Min(min.x, Other.min.x), Min(min.y, Other.min.y)), Point(Max(max.x, Other.max.x), Max(max.y, Other.max.y)));
  }
  AABB expanded(Double Amount) const{
    if(width() + 2 * Amount < 0 || height() + 2 * Amount < 0){
      LogError("AABB.h", "AABB::expanded(Double)", "The box would have a negative size.");
      return *this;
    }
    return AABB(Point(min.x - Amount, min.y - Amount), Point(max.x + Amount, max.y + Amount));
  }
  void expandToInclude(const Point& P){
    min = Point(Min(min.x, P.x), Min(min.y, P.y));
    max = Point(Max(max.x, P.x), Max(max.y, P.y));
  }

  // --- Closest point ---
  Point closestPoint(const Point& P) const{
    return Point(Clamp(P.x, min.x, max.x), Clamp(P.y, min.y, max.y));
  }
  Double distance(const Point& P) const{
    return closestPoint(P).distance(P);
  }

  // --- Translation ---
  AABB operator+ (const Vector2& Offset) const{
    return AABB(min + Offset, max + Offset);
  }
  AABB operator- (const Vector2& Offset) const{
    return AABB(min - Offset, max - Offset);
  }
  AABB& operator+= (const Vector2& Offset){
    min += Offset;
    max += Offset;
    return *this;
  }
  AABB& operator-= (const Vector2& Offset){
    min -= Offset;
    max -= Offset;
    return *this;
  }

  // --- Comparison operators ---
  bool operator== (const AABB& Other) const{
    return min.approxEquals(Other.min) && max.approxEquals(Other.max);
  }
  bool operator!= (const AABB& Other) const{
    return !(*this == Other);
  }
};
