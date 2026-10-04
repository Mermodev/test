#pragma once
#include "Line.h"

struct Ray{
  // --- Data ---
  Point origin;
  Vector2 direction;

  // --- Constructors ---
  Ray() : direction(1, 0) {}
  Ray(Point _origin, Vector2 _direction) : origin(_origin), direction(_direction) {}

  // --- Conversions ---
  Line toLine() const{
    return Line(origin, direction);
  }

  // --- Translation ---
  Ray operator+ (const Vector2&Offset) const{
    return Ray(origin + Offset, direction);
  }
  Ray operator- (const Vector2&Offset) const{
    return Ray(origin - Offset, direction);
  }
  Ray& operator+= (const Vector2&Offset){
    origin += Offset;
    return *this;
  }
  Ray& operator-= (const Vector2&Offset){
    origin -= Offset;
    return *this;
  }

  // --- Rotation ---
  void rotate(Double Radians){
    direction.rotate(Radians);
  }
  void rotate(const Degree&Angle){
    direction.rotate(Angle);
  }
  void rotate(const Point&Pivot, Double Radians){
    origin.rotate(Pivot, Radians);
    direction.rotate(Radians);
  }
  void rotate(const Point&Pivot, const Degree&Angle){
    rotate(Pivot, Angle.radians);
  }

  // --- Properties ---
  Point at(Double Time) const{
    return origin + direction * Time;
  }
  Point closestPoint(const Point&P) const{
    Double Time = toLine().parameterOf(P);
    return at(Time < 0 ? Double(0) : Time);
  }
  Double distance(const Point&P) const{
    return closestPoint(P).distance(P);
  }
  bool contains(const Point&P, Double Tol = GeometryEpsilon) const{
    return distance(P) <= Tol;
  }

  // --- Comparison operators ---
  bool operator== (const Ray&Other) const{
    if(origin.distance(Other.origin) > GeometryEpsilon) return false;
    Double Cross = direction.cross(Other.direction);
    if(Cross * Cross > GeometryEpsilon * GeometryEpsilon * direction.lengthSquared() * Other.direction.lengthSquared()) return false;
    return direction.dot(Other.direction) > 0;
  }
  bool operator!= (const Ray&Other) const{
    return !(*this == Other);
  }
};

// --- Free functions ---
inline Ray Rotate(Ray Input, Double Radians){
  Input.rotate(Radians);
  return Input;
}

inline Ray Rotate(Ray Input, const Degree&Angle){
  Input.rotate(Angle);
  return Input;
}

inline Ray RotateOrigin(Ray Input, const Point&Origin, Double Radians){
  Input.rotate(Origin, Radians);
  return Input;
}

inline Ray RotateOrigin(Ray Input, const Point&Origin, const Degree&Angle){
  Input.rotate(Origin, Angle);
  return Input;
}
