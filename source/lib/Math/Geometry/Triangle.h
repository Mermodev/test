#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"
#include "Circle.h"
#include "Segment.h"
#include "Orientation.h"

struct Triangle{
  // --- Data ---
  Point a, b, c;

  // --- Constructors ---
  Triangle() {}
  Triangle(Point _a, Point _b, Point _c) : a(_a), b(_b), c(_c) {}

  // --- Measures ---
  Double signedArea() const{
    return (b - a).cross(c - a) / 2;
  }
  Double area() const{
    return Abs(signedArea());
  }
  Double perimeter() const{
    return a.distance(b) + b.distance(c) + c.distance(a);
  }
  bool isDegenerate() const{
    return area() <= GeometryEpsilon;
  }
  bool isCounterClockwise() const{
    return signedArea() > 0;
  }
  array<Segment, 3> edges() const{
    return {Segment(a, b), Segment(b, c), Segment(c, a)};
  }
  AABB bounds() const{
    return AABB::fromPoints({a, b, c});
  }

  // --- Angles ---
  array<Double, 3> angles() const{
    return {(b - a).angleBetween(c - a), (c - b).angleBetween(a - b), (a - c).angleBetween(b - c)};
  }

  // --- Centers ---
  Point centroid() const{
    return Point((a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3);
  }
  Circle circumcircle() const{
    return Circle::circumscribed(a, b, c);
  }
  Point circumcenter() const{
    return circumcircle().center;
  }
  Point incenter() const{
    Double LenA = b.distance(c);
    Double LenB = c.distance(a);
    Double LenC = a.distance(b);
    Double Sum = LenA + LenB + LenC;
    if(Sum <= GeometryEpsilon){
      LogError("Triangle.h", "Triangle::incenter()", "The triangle is degenerate.");
      return a;
    }
    return Point((LenA * a.x + LenB * b.x + LenC * c.x) / Sum, (LenA * a.y + LenB * b.y + LenC * c.y) / Sum);
  }
  Double inradius() const{
    Double Sum = perimeter();
    if(Sum <= GeometryEpsilon){
      LogError("Triangle.h", "Triangle::inradius()", "The triangle is degenerate.");
      return 0;
    }
    return 2 * area() / Sum;
  }
  Circle incircle() const{
    return Circle(incenter(), inradius());
  }
  Point orthocenter() const{
    Point Center = circumcenter();
    return Point(a.x + b.x + c.x - 2 * Center.x, a.y + b.y + c.y - 2 * Center.y);
  }

  // --- Barycentric coordinates and containment ---
  array<Double, 3> barycentric(const Point& P) const{
    Double Total = (b - a).cross(c - a);
    if(Abs(Total) <= GeometryEpsilon * GeometryEpsilon){
      LogError("Triangle.h", "Triangle::barycentric(Point)", "The triangle is degenerate.");
      return {0, 0, 0};
    }
    Double U = (c - b).cross(P - b) / Total;
    Double V = (a - c).cross(P - c) / Total;
    return {U, V, 1 - U - V};
  }
  bool contains(const Point& P) const{
    if(isDegenerate())
      return Segment(a, b).contains(P) || Segment(b, c).contains(P) || Segment(c, a).contains(P);
    Double Tol = GeometryEpsilon;
    Double Cross1 = (b - a).cross(P - a);
    Double Cross2 = (c - b).cross(P - b);
    Double Cross3 = (a - c).cross(P - c);
    bool HasNegative = Cross1 < -Tol || Cross2 < -Tol || Cross3 < -Tol;
    bool HasPositive = Cross1 > Tol || Cross2 > Tol || Cross3 > Tol;
    return !(HasNegative && HasPositive);
  }
  Point closestPoint(const Point& P) const{
    if(contains(P))
      return P;
    Point Best = Segment(a, b).closestPoint(P);
    Point Other = Segment(b, c).closestPoint(P);
    if(Other.distanceSquared(P) < Best.distanceSquared(P))
      Best = Other;
    Other = Segment(c, a).closestPoint(P);
    if(Other.distanceSquared(P) < Best.distanceSquared(P))
      Best = Other;
    return Best;
  }
  Double distance(const Point& P) const{
    return closestPoint(P).distance(P);
  }

  // --- Transformation ---
  Triangle operator+ (const Vector2& Offset) const{
    return Triangle(a + Offset, b + Offset, c + Offset);
  }
  Triangle operator- (const Vector2& Offset) const{
    return Triangle(a - Offset, b - Offset, c - Offset);
  }
  void rotate(const Point& Pivot, Double Radians){
    a.rotate(Pivot, Radians);
    b.rotate(Pivot, Radians);
    c.rotate(Pivot, Radians);
  }
  void rotate(const Point& Pivot, const Degree& Angle){
    rotate(Pivot, Angle.radians);
  }

  // --- Comparison operators ---
  bool operator== (const Triangle& Other) const{
    return a.approxEquals(Other.a) && b.approxEquals(Other.b) && c.approxEquals(Other.c);
  }
  bool operator!= (const Triangle& Other) const{
    return !(*this == Other);
  }
};
