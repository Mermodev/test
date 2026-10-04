#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "Vector2.h"

struct Line{
  Point origin;
  Vector2 direction;
  Line() {}
  Line(Point A, Point B) : origin(A), direction(B - A) {}
  Line(Point _origin, Vector2 _direction) : origin(_origin), direction(_direction) {}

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

  void Rotate(Double Radians){
    direction.rotate(Radians);
  }
  void Rotate(const Degree&Angle){
    direction.rotate(Angle);
  }
  void Rotate(const Point&Pivot, Double Radians){
    origin.Rotate(Pivot, Radians);
    direction.rotate(Radians);
  }
  void Rotate(const Point&Pivot, const Degree&Angle){
    Rotate(Pivot, Angle.Radians);
  }

  bool operator== (const Line&Other) const{
    Double LenA = direction.lengthSquared();
    Double LenB = Other.direction.lengthSquared();
    Double Cross = direction.cross(Other.direction);
    if(Cross * Cross > Epsilon * Epsilon * LenA * LenB) return false;
    Double Off = (Other.origin - origin).cross(direction);
    return Off * Off <= Epsilon * Epsilon * LenA;
  }
  bool operator!= (const Line&Other) const{
    return !(*this == Other);
  }
};

inline Line Rotate(Line Input, Double Radians){
  Input.Rotate(Radians);
  return Input;
}

inline Line Rotate(Line Input, const Degree&Angle){
  Input.Rotate(Angle);
  return Input;
}

inline Line RotateOrigin(Line Input, const Point&Origin, Double Radians){
  Input.Rotate(Origin, Radians);
  return Input;
}

inline Line RotateOrigin(Line Input, const Point&Origin, const Degree&Angle){
  Input.Rotate(Origin, Angle);
  return Input;
}
