#pragma once
#include "Line.h"
#include "Ray.h"

struct Segment{
  // --- Data ---
  Point a, b;

  // --- Constructors ---
  Segment() {}
  Segment(Point _a, Point _b) : a(_a), b(_b) {}

  // --- Properties ---
  Vector2 direction() const{
    return b - a;
  }
  Double length() const{
    return a.distance(b);
  }
  Double lengthSquared() const{
    return a.distanceSquared(b);
  }
  Point center() const{
    return Midpoint(a, b);
  }
  Vector2 normal() const{
    return direction().perpendicular().normalized();
  }
  Point at(Double Time) const{
    return a + direction() * Time;
  }
  Point closestPoint(const Point&P) const{
    Double Denominator = lengthSquared();
    if(Denominator == 0)
      return a;
    Double Time = (P - a).dot(direction()) / Denominator;
    return at(Clamp(Time, Double(0), Double(1)));
  }
  Double distance(const Point&P) const{
    return closestPoint(P).distance(P);
  }
  bool contains(const Point&P, Double Tol = GeometryEpsilon) const{
    return distance(P) <= Tol;
  }

  // --- Conversions ---
  Line toLine() const{
    return Line(a, b);
  }
  Ray toRay() const{
    return Ray(a, b - a);
  }

  // --- Translation ---
  Segment operator+ (const Vector2&Offset) const{
    return Segment(a + Offset, b + Offset);
  }
  Segment operator- (const Vector2&Offset) const{
    return Segment(a - Offset, b - Offset);
  }
  Segment& operator+= (const Vector2&Offset){
    a += Offset;
    b += Offset;
    return *this;
  }
  Segment& operator-= (const Vector2&Offset){
    a -= Offset;
    b -= Offset;
    return *this;
  }

  // --- Rotation ---
  void rotate(const Point&Pivot, Double Radians){
    a.rotate(Pivot, Radians);
    b.rotate(Pivot, Radians);
  }
  void rotate(const Point&Pivot, const Degree&Angle){
    rotate(Pivot, Angle.radians);
  }
  void rotate(Double Radians){
    rotate(a, Radians);
  }
  void rotate(const Degree&Angle){
    rotate(a, Angle.radians);
  }

  // --- Comparison operators ---
  bool operator== (const Segment&Other) const{
    if(a.distance(Other.a) <= GeometryEpsilon && b.distance(Other.b) <= GeometryEpsilon) return true;
    return a.distance(Other.b) <= GeometryEpsilon && b.distance(Other.a) <= GeometryEpsilon;
  }
  bool operator!= (const Segment&Other) const{
    return !(*this == Other);
  }
};

// --- Free functions ---
inline Segment Rotate(Segment Input, Double Radians){
  Input.rotate(Radians);
  return Input;
}

inline Segment Rotate(Segment Input, const Degree&Angle){
  Input.rotate(Angle);
  return Input;
}

inline Segment RotateOrigin(Segment Input, const Point&Origin, Double Radians){
  Input.rotate(Origin, Radians);
  return Input;
}

inline Segment RotateOrigin(Segment Input, const Point&Origin, const Degree&Angle){
  Input.rotate(Origin, Angle);
  return Input;
}
