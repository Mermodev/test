#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"
#include "Circle.h"
#include "Segment.h"

struct Arc{
  // --- Data (a positive sweep goes counter clockwise) ---
  Point center;
  Double radius;
  Double startAngle;
  Double sweep;

  // --- Constructors ---
  Arc() : radius(0), startAngle(0), sweep(0) {}
  Arc(Point _center, Double _radius, Double _startAngle, Double _sweep) : center(_center), radius(_radius), startAngle(_startAngle), sweep(_sweep){
    if(radius < 0){
      LogError("Arc.h", "Arc(Point, Double, Double, Double)", "Radius must not be negative.");
      radius = 0;
    }
    if(Abs(sweep) > TwoPi){
      LogError("Arc.h", "Arc(Point, Double, Double, Double)", "Sweep must not exceed a full turn.");
      sweep = Clamp(sweep, -TwoPi, TwoPi);
    }
  }
  Arc(Point _center, Double _radius, const Degree& _startAngle, const Degree& _sweep) : Arc(_center, _radius, _startAngle.radians, _sweep.radians) {}

  // The arc starts at A, goes through B and ends at C.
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
  Double endAngle() const{
    return startAngle + sweep;
  }
  Double length() const{
    return Abs(sweep) * radius;
  }
  Point pointAt(Double Time) const{
    return center + Vector2::fromAngle(startAngle + sweep * Time) * radius;
  }
  Point startPoint() const{
    return pointAt(0);
  }
  Point endPoint() const{
    return pointAt(1);
  }
  Point midPoint() const{
    return pointAt(0.5);
  }
  Segment chord() const{
    return Segment(startPoint(), endPoint());
  }
  Circle circle() const{
    return Circle(center, radius);
  }

  // --- Containment ---
  bool containsAngle(Double Radians) const{
    if(Abs(sweep) >= TwoPi - GeometryEpsilon)
      return true;
    Double Offset = sweep >= 0 ? WrapAngleTwoPi(Radians - startAngle) : WrapAngleTwoPi(startAngle - Radians);
    return Offset <= Abs(sweep) + GeometryEpsilon || Offset >= TwoPi - GeometryEpsilon;
  }
  bool contains(const Point& P, Double Tol = GeometryEpsilon) const{
    Vector2 Offset = P - center;
    if(Abs(Offset.length() - radius) > Tol)
      return false;
    return containsAngle(Offset.angle());
  }

  // --- Closest point ---
  Point closestPoint(const Point& P) const{
    Vector2 Offset = P - center;
    if(Offset.length() <= GeometryEpsilon)
      return startPoint();
    if(containsAngle(Offset.angle()))
      return center + Offset.scaledTo(radius);
    Point First = startPoint(), Second = endPoint();
    return First.distanceSquared(P) <= Second.distanceSquared(P) ? First : Second;
  }
  Double distance(const Point& P) const{
    return closestPoint(P).distance(P);
  }

  // --- Bounds ---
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
  Arc operator+ (const Vector2& Offset) const{
    return Arc(center + Offset, radius, startAngle, sweep);
  }
  Arc operator- (const Vector2& Offset) const{
    return Arc(center - Offset, radius, startAngle, sweep);
  }
  void rotate(Double Radians){
    startAngle += Radians;
  }
  void rotate(const Point& Pivot, Double Radians){
    center.rotate(Pivot, Radians);
    startAngle += Radians;
  }

  // --- Comparison operators ---
  bool operator== (const Arc& Other) const{
    return center.approxEquals(Other.center) && Equal(radius, Other.radius, GeometryEpsilon) && Equal(startAngle, Other.startAngle, GeometryEpsilon) && Equal(sweep, Other.sweep, GeometryEpsilon);
  }
  bool operator!= (const Arc& Other) const{
    return !(*this == Other);
  }
};
