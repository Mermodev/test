#pragma once
#include "../Core/Core.h"
#include "Vector2.h"

/**
 * @brief Position, fields `x`, `y`. `Point + Vector2`, `Point - Vector2` give a Point, `Point - Point` gives a Vector2, `*` and `/` by Double, `<` lexicographic.
 */
struct Point{
  // --- Data ---
  Double x, y;

  // --- Constructors ---
  /**
   * @brief Constructs a default Point.
   */
  Point() : x(0), y(0) {}
  /**
   * @brief Builds a point.
   *
   * @param _x X coordinate or value.
   * @param _y Y coordinate or value.
   */
  Point(Double _x, Double _y) : x(_x), y(_y) {}
  /**
   * @brief Copy constructor of Point.
   *
   * @param Other The other object.
   */
  Point(const Point&Other) : x(Other.x), y(Other.y) {}
  /**
   * @brief Constructs a Point from a `Vector2`.
   *
   * @param Other The other object.
   */
  explicit Point(const Vector2&Other) : x(Other.x), y(Other.y) {}

  /**
   * @brief Assigns the value of the argument to this object.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Point& operator= (const Point&Other){
    x = Other.x;
    y = Other.y;
    return *this;
  }

  // --- Arithmetic operators ---
  /**
   * @brief Computes `this + Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Point operator+ (const Vector2&Other) const{
    return Point(x + Other.x, y + Other.y);
  }
  /**
   * @brief Computes `this - Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Point operator- (const Vector2&Other) const{
    return Point(x - Other.x, y - Other.y);
  }
  /**
   * @brief Computes `this + Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Vector2 operator+ (const Point&Other) const{
    return Vector2(x + Other.x, y + Other.y);
  }
  /**
   * @brief Computes `this - Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Vector2 operator- (const Point&Other) const{
    return Vector2(x - Other.x, y - Other.y);
  }
  /**
   * @brief Computes `this * Scalar`.
   *
   * @param Scalar Scalar factor.
   * @return The result of the operation.
   */
  Point operator* (const Double&Scalar) const{
    return Point(x * Scalar, y * Scalar);
  }
  /**
   * @brief Computes `this / Scalar`.
   *
   * @param Scalar Scalar factor.
   * @return The result of the operation.
   */
  Point operator/ (const Double&Scalar) const{
    if(Scalar == 0){
      LogError("Point.h", "Point::operator/", "Detected division by zero.", {DEBUG_VAR(Scalar)});
      return Point();
    }
    return Point(x / Scalar, y / Scalar);
  }
  /**
   * @brief Computes `-this`.
   *
   * @return The result of the operation.
   */
  Point operator- () const{
    return Point(-x, -y);
  }
  /**
   * @brief Computes `this += Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Point& operator+= (const Vector2&Other){
    x += Other.x;
    y += Other.y;
    return *this;
  }
  /**
   * @brief Computes `this -= Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Point& operator-= (const Vector2&Other){
    x -= Other.x;
    y -= Other.y;
    return *this;
  }
  /**
   * @brief Computes `this *= Scalar` in place.
   *
   * @param Scalar Scalar factor.
   * @return Reference to this object.
   */
  Point& operator*= (const Double&Scalar){
    x *= Scalar;
    y *= Scalar;
    return *this;
  }
  /**
   * @brief Computes `this /= Scalar` in place.
   *
   * @param Scalar Scalar factor.
   * @return Reference to this object.
   */
  Point& operator/= (const Double&Scalar){
    return *this = *this / Scalar;
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Point&Other) const{
    return (x == Other.x && y == Other.y);
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Point&Other) const{
    return (x != Other.x || y != Other.y);
  }
  /**
   * @brief Tests `this < Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator< (const Point&Other) const{
    return (x < Other.x || (x == Other.x && y < Other.y));
  }
  /**
   * @brief Compares with tolerance.
   *
   * @param Other The other object.
   * @param Tol Tolerance used for the comparison.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool approxEquals(const Point&Other, Double Tol = GeometryEpsilon) const{
    return Equal(x, Other.x, Tol) && Equal(y, Other.y, Tol);
  }

  // --- Conversions ---
  /**
   * @brief .
   *
   * @return A value of type `pair<Double, Double>`.
   */
  pair<Double, Double> coordinates() const{
    return make_pair(x, y);
  }
  /**
   * @brief Converts to Vector2.
   *
   * @return A value of type `Vector2`.
   */
  Vector2 toVector() const{
    return Vector2(x, y);
  }

  // --- Distance ---
  /**
   * @brief Returns the distance squared.
   *
   * @param Other The other object.
   * @return The distance squared.
   */
  Double distanceSquared(const Point&Other) const{
    Double Dx = Other.x - x;
    Double Dy = Other.y - y;
    return Dx * Dx + Dy * Dy;
  }
  /**
   * @brief Returns the distance.
   *
   * @param Other The other object.
   * @return The distance.
   */
  Double distance(const Point&Other) const{
    return Sqrt(distanceSquared(Other));
  }

  // --- Rotation ---
  /**
   * @brief Rotates around Pivot.
   *
   * @param Pivot Point to rotate or scale around.
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(const Point&Pivot, Double Radians){
    Vector2 Offset = (*this - Pivot).rotated(Radians);
    *this = Pivot + Offset;
  }
  /**
   * @brief Rotates around Pivot.
   *
   * @param Pivot Point to rotate or scale around.
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Point&Pivot, const Degree&Angle){
    rotate(Pivot, Angle.radians);
  }
  // --- Other functions --- 
  /**
   * @brief Helper function (cross).
   *
   * @param Other The other object.
   * @return A value of type `Double`.
   */
  Double cross(const Point Other){
    return x * Other.y - y * Other.x;
  }
  // --- Input/Output operators ---
  /**
   * @brief Reads the value from the input stream.
   *
   * @param In Input value.
   * @param Value Value to process.
   * @return Reference to this object.
   */
  friend istream& operator>> (istream& In, Point& Value){
    In >> Value.x >> Value.y;
    return In;
  }
  /**
   * @brief Writes the value to the output stream.
   *
   * @param Out Output stream.
   * @param Value Value to process.
   * @return Reference to this object.
   */
  friend ostream& operator<< (ostream& Out, const Point& Value){
    Out << Value.x << " " << Value.y;
    return Out;
  }
};

// --- Free functions ---
/**
 * @brief Returns the point halfway between A and B.
 *
 * @param A First point or value.
 * @param B Second point or value.
 * @return The point halfway between A and B.
 */
inline Point Midpoint(const Point&A, const Point&B){
  return Point((A.x + B.x) / 2, (A.y + B.y) / 2);
}

/**
 * @brief Returns the shape rotated around Origin.
 *
 * @param In First argument.
 * @param Origin Origin point.
 * @param Radians Angle (radians, or a `Degree`).
 * @return The shape rotated around Origin.
 */
inline Point RotateOrigin(Point In, const Point&Origin, Double Radians){
  In.rotate(Origin, Radians);
  return In;
}

/**
 * @brief Returns the shape rotated around Origin.
 *
 * @param In First argument.
 * @param Origin Origin point.
 * @param Angle Angle (radians, or a `Degree`).
 * @return The shape rotated around Origin.
 */
inline Point RotateOrigin(Point In, const Point&Origin, const Degree&Angle){
  In.rotate(Origin, Angle);
  return In;
}

/**
 * @brief Returns the 2D cross product `A.x*B.y - A.y*B.x`.
 *
 * @param A First point or value.
 * @param B Second point or value.
 * @return The 2D cross product `A.x*B.y - A.y*B.x`.
 */
inline Double Cross(Point A, Point B){
  return A.x * B.y - A.y * B.x;
}
