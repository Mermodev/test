#pragma once
#include "../Core/Core.h"
#include "Vector2.h"

struct Point{
  // --- Data ---
  Double x, y;

  // --- Constructors ---
  Point() : x(0), y(0) {}
  Point(Double _x, Double _y) : x(_x), y(_y) {}
  Point(const Point&Other) : x(Other.x), y(Other.y) {}
  explicit Point(const Vector2&Other) : x(Other.x), y(Other.y) {}

  Point& operator= (const Point&Other){
    x = Other.x;
    y = Other.y;
    return *this;
  }

  // --- Arithmetic operators ---
  Point operator+ (const Vector2&Other) const{
    return Point(x + Other.x, y + Other.y);
  }
  Point operator- (const Vector2&Other) const{
    return Point(x - Other.x, y - Other.y);
  }
  Vector2 operator+ (const Point&Other) const{
    return Vector2(x + Other.x, y + Other.y);
  }
  Vector2 operator- (const Point&Other) const{
    return Vector2(x - Other.x, y - Other.y);
  }
  Point operator* (const Double&Scalar) const{
    return Point(x * Scalar, y * Scalar);
  }
  Point operator/ (const Double&Scalar) const{
    if(Scalar == 0){
      LogError("Point.h", "Point::operator/", "Detected division by zero.");
      return Point();
    }
    return Point(x / Scalar, y / Scalar);
  }
  Point operator- () const{
    return Point(-x, -y);
  }
  Point& operator+= (const Vector2&Other){
    x += Other.x;
    y += Other.y;
    return *this;
  }
  Point& operator-= (const Vector2&Other){
    x -= Other.x;
    y -= Other.y;
    return *this;
  }
  Point& operator*= (const Double&Scalar){
    x *= Scalar;
    y *= Scalar;
    return *this;
  }
  Point& operator/= (const Double&Scalar){
    return *this = *this / Scalar;
  }

  // --- Comparison operators ---
  bool operator== (const Point&Other) const{
    return (x == Other.x && y == Other.y);
  }
  bool operator!= (const Point&Other) const{
    return (x != Other.x || y != Other.y);
  }
  bool operator< (const Point&Other) const{
    return (x < Other.x || (x == Other.x && y < Other.y));
  }
  bool approxEquals(const Point&Other, Double Tol = GeometryEpsilon) const{
    return Equal(x, Other.x, Tol) && Equal(y, Other.y, Tol);
  }

  // --- Conversions ---
  pair<Double, Double> coordinates() const{
    return make_pair(x, y);
  }
  Vector2 toVector() const{
    return Vector2(x, y);
  }

  // --- Distance ---
  Double distanceSquared(const Point&Other) const{
    Double Dx = Other.x - x;
    Double Dy = Other.y - y;
    return Dx * Dx + Dy * Dy;
  }
  Double distance(const Point&Other) const{
    return Sqrt(distanceSquared(Other));
  }

  // --- Rotation ---
  void rotate(const Point&Pivot, Double Radians){
    Vector2 Offset = (*this - Pivot).rotated(Radians);
    *this = Pivot + Offset;
  }
  void rotate(const Point&Pivot, const Degree&Angle){
    rotate(Pivot, Angle.radians);
  }
  // --- Other functions --- 
  Double cross(const Point Other){
    return x * Other.y - y * Other.x;
  }
  // --- Input/Output operators ---
  friend istream& operator>> (istream& In, Point& Value){
    In >> Value.x >> Value.y;
    return In;
  }
  friend ostream& operator<< (ostream& Out, const Point& Value){
    Out << Value.x << " " << Value.y;
    return Out;
  }
};

// --- Free functions ---
inline Point Midpoint(const Point&A, const Point&B){
  return Point((A.x + B.x) / 2, (A.y + B.y) / 2);
}

inline Point RotateOrigin(Point In, const Point&Origin, Double Radians){
  In.rotate(Origin, Radians);
  return In;
}

inline Point RotateOrigin(Point In, const Point&Origin, const Degree&Angle){
  In.rotate(Origin, Angle);
  return In;
}

inline Double Cross(Point A, Point B){
  return A.x * B.y - A.y * B.x;
}
