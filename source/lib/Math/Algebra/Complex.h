#pragma once
#include "../Core/Core.h"

/**
 * @brief Complex number with fields `real`, `imag` and all arithmetic, comparison and stream operators.
 */
template<typename T>
struct Complex{
  static_assert(NumberDetail::IsNumber<T> && !T::isInteger, "Complex works only on Float and Double.");
  // --- Data ---
  T real, imag;

  // --- Constructors ---
  /**
   * @brief Constructs a default Complex.
   */
  Complex() : real(0), imag(0) {}
  /**
   * @brief Constructs a Complex from a `T`.
   *
   * @param _real The `_real` argument.
   */
  Complex(T _real) : real(_real), imag(0) {}
  /**
   * @brief Constructs a Complex from the given arguments.
   *
   * @param _real The `_real` argument.
   * @param _imag The `_imag` argument.
   */
  Complex(T _real, T _imag) : real(_real), imag(_imag) {}

  /**
   * @brief Builds a number from polar form.
   *
   * @param Radius Radius.
   * @param Angle Angle (radians, or a `Degree`).
   * @return A value of type `Complex`.
   */
  static Complex polar(Double Radius, Double Angle){
    return Complex(T(Radius * Cos(Angle)), T(Radius * Sin(Angle)));
  }

  // --- Arithmetic operators ---
  /**
   * @brief Computes `this + Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Complex operator+ (const Complex& Other) const{
    return Complex(real + Other.real, imag + Other.imag);
  }

  /**
   * @brief Computes `this - Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Complex operator- (const Complex& Other) const{
    return Complex(real - Other.real, imag - Other.imag);
  }

  /**
   * @brief Computes `this * Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Complex operator* (const Complex& Other) const{
    return Complex(real * Other.real - imag * Other.imag, real * Other.imag + imag * Other.real);
  }

  /**
   * @brief Computes `this / Other`.
   *
   * @param Other The other object.
   * @return The result of the operation.
   */
  Complex operator/ (const Complex& Other) const{
    const T Denominator = Other.real * Other.real + Other.imag * Other.imag;
    if(Denominator == 0){
      LogError("Complex.h", "Complex::operator/", "Detected division by zero.", {MakeVar("Other.real", Other.real), MakeVar("Other.imag", Other.imag), DEBUG_VAR(real), DEBUG_VAR(imag)});
      return Complex();
    }
    return Complex((real * Other.real + imag * Other.imag) / Denominator, (imag * Other.real - real * Other.imag) / Denominator);
  }

  /**
   * @brief Computes `-this`.
   *
   * @return The result of the operation.
   */
  Complex operator- () const{
    return Complex(-real, -imag);
  }

  /**
   * @brief Computes `this += Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Complex& operator+= (const Complex& Other){ return *this = *this + Other; }
  /**
   * @brief Computes `this -= Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Complex& operator-= (const Complex& Other){ return *this = *this - Other; }
  /**
   * @brief Computes `this *= Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Complex& operator*= (const Complex& Other){ return *this = *this * Other; }
  /**
   * @brief Computes `this /= Other` in place.
   *
   * @param Other The other object.
   * @return Reference to this object.
   */
  Complex& operator/= (const Complex& Other){ return *this = *this / Other; }

  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Complex& Other) const{
    return real == Other.real && imag == Other.imag;
  }

  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Complex& Other) const{
    return !(*this == Other);
  }

  // --- Properties ---
  /**
   * @brief Returns the conjugate.
   *
   * @return The conjugate.
   */
  Complex conjugate() const{
    return Complex(real, -imag);
  }

  /**
   * @brief Returns real^2 + imag^2.
   *
   * @return Real^2 + imag^2.
   */
  T norm() const{
    return real * real + imag * imag;
  }

  /**
   * @brief Returns the modulus.
   *
   * @return The modulus.
   */
  Double abs() const{
    return Hypot(Double(real), Double(imag));
  }

  /**
   * @brief Returns the angle in radians.
   *
   * @return The angle in radians.
   */
  Double arg() const{
    return Atan2(Double(imag), Double(real));
  }

  /**
   * @brief Returns 1 / the number.
   *
   * @return 1 / the number.
   */
  Complex reciprocal() const{
    return Complex(T(1)) / *this;
  }

  // --- Input/Output operators ---
  /**
   * @brief Writes the value to the output stream.
   *
   * @param Out Output stream.
   * @param Value Value to process.
   * @return Reference to this object.
   */
  friend ostream& operator<< (ostream& Out, const Complex& Value){
    Out << Value.real << (Value.imag < 0 ? " - " : " + ") << Abs(Value.imag) << "i";
    return Out;
  }
};

// --- Functions ---
/**
 * @brief Returns the absolute value.
 *
 * @param In First argument. Accepted types: Number.
 * @return The absolute value.
 */
template<typename T>
inline Double Abs(const Complex<T>& In){
  return In.abs();
}

/**
 * @brief Returns the conjugate.
 *
 * @param In First argument.
 * @return The conjugate.
 */
template<typename T>
inline Complex<T> Conjugate(const Complex<T>& In){
  return In.conjugate();
}

/**
 * @brief Returns e to the power `In`.
 *
 * @param In First argument.
 * @return E to the power `In`.
 */
template<typename T>
inline Complex<T> Exp(const Complex<T>& In){
  const Double Scale = Exp(Double(In.real));
  return Complex<T>(T(Scale * Cos(Double(In.imag))), T(Scale * Sin(Double(In.imag))));
}

/**
 * @brief Returns the natural logarithm. Argument must be positive.
 *
 * @param In First argument.
 * @return The natural logarithm. Argument must be positive.
 */
template<typename T>
inline Complex<T> Log(const Complex<T>& In){
  if(In.real == 0 && In.imag == 0){
    LogError("Complex.h", "Log(Complex)", "Logarithm of zero is undefined.", {MakeVar("In.real", In.real), MakeVar("In.imag", In.imag)});
    return Complex<T>();
  }
  return Complex<T>(T(Log(In.abs())), T(In.arg()));
}

/**
 * @brief Returns the square root. Argument must not be negative.
 *
 * @param In First argument.
 * @return The square root. Argument must not be negative.
 */
template<typename T>
inline Complex<T> Sqrt(const Complex<T>& In){
  const Double Radius = Sqrt(In.abs());
  const Double Angle = In.arg() / 2;
  return Complex<T>(T(Radius * Cos(Angle)), T(Radius * Sin(Angle)));
}

/**
 * @brief Returns Base to the power Exponent. Negative base needs an integer exponent.
 *
 * @param Base Base.
 * @param Exponent Exponent.
 * @return Base to the power Exponent. Negative base needs an integer exponent.
 */
template<typename T>
inline Complex<T> Pow(const Complex<T>& Base, const Complex<T>& Exponent){
  if(Base.real == 0 && Base.imag == 0){
    if(Exponent.real == 0 && Exponent.imag == 0)
      return Complex<T>(T(1));
    return Complex<T>();
  }
  return Exp(Exponent * Log(Base));
}

/**
 * @brief Returns the sine.
 *
 * @param In First argument. Accepted types: Double, Degree.
 * @return The sine.
 */
template<typename T>
inline Complex<T> Sin(const Complex<T>& In){
  const Double A = Double(In.real), B = Double(In.imag);
  return Complex<T>(T(Sin(A) * Cosh(B)), T(Cos(A) * Sinh(B)));
}

/**
 * @brief Returns the cosine.
 *
 * @param In First argument. Accepted types: Double, Degree.
 * @return The cosine.
 */
template<typename T>
inline Complex<T> Cos(const Complex<T>& In){
  const Double A = Double(In.real), B = Double(In.imag);
  return Complex<T>(T(Cos(A) * Cosh(B)), T(-Sin(A) * Sinh(B)));
}
