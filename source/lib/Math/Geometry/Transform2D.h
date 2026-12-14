#pragma once
#include "../Core/Core.h"
#include "../Linear/Matrix.h"
#include "Point.h"
#include "Vector2.h"

// Affine transform: x' = a*x + c*y + tx, y' = b*x + d*y + ty
/**
 * @brief Affine transform, fields `a, b, c, d, tx, ty`. `A * B` applies B first.
 */
struct Transform2D{
  // --- Data ---
  Double a, b, c, d, tx, ty;

  // --- Constructors ---
  /**
   * @brief Constructs a default Transform2D.
   */
  Transform2D() : a(1), b(0), c(0), d(1), tx(0), ty(0) {}
  /**
   * @brief Constructs a Transform2D from the given arguments.
   *
   * @param _a First point or value.
   * @param _b Second point or value.
   * @param _c Third point or value.
   * @param _d Fourth point or value.
   * @param _tx The `_tx` argument.
   * @param _ty The `_ty` argument.
   */
  Transform2D(Double _a, Double _b, Double _c, Double _d, Double _tx, Double _ty) : a(_a), b(_b), c(_c), d(_d), tx(_tx), ty(_ty) {}

  /**
   * @brief Returns the identity.
   *
   * @return The identity.
   */
  static Transform2D identity(){
    return Transform2D();
  }
  /**
   * @brief Returns a translation.
   *
   * @param Offset Translation offset.
   * @return A translation.
   */
  static Transform2D translation(const Vector2& Offset){
    return Transform2D(1, 0, 0, 1, Offset.x, Offset.y);
  }
  /**
   * @brief Returns the rotation.
   *
   * @param Radians Angle in radians.
   * @return The rotation.
   */
  static Transform2D rotation(Double Radians){
    Double C = Cos(Radians), S = Sin(Radians);
    return Transform2D(C, S, -S, C, 0, 0);
  }
  /**
   * @brief Returns the rotation.
   *
   * @param Radians Angle in radians.
   * @param Pivot Point to rotate or scale around.
   * @return The rotation.
   */
  static Transform2D rotation(Double Radians, const Point& Pivot){
    return translation(Pivot.toVector()) * rotation(Radians) * translation(-Pivot.toVector());
  }
  /**
   * @brief Returns the scaling.
   *
   * @param ScaleX Scale factor along x.
   * @param ScaleY Scale factor along y.
   * @return The scaling.
   */
  static Transform2D scaling(Double ScaleX, Double ScaleY){
    return Transform2D(ScaleX, 0, 0, ScaleY, 0, 0);
  }
  /**
   * @brief Returns the scaling.
   *
   * @param ScaleX X coordinate or value.
   * @param ScaleY Y coordinate or value.
   * @param Pivot Point to rotate or scale around.
   * @return The scaling.
   */
  static Transform2D scaling(Double ScaleX, Double ScaleY, const Point& Pivot){
    return translation(Pivot.toVector()) * scaling(ScaleX, ScaleY) * translation(-Pivot.toVector());
  }
  /**
   * @brief Returns a shear.
   *
   * @param ShearX Shear along x.
   * @param ShearY Shear along y.
   * @return A shear.
   */
  static Transform2D shear(Double ShearX, Double ShearY){
    return Transform2D(1, ShearY, ShearX, 1, 0, 0);
  }
  /**
   * @brief Reads a 3x3 matrix.
   *
   * @param M M (`Matrix<Double>`).
   * @return A value of type `Transform2D`.
   */
  static Transform2D fromMatrix(const Matrix<Double>& M){
    if(M.height != 3 || M.width != 3){
      LogError("Transform2D.h", "Transform2D::fromMatrix(Matrix)", "The matrix must be 3x3.", {MakeVar("M.height", M.height), MakeVar("M.width", M.width)});
      return Transform2D();
    }
    return Transform2D(M.values[0][0], M.values[1][0], M.values[0][1], M.values[1][1], M.values[0][2], M.values[1][2]);
  }

  // --- Applying ---
  /**
   * @brief Apply (transforms a point / a vector (no translation)).
   *
   * @param P The point to test.
   * @return A value of type `Point`.
   */
  Point apply(const Point& P) const{
    return Point(a * P.x + c * P.y + tx, b * P.x + d * P.y + ty);
  }
  /**
   * @brief Apply (transforms a point / a vector (no translation)).
   *
   * @param V The point to test.
   * @return A value of type `Vector2`.
   */
  Vector2 apply(const Vector2& V) const{
    return Vector2(a * V.x + c * V.y, b * V.x + d * V.y);
  }

  // --- Composition (the right side is applied first) ---
  /**
   * @brief Computes `this * Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Transform2D operator* (const Transform2D& Other) const{
    return Transform2D(a * Other.a + c * Other.b, b * Other.a + d * Other.b, a * Other.c + c * Other.d, b * Other.c + d * Other.d, a * Other.tx + c * Other.ty + tx, b * Other.tx + d * Other.ty + ty);
  }
  /**
   * @brief Computes `this *= Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Transform2D& operator*= (const Transform2D& Other){
    return *this = *this * Other;
  }
  /**
   * @brief Returns the translated.
   *
   * @param Offset Translation offset.
   * @return The translated.
   */
  Transform2D translated(const Vector2& Offset) const{
    return translation(Offset) * (*this);
  }
  /**
   * @brief Returns the rotated.
   *
   * @param Radians Angle in radians.
   * @return The rotated.
   */
  Transform2D rotated(Double Radians) const{
    return rotation(Radians) * (*this);
  }
  /**
   * @brief Returns the scaled.
   *
   * @param ScaleX X coordinate or value.
   * @param ScaleY Y coordinate or value.
   * @return The scaled.
   */
  Transform2D scaled(Double ScaleX, Double ScaleY) const{
    return scaling(ScaleX, ScaleY) * (*this);
  }

  // --- Properties ---
  /**
   * @brief Returns the determinant.
   *
   * @return The determinant.
   */
  Double determinant() const{
    return a * d - b * c;
  }
  /**
   * @brief Returns the inverse transform.
   *
   * @return The inverse transform.
   */
  Transform2D inverse() const{
    Double Det = determinant();
    if(Abs(Det) <= Epsilon){
      LogError("Transform2D.h", "Transform2D::inverse()", "The transform is singular.", {DEBUG_VAR(Det)});
      return Transform2D();
    }
    Double IA = d / Det, IB = -b / Det, IC = -c / Det, ID = a / Det;
    return Transform2D(IA, IB, IC, ID, -(IA * tx + IC * ty), -(IB * tx + ID * ty));
  }
  /**
   * @brief Returns the 3x3 matrix.
   *
   * @return The 3x3 matrix.
   */
  Matrix<Double> toMatrix() const{
    return Matrix<Double>({{a, c, tx}, {b, d, ty}, {Double(0), Double(0), Double(1)}});
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Transform2D& Other) const{
    return Equal(a, Other.a, GeometryEpsilon) && Equal(b, Other.b, GeometryEpsilon) && Equal(c, Other.c, GeometryEpsilon) && Equal(d, Other.d, GeometryEpsilon) && Equal(tx, Other.tx, GeometryEpsilon) && Equal(ty, Other.ty, GeometryEpsilon);
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Transform2D& Other) const{
    return !(*this == Other);
  }
};
