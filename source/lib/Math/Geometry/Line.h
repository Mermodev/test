#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "Vector2.h"

/**
 * @brief Infinite line, fields `origin`, `direction`.
 */
struct Line{
  // --- Data ---
  Point origin;
  Vector2 direction;

  // --- Constructors ---
  /**
   * @brief Constructs a default Line.
   */
  Line() : direction(1, 0) {}
  /**
   * @brief Line (builds the line).
   *
   * @param A First point or value.
   * @param B Second point or value.
   */
  Line(Point A, Point B) : origin(A), direction(B - A) {}
  /**
   * @brief Line (builds the line).
   *
   * @param _origin First point or value.
   * @param _direction Second point or value.
   */
  Line(Point _origin, Vector2 _direction) : origin(_origin), direction(_direction) {}

  // --- Translation ---
  /**
   * @brief Computes `this + Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Line operator+ (const Vector2&Offset) const{
    return Line(origin + Offset, direction);
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Line operator- (const Vector2&Offset) const{
    return Line(origin - Offset, direction);
  }
  /**
   * @brief Computes `this += Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Line& operator+= (const Vector2&Offset){
    origin += Offset;
    return *this;
  }
  /**
   * @brief Computes `this -= Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Line& operator-= (const Vector2&Offset){
    origin -= Offset;
    return *this;
  }

  // --- Rotation ---
  /**
   * @brief Rotate (rotates the line).
   *
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(Double Radians){
    direction.rotate(Radians);
  }
  /**
   * @brief Rotate (rotates the line).
   *
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Degree&Angle){
    direction.rotate(Angle);
  }
  /**
   * @brief Rotate (rotates the line).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(const Point&Pivot, Double Radians){
    origin.rotate(Pivot, Radians);
    direction.rotate(Radians);
  }
  /**
   * @brief Rotate (rotates the line).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Point&Pivot, const Degree&Angle){
    rotate(Pivot, Angle.radians);
  }

  // --- Properties ---
  /**
   * @brief Tests that the direction is not zero.
   *
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool isValid() const{
    return direction.lengthSquared() > GeometryEpsilon * GeometryEpsilon;
  }
  /**
   * @brief .
   *
   * @param Time Interpolation parameter, usually in [0, 1].
   * @return A value of type `Point`.
   */
  Point at(Double Time) const{
    return origin + direction * Time;
  }
  /**
   * @brief Returns the unit normal.
   *
   * @return The unit normal.
   */
  Vector2 normal() const{
    return direction.perpendicular().normalized();
  }
  /**
   * @brief Returns the direction angle.
   *
   * @return The direction angle.
   */
  Double angle() const{
    return direction.angle();
  }
  /**
   * @brief Returns the Time of the closest point.
   *
   * @param P The point to test.
   * @return The Time of the closest point.
   */
  Double parameterOf(const Point&P) const{
    Double Denominator = direction.lengthSquared();
    if(Denominator == 0){
      LogError("Line.h", "Line::parameterOf", "The line has a zero-length direction.", {MakeVar("direction.x", direction.x), MakeVar("direction.y", direction.y)});
      return 0;
    }
    return (P - origin).dot(direction) / Denominator;
  }
  /**
   * @brief Returns the closest point on the line.
   *
   * @param P The point to test.
   * @return The closest point on the line.
   */
  Point closestPoint(const Point&P) const{
    return at(parameterOf(P));
  }
  /**
   * @brief Returns the distance, positive on the left.
   *
   * @param P The point to test.
   * @return The distance, positive on the left.
   */
  Double signedDistance(const Point&P) const{
    Double Length = direction.length();
    if(Length == 0){
      LogError("Line.h", "Line::signedDistance", "The line has a zero-length direction.", {MakeVar("direction.x", direction.x), MakeVar("direction.y", direction.y)});
      return 0;
    }
    return direction.cross(P - origin) / Length;
  }
  /**
   * @brief Returns the distance to the line.
   *
   * @param P The point to test.
   * @return The distance to the line.
   */
  Double distance(const Point&P) const{
    return Abs(signedDistance(P));
  }
  /**
   * @brief Tests if P is on the line.
   *
   * @param P The point to test.
   * @param Tol Tolerance used for the comparison.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool contains(const Point&P, Double Tol = GeometryEpsilon) const{
    return distance(P) <= Tol;
  }
  /**
   * @brief Tests parallelism.
   *
   * @param Other The other object.
   * @param Tol Tolerance used for the comparison.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool isParallel(const Line&Other, Double Tol = GeometryEpsilon) const{
    return Abs(direction.cross(Other.direction)) <= Tol * direction.length() * Other.direction.length();
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Line&Other) const{
    Double LenA = direction.lengthSquared();
    Double LenB = Other.direction.lengthSquared();
    Double Cross = direction.cross(Other.direction);
    if(Cross * Cross > GeometryEpsilon * GeometryEpsilon * LenA * LenB) return false;
    Double Off = (Other.origin - origin).cross(direction);
    return Off * Off <= GeometryEpsilon * GeometryEpsilon * LenA;
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Line&Other) const{
    return !(*this == Other);
  }
};

// --- Free functions ---
/**
 * @brief Returns the shape rotated around its origin (for Segment: around `a`).
 *
 * @param Input First argument.
 * @param Radians Angle (radians, or a `Degree`).
 * @return The shape rotated around its origin (for Segment: around `a`).
 */
inline Line Rotate(Line Input, Double Radians){
  Input.rotate(Radians);
  return Input;
}

/**
 * @brief Returns the shape rotated around its origin (for Segment: around `a`).
 *
 * @param Input First argument.
 * @param Angle Angle (radians, or a `Degree`).
 * @return The shape rotated around its origin (for Segment: around `a`).
 */
inline Line Rotate(Line Input, const Degree&Angle){
  Input.rotate(Angle);
  return Input;
}

/**
 * @brief Returns the shape rotated around Origin.
 *
 * @param Input First argument.
 * @param Origin Origin point.
 * @param Radians Angle (radians, or a `Degree`).
 * @return The shape rotated around Origin.
 */
inline Line RotateOrigin(Line Input, const Point&Origin, Double Radians){
  Input.rotate(Origin, Radians);
  return Input;
}

/**
 * @brief Returns the shape rotated around Origin.
 *
 * @param Input First argument.
 * @param Origin Origin point.
 * @param Angle Angle (radians, or a `Degree`).
 * @return The shape rotated around Origin.
 */
inline Line RotateOrigin(Line Input, const Point&Origin, const Degree&Angle){
  Input.rotate(Origin, Angle);
  return Input;
}
