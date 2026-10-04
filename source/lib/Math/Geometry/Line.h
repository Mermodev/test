#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "Vector2.h"

struct Line{
  // --- Data ---
  Point origin;
  Vector2 direction;

  // --- Constructors ---
  Line() : direction(1, 0) {}
  Line(Point A, Point B) : origin(A), direction(B - A) {}
  Line(Point _origin, Vector2 _direction) : origin(_origin), direction(_direction) {}

  // --- Translation ---
  Line operator+ (const Vector2&Offset) const{
    return Line(origin + Offset, direction);
  }
  Line operator- (const Vector2&Offset) const{
    return Line(origin - Offset, direction);
  }
  Line& operator+= (const Vector2&Offset){
    origin += Offset;
    return *this;
  }
  Line& operator-= (const Vector2&Offset){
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
  bool isValid() const{
    return direction.lengthSquared() > GeometryEpsilon * GeometryEpsilon;
  }
  Point at(Double Time) const{
    return origin + direction * Time;
  }
  Vector2 normal() const{
    return direction.perpendicular().normalized();
  }
  Double angle() const{
    return direction.angle();
  }
  Double parameterOf(const Point&P) const{
    Double Denominator = direction.lengthSquared();
    if(Denominator == 0){
      LogError("Line.h", "Line::parameterOf", "The line has a zero-length direction.");
      return 0;
    }
    return (P - origin).dot(direction) / Denominator;
  }
  Point closestPoint(const Point&P) const{
    return at(parameterOf(P));
  }
  Double signedDistance(const Point&P) const{
    Double Length = direction.length();
    if(Length == 0){
      LogError("Line.h", "Line::signedDistance", "The line has a zero-length direction.");
      return 0;
    }
    return direction.cross(P - origin) / Length;
  }
  Double distance(const Point&P) const{
    return Abs(signedDistance(P));
  }
  bool contains(const Point&P, Double Tol = GeometryEpsilon) const{
    return distance(P) <= Tol;
  }
  bool isParallel(const Line&Other, Double Tol = GeometryEpsilon) const{
    return Abs(direction.cross(Other.direction)) <= Tol * direction.length() * Other.direction.length();
  }

  // --- Comparison operators ---
  bool operator== (const Line&Other) const{
    Double LenA = direction.lengthSquared();
    Double LenB = Other.direction.lengthSquared();
    Double Cross = direction.cross(Other.direction);
    if(Cross * Cross > GeometryEpsilon * GeometryEpsilon * LenA * LenB) return false;
    Double Off = (Other.origin - origin).cross(direction);
    return Off * Off <= GeometryEpsilon * GeometryEpsilon * LenA;
  }
  bool operator!= (const Line&Other) const{
    return !(*this == Other);
  }
};

// --- Free functions ---
inline Line Rotate(Line Input, Double Radians){
  Input.rotate(Radians);
  return Input;
}

inline Line Rotate(Line Input, const Degree&Angle){
  Input.rotate(Angle);
  return Input;
}

inline Line RotateOrigin(Line Input, const Point&Origin, Double Radians){
  Input.rotate(Origin, Radians);
  return Input;
}

inline Line RotateOrigin(Line Input, const Point&Origin, const Degree&Angle){
  Input.rotate(Origin, Angle);
  return Input;
}
