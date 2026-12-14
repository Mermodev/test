#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"
#include "Segment.h"

/**
 * @brief Oriented rectangle, fields `center`, `width`, `height`, `rotation` (radians).
 */
struct Rectangle{
  // --- Data ---
  Point center;
  Double width, height;
  Double rotation;

  // --- Constructors ---
  /**
   * @brief Constructs a default Rectangle.
   */
  Rectangle() : width(0), height(0), rotation(0) {}
  /**
   * @brief Builds it.
   *
   * @param _center Center point.
   * @param _width Width.
   * @param _height Height.
   * @param _rotation Rotation (radians, or a `Degree`).
   */
  Rectangle(Point _center, Double _width, Double _height, Double _rotation = 0) : center(_center), width(_width), height(_height), rotation(_rotation){
    if(width < 0 || height < 0){
      LogError("Rectangle.h", "Rectangle(Point, Double, Double, Double)", "Width and height must not be negative.", {DEBUG_VAR(_width), DEBUG_VAR(_height)});
      width = Abs(width);
      height = Abs(height);
    }
  }
  /**
   * @brief Builds it.
   *
   * @param _center Center point.
   * @param _width Width.
   * @param _height Height.
   * @param _rotation Rotation (radians, or a `Degree`).
   */
  Rectangle(Point _center, Double _width, Double _height, const Degree& _rotation) : Rectangle(_center, _width, _height, _rotation.radians) {}

  /**
   * @brief Converts a box.
   *
   * @param Box Box (`AABB`).
   * @return A value of type `Rectangle`.
   */
  static Rectangle fromAABB(const AABB& Box){
    return Rectangle(Box.center(), Box.width(), Box.height(), 0);
  }

  // --- Axes and corners ---
  /**
   * @brief Returns the axis x.
   *
   * @return The axis x.
   */
  Vector2 axisX() const{
    return Vector2::fromAngle(rotation);
  }
  /**
   * @brief Returns the axis y.
   *
   * @return The axis y.
   */
  Vector2 axisY() const{
    return axisX().perpendicular();
  }
  /**
   * @brief Returns the corners.
   *
   * @return The corners.
   */
  array<Point, 4> corners() const{
    Vector2 X = axisX() * (width / 2);
    Vector2 Y = axisY() * (height / 2);
    return {center - X - Y, center + X - Y, center + X + Y, center - X + Y};
  }
  /**
   * @brief Returns the edges.
   *
   * @return The edges.
   */
  array<Segment, 4> edges() const{
    array<Point, 4> C = corners();
    return {Segment(C[0], C[1]), Segment(C[1], C[2]), Segment(C[2], C[3]), Segment(C[3], C[0])};
  }

  // --- Properties ---
  /**
   * @brief Returns the area.
   *
   * @return The area.
   */
  Double area() const{
    return width * height;
  }
  /**
   * @brief Returns the perimeter.
   *
   * @return The perimeter.
   */
  Double perimeter() const{
    return 2 * (width + height);
  }
  /**
   * @brief Returns the diagonal.
   *
   * @return The diagonal.
   */
  Double diagonal() const{
    return Hypot(width, height);
  }
  /**
   * @brief Returns the bounding AABB.
   *
   * @return The bounding AABB.
   */
  AABB bounds() const{
    array<Point, 4> C = corners();
    return AABB::fromPoints(vector<Point>(C.begin(), C.end()));
  }

  // --- Local coordinates ---
  /**
   * @brief To local (convert between world and rectangle coordinates).
   *
   * @param P The point to test.
   * @return A value of type `Point`.
   */
  Point toLocal(const Point& P) const{
    Vector2 Offset = P - center;
    return Point(Offset.dot(axisX()), Offset.dot(axisY()));
  }
  /**
   * @brief From local (convert between world and rectangle coordinates).
   *
   * @param P The point to test.
   * @return A value of type `Point`.
   */
  Point fromLocal(const Point& P) const{
    return center + axisX() * P.x + axisY() * P.y;
  }

  // --- Containment ---
  /**
   * @brief Contains (work on the filled rectangle).
   *
   * @param P The point to test.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool contains(const Point& P) const{
    Point Local = toLocal(P);
    return Abs(Local.x) <= width / 2 + GeometryEpsilon && Abs(Local.y) <= height / 2 + GeometryEpsilon;
  }

  // --- Closest point ---
  /**
   * @brief Closest point (work on the filled rectangle).
   *
   * @param P The point to test.
   * @return A value of type `Point`.
   */
  Point closestPoint(const Point& P) const{
    Point Local = toLocal(P);
    return fromLocal(Point(Clamp(Local.x, -width / 2, width / 2), Clamp(Local.y, -height / 2, height / 2)));
  }
  /**
   * @brief Distance (work on the filled rectangle).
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
  Rectangle operator+ (const Vector2& Offset) const{
    return Rectangle(center + Offset, width, height, rotation);
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Rectangle operator- (const Vector2& Offset) const{
    return Rectangle(center - Offset, width, height, rotation);
  }
  /**
   * @brief Computes `this += Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Rectangle& operator+= (const Vector2& Offset){
    center += Offset;
    return *this;
  }
  /**
   * @brief Computes `this -= Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Rectangle& operator-= (const Vector2& Offset){
    center -= Offset;
    return *this;
  }
  /**
   * @brief Rotate (rotates it).
   *
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(Double Radians){
    rotation += Radians;
  }
  /**
   * @brief Rotate (rotates it).
   *
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Degree& Angle){
    rotation += Angle.radians;
  }
  /**
   * @brief Rotate (rotates it).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Radians Angle in radians.
   */
  void rotate(const Point& Pivot, Double Radians){
    center.rotate(Pivot, Radians);
    rotation += Radians;
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Rectangle& Other) const{
    return center.approxEquals(Other.center) && Equal(width, Other.width, GeometryEpsilon) && Equal(height, Other.height, GeometryEpsilon) && Equal(rotation, Other.rotation, GeometryEpsilon);
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Rectangle& Other) const{
    return !(*this == Other);
  }
};
