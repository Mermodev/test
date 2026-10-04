#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"
#include "Segment.h"

struct Rectangle{
  // --- Data ---
  Point center;
  Double width, height;
  Double rotation;

  // --- Constructors ---
  Rectangle() : width(0), height(0), rotation(0) {}
  Rectangle(Point _center, Double _width, Double _height, Double _rotation = 0) : center(_center), width(_width), height(_height), rotation(_rotation){
    if(width < 0 || height < 0){
      LogError("Rectangle.h", "Rectangle(Point, Double, Double, Double)", "Width and height must not be negative.");
      width = Abs(width);
      height = Abs(height);
    }
  }
  Rectangle(Point _center, Double _width, Double _height, const Degree& _rotation) : Rectangle(_center, _width, _height, _rotation.radians) {}

  static Rectangle fromAABB(const AABB& Box){
    return Rectangle(Box.center(), Box.width(), Box.height(), 0);
  }

  // --- Axes and corners ---
  Vector2 axisX() const{
    return Vector2::fromAngle(rotation);
  }
  Vector2 axisY() const{
    return axisX().perpendicular();
  }
  array<Point, 4> corners() const{
    Vector2 X = axisX() * (width / 2);
    Vector2 Y = axisY() * (height / 2);
    return {center - X - Y, center + X - Y, center + X + Y, center - X + Y};
  }
  array<Segment, 4> edges() const{
    array<Point, 4> C = corners();
    return {Segment(C[0], C[1]), Segment(C[1], C[2]), Segment(C[2], C[3]), Segment(C[3], C[0])};
  }

  // --- Properties ---
  Double area() const{
    return width * height;
  }
  Double perimeter() const{
    return 2 * (width + height);
  }
  Double diagonal() const{
    return Hypot(width, height);
  }
  AABB bounds() const{
    array<Point, 4> C = corners();
    return AABB::fromPoints(vector<Point>(C.begin(), C.end()));
  }

  // --- Local coordinates ---
  Point toLocal(const Point& P) const{
    Vector2 Offset = P - center;
    return Point(Offset.dot(axisX()), Offset.dot(axisY()));
  }
  Point fromLocal(const Point& P) const{
    return center + axisX() * P.x + axisY() * P.y;
  }

  // --- Containment ---
  bool contains(const Point& P) const{
    Point Local = toLocal(P);
    return Abs(Local.x) <= width / 2 + GeometryEpsilon && Abs(Local.y) <= height / 2 + GeometryEpsilon;
  }

  // --- Closest point ---
  Point closestPoint(const Point& P) const{
    Point Local = toLocal(P);
    return fromLocal(Point(Clamp(Local.x, -width / 2, width / 2), Clamp(Local.y, -height / 2, height / 2)));
  }
  Double distance(const Point& P) const{
    return closestPoint(P).distance(P);
  }

  // --- Transformation ---
  Rectangle operator+ (const Vector2& Offset) const{
    return Rectangle(center + Offset, width, height, rotation);
  }
  Rectangle operator- (const Vector2& Offset) const{
    return Rectangle(center - Offset, width, height, rotation);
  }
  Rectangle& operator+= (const Vector2& Offset){
    center += Offset;
    return *this;
  }
  Rectangle& operator-= (const Vector2& Offset){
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
  bool operator== (const Rectangle& Other) const{
    return center.approxEquals(Other.center) && Equal(width, Other.width, GeometryEpsilon) && Equal(height, Other.height, GeometryEpsilon) && Equal(rotation, Other.rotation, GeometryEpsilon);
  }
  bool operator!= (const Rectangle& Other) const{
    return !(*this == Other);
  }
};
