#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"

struct Ellipse{
  // --- Data ---
  Point center;
  Double radiusX, radiusY;
  Double rotation;

  // --- Constructors ---
  Ellipse() : radiusX(0), radiusY(0), rotation(0) {}
  Ellipse(Point _center, Double _radiusX, Double _radiusY, Double _rotation = 0) : center(_center), radiusX(_radiusX), radiusY(_radiusY), rotation(_rotation){
    if(radiusX < 0 || radiusY < 0){
      LogError("Ellipse.h", "Ellipse(Point, Double, Double, Double)", "Radii must not be negative.");
      radiusX = Abs(radiusX);
      radiusY = Abs(radiusY);
    }
  }
  Ellipse(Point _center, Double _radiusX, Double _radiusY, const Degree& _rotation) : Ellipse(_center, _radiusX, _radiusY, _rotation.radians) {}

  // --- Local coordinates ---
  Vector2 axisX() const{
    return Vector2::fromAngle(rotation);
  }
  Vector2 axisY() const{
    return axisX().perpendicular();
  }
  Point toLocal(const Point& P) const{
    Vector2 Offset = P - center;
    return Point(Offset.dot(axisX()), Offset.dot(axisY()));
  }
  Point fromLocal(const Point& P) const{
    return center + axisX() * P.x + axisY() * P.y;
  }

  // --- Measures ---
  Double area() const{
    return Pi * radiusX * radiusY;
  }
  // Ramanujan approximation.
  Double circumference() const{
    Double Sum = radiusX + radiusY;
    if(Sum == 0)
      return 0;
    Double H = Square((radiusX - radiusY) / Sum);
    return Pi * Sum * (1 + 3 * H / (10 + Sqrt(4 - 3 * H)));
  }
  Double eccentricity() const{
    Double Major = Max(radiusX, radiusY);
    Double Minor = Min(radiusX, radiusY);
    if(Major == 0)
      return 0;
    return Sqrt(1 - Square(Minor / Major));
  }
  pair<Point, Point> foci() const{
    Double Focal = Sqrt(Abs(radiusX * radiusX - radiusY * radiusY));
    Vector2 Axis = radiusX >= radiusY ? axisX() : axisY();
    return make_pair(center - Axis * Focal, center + Axis * Focal);
  }
  Point pointAt(Double Radians) const{
    return fromLocal(Point(radiusX * Cos(Radians), radiusY * Sin(Radians)));
  }
  AABB bounds() const{
    Double C = Cos(rotation), S = Sin(rotation);
    Double HalfWidth = Sqrt(radiusX * radiusX * C * C + radiusY * radiusY * S * S);
    Double HalfHeight = Sqrt(radiusX * radiusX * S * S + radiusY * radiusY * C * C);
    return AABB::fromCenter(center, Vector2(HalfWidth, HalfHeight));
  }

  // --- Containment ---
  bool contains(const Point& P) const{
    if(radiusX <= GeometryEpsilon || radiusY <= GeometryEpsilon){
      LogError("Ellipse.h", "Ellipse::contains(Point)", "The ellipse has a zero radius.");
      return false;
    }
    Point Local = toLocal(P);
    return Square(Local.x / radiusX) + Square(Local.y / radiusY) <= 1 + GeometryEpsilon;
  }

  // --- Closest point (Newton iteration on the angle) ---
  Point closestBoundaryPoint(const Point& P) const{
    Point Local = toLocal(P);
    if(radiusX <= GeometryEpsilon || radiusY <= GeometryEpsilon){
      LogError("Ellipse.h", "Ellipse::closestBoundaryPoint(Point)", "The ellipse has a zero radius.");
      return center;
    }
    Double X = Abs(Local.x), Y = Abs(Local.y);
    Double Angle = Atan2(Y / radiusY, X / radiusX);
    Double Diff = radiusX * radiusX - radiusY * radiusY;
    for(int i = 0; i < 40; i++){
      Double C = Cos(Angle), S = Sin(Angle);
      Double F = Diff * S * C - X * radiusX * S + Y * radiusY * C;
      Double D = Diff * (C * C - S * S) - X * radiusX * C - Y * radiusY * S;
      if(Abs(D) <= 1e-18)
        break;
      Double Step = Clamp(F / D, Double(-0.5), Double(0.5));
      Angle = Clamp(Angle - Step, Double(0), HalfPi);
      if(Abs(Step) <= 1e-14)
        break;
    }
    Double ResultX = radiusX * Cos(Angle) * (Local.x < 0 ? -1 : 1);
    Double ResultY = radiusY * Sin(Angle) * (Local.y < 0 ? -1 : 1);
    return fromLocal(Point(ResultX, ResultY));
  }
  Point closestPoint(const Point& P) const{
    return contains(P) ? P : closestBoundaryPoint(P);
  }
  Double distance(const Point& P) const{
    return closestPoint(P).distance(P);
  }

  // --- Transformation ---
  Ellipse operator+ (const Vector2& Offset) const{
    return Ellipse(center + Offset, radiusX, radiusY, rotation);
  }
  Ellipse operator- (const Vector2& Offset) const{
    return Ellipse(center - Offset, radiusX, radiusY, rotation);
  }
  Ellipse& operator+= (const Vector2& Offset){
    center += Offset;
    return *this;
  }
  Ellipse& operator-= (const Vector2& Offset){
    center -= Offset;
    return *this;
  }
  void rotate(Double Radians){
    rotation += Radians;
  }
  void rotate(const Degree& Angle){
    rotation += Angle.radians;
  }
  void rotate(const Point& Pivot, Double Radians){
    center.rotate(Pivot, Radians);
    rotation += Radians;
  }

  // --- Comparison operators ---
  bool operator== (const Ellipse& Other) const{
    return center.approxEquals(Other.center) && Equal(radiusX, Other.radiusX, GeometryEpsilon) && Equal(radiusY, Other.radiusY, GeometryEpsilon) && Equal(rotation, Other.rotation, GeometryEpsilon);
  }
  bool operator!= (const Ellipse& Other) const{
    return !(*this == Other);
  }
};
