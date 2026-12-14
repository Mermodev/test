#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"

/**
 * @brief Fields `center`, `radiusX`, `radiusY`, `rotation` (radians).
 */
struct Ellipse{
  // --- Data ---
  Point center;
  Double radiusX, radiusY;
  Double rotation;

  // --- Constructors ---
  /**
   * @brief Constructs a default Ellipse.
   */
  Ellipse() : radiusX(0), radiusY(0), rotation(0) {}
  /**
   * @brief Builds the ellipse.
   *
   * @param _center Center point.
   * @param _radiusX RadiusX (`Double`).
   * @param _radiusY RadiusY (`Double`).
   * @param _rotation Rotation (radians, or a `Degree`).
   */
  Ellipse(Point _center, Double _radiusX, Double _radiusY, Double _rotation = 0) : center(_center), radiusX(_radiusX), radiusY(_radiusY), rotation(_rotation){
    if(radiusX < 0 || radiusY < 0){
      LogError("Ellipse.h", "Ellipse(Point, Double, Double, Double)", "Radii must not be negative.", {DEBUG_VAR(radiusX), DEBUG_VAR(radiusY)});
      radiusX = Abs(radiusX);
      radiusY = Abs(radiusY);
    }
  }
  /**
   * @brief Builds the ellipse.
   *
   * @param _center Center point.
   * @param _radiusX RadiusX (`Double`).
   * @param _radiusY RadiusY (`Double`).
   * @param _rotation Rotation (radians, or a `Degree`).
   */
  Ellipse(Point _center, Double _radiusX, Double _radiusY, const Degree& _rotation) : Ellipse(_center, _radiusX, _radiusY, _rotation.radians) {}

  // --- Local coordinates ---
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
   * @brief To local (convert between world and ellipse coordinates).
   *
   * @param P The point to test.
   * @return A value of type `Point`.
   */
  Point toLocal(const Point& P) const{
    Vector2 Offset = P - center;
    return Point(Offset.dot(axisX()), Offset.dot(axisY()));
  }
  /**
   * @brief From local (convert between world and ellipse coordinates).
   *
   * @param P The point to test.
   * @return A value of type `Point`.
   */
  Point fromLocal(const Point& P) const{
    return center + axisX() * P.x + axisY() * P.y;
  }

  // --- Measures ---
  /**
   * @brief Returns the area.
   *
   * @return The area.
   */
  Double area() const{
    return Pi * radiusX * radiusY;
  }
  // Ramanujan approximation.
  /**
   * @brief Returns the circumference.
   *
   * @return The circumference.
   */
  Double circumference() const{
    Double Sum = radiusX + radiusY;
    if(Sum == 0)
      return 0;
    Double H = Square((radiusX - radiusY) / Sum);
    return Pi * Sum * (1 + 3 * H / (10 + Sqrt(4 - 3 * H)));
  }
  /**
   * @brief Returns the eccentricity.
   *
   * @return The eccentricity.
   */
  Double eccentricity() const{
    Double Major = Max(radiusX, radiusY);
    Double Minor = Min(radiusX, radiusY);
    if(Major == 0)
      return 0;
    return Sqrt(1 - Square(Minor / Major));
  }
  /**
   * @brief Returns the two foci.
   *
   * @return The two foci.
   */
  pair<Point, Point> foci() const{
    Double Focal = Sqrt(Abs(radiusX * radiusX - radiusY * radiusY));
    Vector2 Axis = radiusX >= radiusY ? axisX() : axisY();
    return make_pair(center - Axis * Focal, center + Axis * Focal);
  }
  /**
   * @brief Returns the outline point at the parameter angle.
   *
   * @param Radians Angle in radians.
   * @return The outline point at the parameter angle.
   */
  Point pointAt(Double Radians) const{
    return fromLocal(Point(radiusX * Cos(Radians), radiusY * Sin(Radians)));
  }
  /**
   * @brief Returns the bounding AABB.
   *
   * @return The bounding AABB.
   */
  AABB bounds() const{
    Double C = Cos(rotation), S = Sin(rotation);
    Double HalfWidth = Sqrt(radiusX * radiusX * C * C + radiusY * radiusY * S * S);
    Double HalfHeight = Sqrt(radiusX * radiusX * S * S + radiusY * radiusY * C * C);
    return AABB::fromCenter(center, Vector2(HalfWidth, HalfHeight));
  }

  // --- Containment ---
  /**
   * @brief Tests if P is inside.
   *
   * @param P The point to test.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool contains(const Point& P) const{
    if(radiusX <= GeometryEpsilon || radiusY <= GeometryEpsilon){
      LogError("Ellipse.h", "Ellipse::contains(Point)", "The ellipse has a zero radius.", {DEBUG_VAR(radiusX), DEBUG_VAR(radiusY), MakeVar("P.x", P.x), MakeVar("P.y", P.y)});
      return false;
    }
    Point Local = toLocal(P);
    return Square(Local.x / radiusX) + Square(Local.y / radiusY) <= 1 + GeometryEpsilon;
  }

  // --- Closest point (Newton iteration on the angle) ---
  /**
   * @brief Returns the closest point of the outline.
   *
   * @param P The point to test.
   * @return The closest point of the outline.
   */
  Point closestBoundaryPoint(const Point& P) const{
    Point Local = toLocal(P);
    if(radiusX <= GeometryEpsilon || radiusY <= GeometryEpsilon){
      LogError("Ellipse.h", "Ellipse::closestBoundaryPoint(Point)", "The ellipse has a zero radius.", {DEBUG_VAR(radiusX), DEBUG_VAR(radiusY), MakeVar("P.x", P.x), MakeVar("P.y", P.y)});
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
  /**
   * @brief Returns the closest point of the filled ellipse.
   *
   * @param P The point to test.
   * @return The closest point of the filled ellipse.
   */
  Point closestPoint(const Point& P) const{
    return contains(P) ? P : closestBoundaryPoint(P);
  }
  /**
   * @brief Returns the distance to the filled ellipse.
   *
   * @param P The point to test.
   * @return The distance to the filled ellipse.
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
  Ellipse operator+ (const Vector2& Offset) const{
    return Ellipse(center + Offset, radiusX, radiusY, rotation);
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Ellipse operator- (const Vector2& Offset) const{
    return Ellipse(center - Offset, radiusX, radiusY, rotation);
  }
  /**
   * @brief Computes `this += Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Ellipse& operator+= (const Vector2& Offset){
    center += Offset;
    return *this;
  }
  /**
   * @brief Computes `this -= Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Ellipse& operator-= (const Vector2& Offset){
    center -= Offset;
    return *this;
  }
  /**
   * @brief Rotate (rotates the ellipse).
   *
   * @param Radians Angle in radians.
   */
  void rotate(Double Radians){
    rotation += Radians;
  }
  /**
   * @brief Rotate (rotates the ellipse).
   *
   * @param Angle Angle in radians.
   */
  void rotate(const Degree& Angle){
    rotation += Angle.radians;
  }
  /**
   * @brief Rotate (rotates the ellipse).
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
  bool operator== (const Ellipse& Other) const{
    return center.approxEquals(Other.center) && Equal(radiusX, Other.radiusX, GeometryEpsilon) && Equal(radiusY, Other.radiusY, GeometryEpsilon) && Equal(rotation, Other.rotation, GeometryEpsilon);
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Ellipse& Other) const{
    return !(*this == Other);
  }
};
