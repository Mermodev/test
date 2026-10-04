#pragma once
#include "../Core/Core.h"

template<typename T>
struct Complex{
  static_assert(NumberDetail::IsNumber<T> && !T::isInteger, "Complex works only on Float and Double.");
  // --- Data ---
  T real, imag;

  // --- Constructors ---
  Complex() : real(0), imag(0) {}
  Complex(T _real) : real(_real), imag(0) {}
  Complex(T _real, T _imag) : real(_real), imag(_imag) {}

  static Complex polar(Double Radius, Double Angle){
    return Complex(T(Radius * Cos(Angle)), T(Radius * Sin(Angle)));
  }

  // --- Arithmetic operators ---
  Complex operator+ (const Complex& Other) const{
    return Complex(real + Other.real, imag + Other.imag);
  }

  Complex operator- (const Complex& Other) const{
    return Complex(real - Other.real, imag - Other.imag);
  }

  Complex operator* (const Complex& Other) const{
    return Complex(real * Other.real - imag * Other.imag, real * Other.imag + imag * Other.real);
  }

  Complex operator/ (const Complex& Other) const{
    const T Denominator = Other.real * Other.real + Other.imag * Other.imag;
    if(Denominator == 0){
      LogError("Complex.h", "Complex::operator/", "Detected division by zero.");
      return Complex();
    }
    return Complex((real * Other.real + imag * Other.imag) / Denominator, (imag * Other.real - real * Other.imag) / Denominator);
  }

  Complex operator- () const{
    return Complex(-real, -imag);
  }

  Complex& operator+= (const Complex& Other){ return *this = *this + Other; }
  Complex& operator-= (const Complex& Other){ return *this = *this - Other; }
  Complex& operator*= (const Complex& Other){ return *this = *this * Other; }
  Complex& operator/= (const Complex& Other){ return *this = *this / Other; }

  bool operator== (const Complex& Other) const{
    return real == Other.real && imag == Other.imag;
  }

  bool operator!= (const Complex& Other) const{
    return !(*this == Other);
  }

  // --- Properties ---
  Complex conjugate() const{
    return Complex(real, -imag);
  }

  T norm() const{
    return real * real + imag * imag;
  }

  Double abs() const{
    return Hypot(Double(real), Double(imag));
  }

  Double arg() const{
    return Atan2(Double(imag), Double(real));
  }

  Complex reciprocal() const{
    return Complex(T(1)) / *this;
  }

  // --- Input/Output operators ---
  friend ostream& operator<< (ostream& Out, const Complex& Value){
    Out << Value.real << (Value.imag < 0 ? " - " : " + ") << Abs(Value.imag) << "i";
    return Out;
  }
};

// --- Functions ---
template<typename T>
inline Double Abs(const Complex<T>& In){
  return In.abs();
}

template<typename T>
inline Complex<T> Conjugate(const Complex<T>& In){
  return In.conjugate();
}

template<typename T>
inline Complex<T> Exp(const Complex<T>& In){
  const Double Scale = Exp(Double(In.real));
  return Complex<T>(T(Scale * Cos(Double(In.imag))), T(Scale * Sin(Double(In.imag))));
}

template<typename T>
inline Complex<T> Log(const Complex<T>& In){
  if(In.real == 0 && In.imag == 0){
    LogError("Complex.h", "Log(Complex)", "Logarithm of zero is undefined.");
    return Complex<T>();
  }
  return Complex<T>(T(Log(In.abs())), T(In.arg()));
}

template<typename T>
inline Complex<T> Sqrt(const Complex<T>& In){
  const Double Radius = Sqrt(In.abs());
  const Double Angle = In.arg() / 2;
  return Complex<T>(T(Radius * Cos(Angle)), T(Radius * Sin(Angle)));
}

template<typename T>
inline Complex<T> Pow(const Complex<T>& Base, const Complex<T>& Exponent){
  if(Base.real == 0 && Base.imag == 0){
    if(Exponent.real == 0 && Exponent.imag == 0)
      return Complex<T>(T(1));
    return Complex<T>();
  }
  return Exp(Exponent * Log(Base));
}

template<typename T>
inline Complex<T> Sin(const Complex<T>& In){
  const Double A = Double(In.real), B = Double(In.imag);
  return Complex<T>(T(Sin(A) * Cosh(B)), T(Cos(A) * Sinh(B)));
}

template<typename T>
inline Complex<T> Cos(const Complex<T>& In){
  const Double A = Double(In.real), B = Double(In.imag);
  return Complex<T>(T(Cos(A) * Cosh(B)), T(-Sin(A) * Sinh(B)));
}
