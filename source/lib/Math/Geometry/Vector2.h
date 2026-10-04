#pragma once
#include "../Core/Core.h"

struct Vector2{
  Double x, y;

  Vector2() : x(0), y(0) {}
  Vector2(Double _x, Double _y) : x(_x), y(_y) {}
  Vector2(pair<Double, Double> _in) : x(_in.first), y(_in.second) {}

  Vector2 operator+ (const Vector2& Other) const{
    return Vector2(x + Other.x, y + Other.y);
  }

  Vector2 operator- (const Vector2& Other) const{
    return Vector2(x - Other.x, y - Other.y);
  }

  Vector2 operator* (Double Scalar) const{
    return Vector2(x * Scalar, y * Scalar);
  }

  Vector2 operator/ (Double Scalar) const{
    if(Scalar == 0){
      LogError("Vector2.h", "Vector2::operator/", "Detected division by zero.");
      return Vector2();
    }
    return Vector2(x / Scalar, y / Scalar);
  }

  Vector2 operator- () const{
    return Vector2(-x, -y);
  }

  Vector2& operator+= (const Vector2& Other){
    x += Other.x;
    y += Other.y;
    return *this;
  }

  Vector2& operator-= (const Vector2& Other){
    x -= Other.x;
    y -= Other.y;
    return *this;
  }

  bool operator== (const Vector2& Other) const{
    return x == Other.x && y == Other.y;
  }

  bool operator!= (const Vector2& Other) const{
    return x != Other.x || y != Other.y;
  }

  Double lengthSquared() const{
    return x * x + y * y;
  }

  Double length() const{
    return Sqrt(x * x + y * y);
  }

  void normalize(){
    Double Length = length();
    if(Length == 0){
      LogError("Vector2.h", "Vector2::normalize", "Cannot normalize a zero-length vector.");
      return;
    }
    x /= Length;
    y /= Length;
  }

  Double dot(const Vector2& Other) const{
    return x * Other.x + y * Other.y;
  }

  Double cross(const Vector2& Other) const{
    return x * Other.y - y * Other.x;
  }

  Double distanceSquared(const Vector2& Other) const{
    Double Dx = Other.x - x;
    Double Dy = Other.y - y;
    return Dx * Dx + Dy * Dy;
  }

  Double distance(const Vector2& Other) const{
    return Sqrt(distanceSquared(Other));
  }

  Vector2 perpendicular() const{
    return Vector2(-y, x);
  }

  void rotate(Double Radians){
    Double C = Cos(Radians);
    Double S = Sin(Radians);
    Double NewX = x * C - y * S;
    Double NewY = x * S + y * C;
    x = NewX;
    y = NewY;
  }

  void rotate(const Degree& Angle){
    rotate(Angle.Radians);
  }

  Vector2 rotated(Double Radians) const{
    Vector2 Result = *this;
    Result.rotate(Radians);
    return Result;
  }

  Vector2 rotated(const Degree& Angle) const{
    return rotated(Angle.Radians);
  }

  Double angle() const{
    return Atan2(y, x);
  }

  Double angleBetween(const Vector2& Other) const{
    return Atan2(cross(Other), dot(Other));
  }

  Vector2 project(const Vector2& Onto) const{
    Double Denominator = Onto.lengthSquared();
    if(Denominator == 0){
      LogError("Vector2.h", "Vector2::project", "Cannot project onto a zero-length vector.");
      return Vector2();
    }
    return Onto * (dot(Onto) / Denominator);
  }

  Vector2 reject(const Vector2& From) const{
    return *this - project(From);
  }

  Vector2 reflect(const Vector2& Normal) const{
    Double Denominator = Normal.lengthSquared();
    if(Denominator == 0){
      LogError("Vector2.h", "Vector2::reflect", "Cannot reflect over a zero-length normal.");
      return *this;
    }
    return *this - Normal * (2.0 * dot(Normal) / Denominator);
  }
};

inline Vector2 Normalized(Vector2 In){
  In.normalize();
  return In;
}

inline Vector2 Rotated(Vector2 In, Double Radians){
  In.rotate(Radians);
  return In;
}

inline Vector2 Rotated(Vector2 In, const Degree& Angle){
  In.rotate(Angle.Radians);
  return In;
}

inline Vector2 Min(const Vector2& A, const Vector2& B){
  return Vector2(A.x < B.x ? A.x : B.x, A.y < B.y ? A.y : B.y);
}

inline Vector2 Max(const Vector2& A, const Vector2& B){
  return Vector2(A.x > B.x ? A.x : B.x, A.y > B.y ? A.y : B.y);
}

inline Vector2 Abs(const Vector2& In){
  return Vector2(In.x < 0 ? -In.x : In.x, In.y < 0 ? -In.y : In.y);
}

inline Vector2 Sign(const Vector2& In){
  Double SignX = In.x > 0 ? 1 : (In.x < 0 ? -1 : 0);
  Double SignY = In.y > 0 ? 1 : (In.y < 0 ? -1 : 0);
  return Vector2(SignX, SignY);
}
