#pragma once
#include "../Core/Core.h"
#include "../Linear/Matrix.h"
#include "Point.h"
#include "Vector2.h"

// Affine transform: x' = a*x + c*y + tx, y' = b*x + d*y + ty
struct Transform2D{
  // --- Data ---
  Double a, b, c, d, tx, ty;

  // --- Constructors ---
  Transform2D() : a(1), b(0), c(0), d(1), tx(0), ty(0) {}
  Transform2D(Double _a, Double _b, Double _c, Double _d, Double _tx, Double _ty) : a(_a), b(_b), c(_c), d(_d), tx(_tx), ty(_ty) {}

  static Transform2D identity(){
    return Transform2D();
  }
  static Transform2D translation(const Vector2& Offset){
    return Transform2D(1, 0, 0, 1, Offset.x, Offset.y);
  }
  static Transform2D rotation(Double Radians){
    Double C = Cos(Radians), S = Sin(Radians);
    return Transform2D(C, S, -S, C, 0, 0);
  }
  static Transform2D rotation(Double Radians, const Point& Pivot){
    return translation(Pivot.toVector()) * rotation(Radians) * translation(-Pivot.toVector());
  }
  static Transform2D scaling(Double ScaleX, Double ScaleY){
    return Transform2D(ScaleX, 0, 0, ScaleY, 0, 0);
  }
  static Transform2D scaling(Double ScaleX, Double ScaleY, const Point& Pivot){
    return translation(Pivot.toVector()) * scaling(ScaleX, ScaleY) * translation(-Pivot.toVector());
  }
  static Transform2D shear(Double ShearX, Double ShearY){
    return Transform2D(1, ShearY, ShearX, 1, 0, 0);
  }
  static Transform2D fromMatrix(const Matrix<Double>& M){
    if(M.height != 3 || M.width != 3){
      LogError("Transform2D.h", "Transform2D::fromMatrix(Matrix)", "The matrix must be 3x3.");
      return Transform2D();
    }
    return Transform2D(M.values[0][0], M.values[1][0], M.values[0][1], M.values[1][1], M.values[0][2], M.values[1][2]);
  }

  // --- Applying ---
  Point apply(const Point& P) const{
    return Point(a * P.x + c * P.y + tx, b * P.x + d * P.y + ty);
  }
  Vector2 apply(const Vector2& V) const{
    return Vector2(a * V.x + c * V.y, b * V.x + d * V.y);
  }

  // --- Composition (the right side is applied first) ---
  Transform2D operator* (const Transform2D& Other) const{
    return Transform2D(a * Other.a + c * Other.b, b * Other.a + d * Other.b, a * Other.c + c * Other.d, b * Other.c + d * Other.d, a * Other.tx + c * Other.ty + tx, b * Other.tx + d * Other.ty + ty);
  }
  Transform2D& operator*= (const Transform2D& Other){
    return *this = *this * Other;
  }
  Transform2D translated(const Vector2& Offset) const{
    return translation(Offset) * (*this);
  }
  Transform2D rotated(Double Radians) const{
    return rotation(Radians) * (*this);
  }
  Transform2D scaled(Double ScaleX, Double ScaleY) const{
    return scaling(ScaleX, ScaleY) * (*this);
  }

  // --- Properties ---
  Double determinant() const{
    return a * d - b * c;
  }
  Transform2D inverse() const{
    Double Det = determinant();
    if(Abs(Det) <= Epsilon){
      LogError("Transform2D.h", "Transform2D::inverse()", "The transform is singular.");
      return Transform2D();
    }
    Double IA = d / Det, IB = -b / Det, IC = -c / Det, ID = a / Det;
    return Transform2D(IA, IB, IC, ID, -(IA * tx + IC * ty), -(IB * tx + ID * ty));
  }
  Matrix<Double> toMatrix() const{
    return Matrix<Double>({{a, c, tx}, {b, d, ty}, {Double(0), Double(0), Double(1)}});
  }

  // --- Comparison operators ---
  bool operator== (const Transform2D& Other) const{
    return Equal(a, Other.a, GeometryEpsilon) && Equal(b, Other.b, GeometryEpsilon) && Equal(c, Other.c, GeometryEpsilon) && Equal(d, Other.d, GeometryEpsilon) && Equal(tx, Other.tx, GeometryEpsilon) && Equal(ty, Other.ty, GeometryEpsilon);
  }
  bool operator!= (const Transform2D& Other) const{
    return !(*this == Other);
  }
};
