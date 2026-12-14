#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"
#include "Circle.h"
#include "Segment.h"
#include "Orientation.h"

/**
 * @brief Fields `a`, `b`, `c`.
 */
struct Triangle{
  // --- Data ---
  Point a, b, c;

  // --- Constructors ---
  /**
   * @brief Constructs a default Triangle.
   */
  Triangle() {}
  /**
   * @brief Builds it.
   *
   * @param _a First point or value.
   * @param _b Second point or value.
   * @param _c Third point or value.
   */
  Triangle(Point _a, Point _b, Point _c) : a(_a), b(_b), c(_c) {}

  // --- Measures ---
  /**
   * @brief Returns the signed area.
   *
   * @return The signed area.
   */
  Double signedArea() const{
    return (b - a).cross(c - a) / 2;
  }
  /**
   * @brief Returns the area.
   *
   * @return The area.
   */
  Double area() const{
    return Abs(signedArea());
  }
  /**
   * @brief Returns the perimeter.
   *
   * @return The perimeter.
   */
  Double perimeter() const{
    return a.distance(b) + b.distance(c) + c.distance(a);
  }
  /**
   * @brief Is degenerate (classify it).
   *
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool isDegenerate() const{
    return area() <= GeometryEpsilon;
  }
  /**
   * @brief Is counter clockwise (classify it).
   *
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool isCounterClockwise() const{
    return signedArea() > 0;
  }
  /**
   * @brief Returns the 3 segments.
   *
   * @return The 3 segments.
   */
  array<Segment, 3> edges() const{
    return {Segment(a, b), Segment(b, c), Segment(c, a)};
  }
  /**
   * @brief Returns the bounding AABB.
   *
   * @return The bounding AABB.
   */
  AABB bounds() const{
    return AABB::fromPoints({a, b, c});
  }

  // --- Angles ---
  /**
   * @brief Returns the 3 angles.
   *
   * @return The 3 angles.
   */
  array<Double, 3> angles() const{
    return {(b - a).angleBetween(c - a), (c - b).angleBetween(a - b), (a - c).angleBetween(b - c)};
  }

  // --- Centers ---
  /**
   * @brief Returns the centroid.
   *
   * @return The centroid.
   */
  Point centroid() const{
    return Point((a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3);
  }
  /**
   * @brief Returns the circumcircle.
   *
   * @return The circumcircle.
   */
  Circle circumcircle() const{
    return Circle::circumscribed(a, b, c);
  }
  /**
   * @brief Returns the circumcenter.
   *
   * @return The circumcenter.
   */
  Point circumcenter() const{
    return circumcircle().center;
  }
  /**
   * @brief Returns the incenter.
   *
   * @return The incenter.
   */
  Point incenter() const{
    Double LenA = b.distance(c);
    Double LenB = c.distance(a);
    Double LenC = a.distance(b);
    Double Sum = LenA + LenB + LenC;
    if(Sum <= GeometryEpsilon){
      LogError("Triangle.h", "Triangle::incenter()", "The triangle is degenerate.", {MakeVar("a.x", a.x), MakeVar("a.y", a.y), MakeVar("b.x", b.x), MakeVar("b.y", b.y), MakeVar("c.x", c.x), MakeVar("c.y", c.y)});
      return a;
    }
    return Point((LenA * a.x + LenB * b.x + LenC * c.x) / Sum, (LenA * a.y + LenB * b.y + LenC * c.y) / Sum);
  }
  /**
   * @brief Returns the inradius.
   *
   * @return The inradius.
   */
  Double inradius() const{
    Double Sum = perimeter();
    if(Sum <= GeometryEpsilon){
      LogError("Triangle.h", "Triangle::inradius()", "The triangle is degenerate.", {MakeVar("a.x", a.x), MakeVar("a.y", a.y), MakeVar("b.x", b.x), MakeVar("b.y", b.y), MakeVar("c.x", c.x), MakeVar("c.y", c.y)});
      return 0;
    }
    return 2 * area() / Sum;
  }
  /**
   * @brief Returns the incircle.
   *
   * @return The incircle.
   */
  Circle incircle() const{
    return Circle(incenter(), inradius());
  }
  /**
   * @brief Returns the orthocenter.
   *
   * @return The orthocenter.
   */
  Point orthocenter() const{
    Point Center = circumcenter();
    return Point(a.x + b.x + c.x - 2 * Center.x, a.y + b.y + c.y - 2 * Center.y);
  }

  // --- Barycentric coordinates and containment ---
  /**
   * @brief Returns the barycentric coordinates of P.
   *
   * @param P The point to test.
   * @return The barycentric coordinates of P.
   */
  array<Double, 3> barycentric(const Point& P) const{
    Double Total = (b - a).cross(c - a);
    if(Abs(Total) <= GeometryEpsilon * GeometryEpsilon){
      LogError("Triangle.h", "Triangle::barycentric(Point)", "The triangle is degenerate.", {MakeVar("a.x", a.x), MakeVar("a.y", a.y), MakeVar("b.x", b.x), MakeVar("b.y", b.y), MakeVar("c.x", c.x), MakeVar("c.y", c.y)});
      return {0, 0, 0};
    }
    Double U = (c - b).cross(P - b) / Total;
    Double V = (a - c).cross(P - c) / Total;
    return {U, V, 1 - U - V};
  }
  /**
   * @brief Contains (work on the filled triangle).
   *
   * @param P The point to test.
   * @return `true` if the condition holds, otherwise `false`.
   */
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
  /**
   * @brief Closest point (work on the filled triangle).
   *
   * @param P The point to test.
   * @return A value of type `Point`.
   */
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
  /**
   * @brief Distance (work on the filled triangle).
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
  Triangle operator+ (const Vector2& Offset) const{
    return Triangle(a + Offset, b + Offset, c + Offset);
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Triangle operator- (const Vector2& Offset) const{
    return Triangle(a - Offset, b - Offset, c - Offset);
  }
  /**
   * @brief Rotates it.
   *
   * @param Pivot Point to rotate or scale around.
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(const Point& Pivot, Double Radians){
    a.rotate(Pivot, Radians);
    b.rotate(Pivot, Radians);
    c.rotate(Pivot, Radians);
  }
  /**
   * @brief Rotates it.
   *
   * @param Pivot Point to rotate or scale around.
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Point& Pivot, const Degree& Angle){
    rotate(Pivot, Angle.radians);
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Triangle& Other) const{
    return a.approxEquals(Other.a) && b.approxEquals(Other.b) && c.approxEquals(Other.c);
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Triangle& Other) const{
    return !(*this == Other);
  }
};
