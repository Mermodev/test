#pragma once
#include "Line.h"
#include "Ray.h"

struct Segment{
  Point A, B;
  Segment() {}
  Segment(Point _A, Point _B) : A(_A), B(_B) {}

  Vector2 Direction() const{
    return B - A;
  }
  Double Length() const{
    return A.distance(B);
  }
  Point Center() const{
    return Midpoint(A, B);
  }
  Line ToLine() const{
    return Line(A, B);
  }
  Ray ToRay() const{
    return Ray(A, B - A);
  }

  Segment operator+ (const Vector2&Offset) const{
    return Segment(A + Offset, B + Offset);
  }
  Segment operator- (const Vector2&Offset) const{
    return Segment(A - Offset, B - Offset);
  }
  Segment& operator+= (const Vector2&Offset){
    A += Offset;
    B += Offset;
    return *this;
  }
  Segment& operator-= (const Vector2&Offset){
    A -= Offset;
    B -= Offset;
    return *this;
  }

  void Rotate(const Point&Pivot, Double Radians){
    A.Rotate(Pivot, Radians);
    B.Rotate(Pivot, Radians);
  }
  void Rotate(const Point&Pivot, const Degree&Angle){
    Rotate(Pivot, Angle.Radians);
  }
  void Rotate(Double Radians){
    Rotate(A, Radians);
  }
  void Rotate(const Degree&Angle){
    Rotate(A, Angle.Radians);
  }

  bool operator== (const Segment&Other) const{
    if(A.distance(Other.A) <= Epsilon && B.distance(Other.B) <= Epsilon) return true;
    return A.distance(Other.B) <= Epsilon && B.distance(Other.A) <= Epsilon;
  }
  bool operator!= (const Segment&Other) const{
    return !(*this == Other);
  }
};

inline Segment Rotate(Segment Input, Double Radians){
  Input.Rotate(Radians);
  return Input;
}

inline Segment Rotate(Segment Input, const Degree&Angle){
  Input.Rotate(Angle);
  return Input;
}

inline Segment RotateOrigin(Segment Input, const Point&Origin, Double Radians){
  Input.Rotate(Origin, Radians);
  return Input;
}

inline Segment RotateOrigin(Segment Input, const Point&Origin, const Degree&Angle){
  Input.Rotate(Origin, Angle);
  return Input;
}
