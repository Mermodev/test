#pragma once
#include "Line.h"

struct Ray{
  Point origin;
  Vector2 direction;
  Ray() {}
  Ray(Point _origin, Vector2 _direction) : origin(_origin), direction(_direction) {}

  Line ToLine() const{
    return Line(origin, direction);
  }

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

  bool operator== (const Ray&Other) const{
    if(origin.distance(Other.origin) > Epsilon) return false;
    Double Cross = direction.cross(Other.direction);
    if(Cross * Cross > Epsilon * Epsilon * direction.lengthSquared() * Other.direction.lengthSquared()) return false;
    return direction.dot(Other.direction) > 0;
  }
  bool operator!= (const Ray&Other) const{
    return !(*this == Other);
  }
};

inline Ray Rotate(Ray Input, Double Radians){
  Input.Rotate(Radians);
  return Input;
}

inline Ray Rotate(Ray Input, const Degree&Angle){
  Input.Rotate(Angle);
  return Input;
}

inline Ray RotateOrigin(Ray Input, const Point&Origin, Double Radians){
  Input.Rotate(Origin, Radians);
  return Input;
}

inline Ray RotateOrigin(Ray Input, const Point&Origin, const Degree&Angle){
  Input.Rotate(Origin, Angle);
  return Input;
}
