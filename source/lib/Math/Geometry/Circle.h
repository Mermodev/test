#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"
#include "Orientation.h"

struct Circle{
  // --- Data ---
  Point center;
  Double radius;

  // --- Constructors ---
  Circle() : radius(0) {}
  Circle(Point _center, Double _radius) : center(_center), radius(_radius){
    if(radius < 0){
      LogError("Circle.h", "Circle(Point, Double)", "Radius must not be negative.");
      radius = 0;
    }
  }

  static Circle fromDiameter(Point A, Point B){
    return Circle(Midpoint(A, B), A.distance(B) / 2);
  }

  static Circle circumscribed(Point A, Point B, Point C){
    Double D = 2 * (A.x * (B.y - C.y) + B.x * (C.y - A.y) + C.x * (A.y - B.y));
    if(Abs(D) <= GeometryEpsilon){
      LogError("Circle.h", "Circle::circumscribed(Point, Point, Point)", "The points are collinear.");
      return Circle();
    }
    Double A2 = A.x * A.x + A.y * A.y;
    Double B2 = B.x * B.x + B.y * B.y;
    Double C2 = C.x * C.x + C.y * C.y;
    Point Center((A2 * (B.y - C.y) + B2 * (C.y - A.y) + C2 * (A.y - B.y)) / D, (A2 * (C.x - B.x) + B2 * (A.x - C.x) + C2 * (B.x - A.x)) / D);
    return Circle(Center, Center.distance(A));
  }

  // --- Properties ---
  Double diameter() const{
    return 2 * radius;
  }
  Double area() const{
    return Pi * radius * radius;
  }
  Double circumference() const{
    return 2 * radius * Pi;
  }
  Point pointAt(Double Radians) const{
    return center + Vector2::fromAngle(Radians) * radius;
  }
  AABB bounds() const{
    return AABB::fromCenter(center, Vector2(radius, radius));
  }

  // --- Containment ---
  bool contains(const Point& A) const{
    return !Greater((A - center).length(), radius, GeometryEpsilon);
  }
  bool onBoundary(const Point& A, Double Tol = GeometryEpsilon) const{
    return Abs((A - center).length() - radius) <= Tol;
  }

  // --- Closest point ---
  Point closestPoint(const Point& A) const{
    Vector2 Offset = A - center;
    if(Offset.length() <= GeometryEpsilon)
      return pointAt(0);
    return center + Offset.scaledTo(radius);
  }
  Double distance(const Point& A) const{
    return Max(Double(0), (A - center).length() - radius);
  }

  // --- Translation ---
  Circle operator+ (const Vector2& Offset) const{
    return Circle(center + Offset, radius);
  }
  Circle operator- (const Vector2& Offset) const{
    return Circle(center - Offset, radius);
  }
  Circle& operator+= (const Vector2& Offset){
    center += Offset;
    return *this;
  }
  Circle& operator-= (const Vector2& Offset){
    center -= Offset;
    return *this;
  }

  // --- Comparison operators ---
  bool operator== (const Circle& Other) const{
    return center.approxEquals(Other.center) && Equal(radius, Other.radius, GeometryEpsilon);
  }
  bool operator!= (const Circle& Other) const{
    return !(*this == Other);
  }
};
