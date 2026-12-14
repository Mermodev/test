#pragma once
#include "../Core/Core.h"

/**
 * @brief Direction or offset, fields `x`, `y`. Supports `+`, `-`, `*` and `/` by Double, unary `-`, compound assignment and stream operators.
 */
struct Vector2{
  // --- Data ---
  Double x, y;

  // --- Constructors ---
  /**
   * @brief Constructs a default Vector2.
   */
  Vector2() : x(0), y(0) {}
  /**
   * @brief Builds it.
   *
   * @param _x X coordinate or value.
   * @param _y Y coordinate or value.
   */
  Vector2(Double _x, Double _y) : x(_x), y(_y) {}
  /**
   * @brief Constructs a Vector2 from a `pair`.
   *
   * @param _in Input value.
   */
  Vector2(pair<Double, Double> _in) : x(_in.first), y(_in.second) {}

  /**
   * @brief Returns the unit vector at the angle.
   *
   * @param Radians Angle (radians, or a `Degree`).
   * @return The unit vector at the angle.
   */
  static Vector2 fromAngle(Double Radians){
    return Vector2(Cos(Radians), Sin(Radians));
  }

  /**
   * @brief Returns the unit vector at the angle.
   *
   * @param Angle Angle (radians, or a `Degree`).
   * @return The unit vector at the angle.
   */
  static Vector2 fromAngle(const Degree& Angle){
    return fromAngle(Angle.radians);
  }

  // --- Arithmetic operators ---
  /**
   * @brief Computes `this + Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Vector2 operator+ (const Vector2& Other) const{
    return Vector2(x + Other.x, y + Other.y);
  }

  /**
   * @brief Computes `this - Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Vector2 operator- (const Vector2& Other) const{
    return Vector2(x - Other.x, y - Other.y);
  }

  /**
   * @brief Computes `this * Scalar`.
   *
   * @param Scalar Scalar factor.
   * @return The result of the operation.
   */
  Vector2 operator* (Double Scalar) const{
    return Vector2(x * Scalar, y * Scalar);
  }

  /**
   * @brief Computes `this / Scalar`.
   *
   * @param Scalar Scalar factor.
   * @return The result of the operation.
   */
  Vector2 operator/ (Double Scalar) const{
    if(Scalar == 0){
      LogError("Vector2.h", "Vector2::operator/", "Detected division by zero.", {DEBUG_VAR(Scalar)});
      return Vector2();
    }
    return Vector2(x / Scalar, y / Scalar);
  }

  /**
   * @brief Computes `-this`.
   *
   * @return The result of the operation.
   */
  Vector2 operator- () const{
    return Vector2(-x, -y);
  }

  /**
   * @brief Computes `this += Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Vector2& operator+= (const Vector2& Other){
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
  Vector2& operator-= (const Vector2& Other){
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
  Vector2& operator*= (Double Scalar){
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
  Vector2& operator/= (Double Scalar){
    return *this = *this / Scalar;
  }

  /**
   * @brief Overloaded operator `*`.
   *
   * @param Scalar Scalar factor.
   * @param Value Value to process.
   * @return The result of the operation.
   */
  friend Vector2 operator* (Double Scalar, const Vector2& Value){
    return Value * Scalar;
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Vector2& Other) const{
    return x == Other.x && y == Other.y;
  }

  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Vector2& Other) const{
    return x != Other.x || y != Other.y;
  }

  /**
   * @brief Approx equals (compare with tolerance).
   *
   * @param Other The other object.
   * @param Tol Tolerance used for the comparison.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool approxEquals(const Vector2& Other, Double Tol = GeometryEpsilon) const{
    return Equal(x, Other.x, Tol) && Equal(y, Other.y, Tol);
  }

  /**
   * @brief Is zero (compare with tolerance).
   *
   * @param Tol Tolerance used for the comparison.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool isZero(Double Tol = GeometryEpsilon) const{
    return IsZero(x, Tol) && IsZero(y, Tol);
  }

  // --- Length ---
  /**
   * @brief Returns the length squared.
   *
   * @return The length squared.
   */
  Double lengthSquared() const{
    return x * x + y * y;
  }

  /**
   * @brief Returns the length.
   *
   * @return The length.
   */
  Double length() const{
    return Sqrt(x * x + y * y);
  }

  /**
   * @brief Normalizes in place.
   */
  void normalize(){
    Double Length = length();
    if(Length == 0){
      LogError("Vector2.h", "Vector2::normalize", "Cannot normalize a zero-length vector.", {DEBUG_VAR(x), DEBUG_VAR(y)});
      return;
    }
    x /= Length;
    y /= Length;
  }

  /**
   * @brief Returns the unit vector.
   *
   * @return The unit vector.
   */
  Vector2 normalized() const{
    Vector2 Result = *this;
    Result.normalize();
    return Result;
  }

  /**
   * @brief Returns the vector with the given length.
   *
   * @param NewLength New length.
   * @return The vector with the given length.
   */
  Vector2 scaledTo(Double NewLength) const{
    return normalized() * NewLength;
  }

  /**
   * @brief Returns the vector with its length limited.
   *
   * @param MaxLength Largest allowed length.
   * @return The vector with its length limited.
   */
  Vector2 clampedLength(Double MaxLength) const{
    if(MaxLength < 0){
      LogError("Vector2.h", "Vector2::clampedLength", "Maximum length must not be negative.", {DEBUG_VAR(MaxLength)});
      return *this;
    }
    if(lengthSquared() <= MaxLength * MaxLength)
      return *this;
    return scaledTo(MaxLength);
  }

  // --- Products ---
  /**
   * @brief Returns the dot.
   *
   * @param Other The other object.
   * @return The dot.
   */
  Double dot(const Vector2& Other) const{
    return x * Other.x + y * Other.y;
  }

  /**
   * @brief Returns the cross.
   *
   * @param Other The other object.
   * @return The cross.
   */
  Double cross(const Vector2& Other) const{
    return x * Other.y - y * Other.x;
  }

  // --- Distance ---
  /**
   * @brief Returns the distance squared.
   *
   * @param Other The other object.
   * @return The distance squared.
   */
  Double distanceSquared(const Vector2& Other) const{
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
  Double distance(const Vector2& Other) const{
    return Sqrt(distanceSquared(Other));
  }

  // --- Rotation ---
  /**
   * @brief Returns the vector rotated 90 degrees counter clockwise.
   *
   * @return The vector rotated 90 degrees counter clockwise.
   */
  Vector2 perpendicular() const{
    return Vector2(-y, x);
  }

  /**
   * @brief Rotates in place.
   *
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(Double Radians){
    Double C = Cos(Radians);
    Double S = Sin(Radians);
    Double NewX = x * C - y * S;
    Double NewY = x * S + y * C;
    x = NewX;
    y = NewY;
  }

  /**
   * @brief Rotates in place.
   *
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Degree& Angle){
    rotate(Angle.radians);
  }

  /**
   * @brief Returns the rotated vector.
   *
   * @param Radians Angle (radians, or a `Degree`).
   * @return The rotated vector.
   */
  Vector2 rotated(Double Radians) const{
    Vector2 Result = *this;
    Result.rotate(Radians);
    return Result;
  }

  /**
   * @brief Returns the rotated vector.
   *
   * @param Angle Angle (radians, or a `Degree`).
   * @return The rotated vector.
   */
  Vector2 rotated(const Degree& Angle) const{
    return rotated(Angle.radians);
  }

  /**
   * @brief Returns the angle from the x axis.
   *
   * @return The angle from the x axis.
   */
  Double angle() const{
    return Atan2(y, x);
  }

  /**
   * @brief Returns the signed angle to Other.
   *
   * @param Other The other object.
   * @return The signed angle to Other.
   */
  Double angleBetween(const Vector2& Other) const{
    return Atan2(cross(Other), dot(Other));
  }

  // --- Projection ---
  /**
   * @brief Returns the project.
   *
   * @param Onto Vector to project onto.
   * @return The project.
   */
  Vector2 project(const Vector2& Onto) const{
    Double Denominator = Onto.lengthSquared();
    if(Denominator == 0){
      LogError("Vector2.h", "Vector2::project", "Cannot project onto a zero-length vector.", {MakeVar("Onto.x", Onto.x), MakeVar("Onto.y", Onto.y)});
      return Vector2();
    }
    return Onto * (dot(Onto) / Denominator);
  }

  /**
   * @brief Returns the reject.
   *
   * @param From Start value.
   * @return The reject.
   */
  Vector2 reject(const Vector2& From) const{
    return *this - project(From);
  }

  /**
   * @brief Returns the reflect.
   *
   * @param Normal Normal vector.
   * @return The reflect.
   */
  Vector2 reflect(const Vector2& Normal) const{
    Double Denominator = Normal.lengthSquared();
    if(Denominator == 0){
      LogError("Vector2.h", "Vector2::reflect", "Cannot reflect over a zero-length normal.", {MakeVar("Normal.x", Normal.x), MakeVar("Normal.y", Normal.y)});
      return *this;
    }
    return *this - Normal * (2.0 * dot(Normal) / Denominator);
  }

  // --- Input/Output operators ---
  /**
   * @brief Reads the value from the input stream.
   *
   * @param In Input value.
   * @param Value Value to process.
   * @return Reference to this object.
   */
  friend istream& operator>> (istream& In, Vector2& Value){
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
  friend ostream& operator<< (ostream& Out, const Vector2& Value){
    Out << Value.x << " " << Value.y;
    return Out;
  }
};

// --- Free functions ---
/**
 * @brief Returns the unit vector.
 *
 * @param In First argument.
 * @return The unit vector.
 */
inline Vector2 Normalized(Vector2 In){
  In.normalize();
  return In;
}

/**
 * @brief Returns the rotated vector.
 *
 * @param In First argument.
 * @param Radians Angle (radians, or a `Degree`).
 * @return The rotated vector.
 */
inline Vector2 Rotated(Vector2 In, Double Radians){
  In.rotate(Radians);
  return In;
}

/**
 * @brief Returns the rotated vector.
 *
 * @param In First argument.
 * @param Angle Angle (radians, or a `Degree`).
 * @return The rotated vector.
 */
inline Vector2 Rotated(Vector2 In, const Degree& Angle){
  In.rotate(Angle.radians);
  return In;
}

/**
 * @brief Returns the dot product.
 *
 * @param A First point or value.
 * @param B Second point or value.
 * @return The dot product.
 */
inline Double Dot(const Vector2& A, const Vector2& B){
  return A.dot(B);
}

/**
 * @brief Returns the 2D cross product `A.x*B.y - A.y*B.x`.
 *
 * @param A First point or value.
 * @param B Second point or value.
 * @return The 2D cross product `A.x*B.y - A.y*B.x`.
 */
inline Double Cross(const Vector2& A, const Vector2& B){
  return A.cross(B);
}

/**
 * @brief Returns the smaller argument.
 *
 * @param A First argument.
 * @param B Second argument.
 * @return The smaller argument.
 */
inline Vector2 Min(const Vector2& A, const Vector2& B){
  return Vector2(A.x < B.x ? A.x : B.x, A.y < B.y ? A.y : B.y);
}

/**
 * @brief Returns the bigger argument.
 *
 * @param A First argument.
 * @param B Second argument.
 * @return The bigger argument.
 */
inline Vector2 Max(const Vector2& A, const Vector2& B){
  return Vector2(A.x > B.x ? A.x : B.x, A.y > B.y ? A.y : B.y);
}

/**
 * @brief Returns the absolute value.
 *
 * @param In First argument.
 * @return The absolute value.
 */
inline Vector2 Abs(const Vector2& In){
  return Vector2(In.x < 0 ? -In.x : In.x, In.y < 0 ? -In.y : In.y);
}

/**
 * @brief Returns -1, 0 or 1 depending on the sign.
 *
 * @param In First argument.
 * @return -1, 0 or 1 depending on the sign.
 */
inline Vector2 Sign(const Vector2& In){
  Double SignX = In.x > 0 ? 1 : (In.x < 0 ? -1 : 0);
  Double SignY = In.y > 0 ? 1 : (In.y < 0 ? -1 : 0);
  return Vector2(SignX, SignY);
}
