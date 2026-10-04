#pragma once
#include "../Core/Core.h"
#include "Integer.h"

template<typename T>
class Fraction{
  static_assert(NumberDetail::IsNumber<T> && T::isInteger, "Fraction works only on Short, Integer and Long.");
  private:
    // --- Data (always reduced, the denominator is always positive) ---
    T numerator, denominator;
    void reduce(){
      if(denominator < 0){
        numerator = -numerator;
        denominator = -denominator;
      }
      const T Common = Gcd(Abs(numerator), denominator);
      if(Common > 1){
        numerator /= Common;
        denominator /= Common;
      }
    }
  public:
    // --- Constructors ---
    Fraction() : numerator(0), denominator(1) {}
    Fraction(T _numerator) : numerator(_numerator), denominator(1) {}
    Fraction(T _numerator, T _denominator) : numerator(_numerator), denominator(_denominator){
      if(denominator == 0){
        LogError("Fraction.h", "Fraction(T, T)", "Denominator must not be zero.");
        numerator = 0;
        denominator = 1;
        return;
      }
      reduce();
    }
    // Continued fraction approximation of a decimal number.
    static Fraction approximate(Double Value, T MaxDenominator){
      if(MaxDenominator < 1 || Value != Value || Abs(Value) > Double(T::max)){
        LogError("Fraction.h", "Fraction::approximate(Double, T)", "Detected invalid value or denominator limit.");
        return Fraction();
      }
      const bool Negative = Value < 0;
      if(Negative)
        Value = -Value;
      T PrevNum = 0, PrevDen = 1, Num = 1, Den = 0;
      Double Rest = Value;
      for(int i = 0; i < 64; i++){
        const Double Whole = Floor(Rest);
        const T Term = T(Whole);
        const Long NextNum = Long(Term) * Long(Num) + Long(PrevNum);
        const Long NextDen = Long(Term) * Long(Den) + Long(PrevDen);
        if(NextDen > Long(MaxDenominator) || NextNum > Long(T::max))
          break;
        PrevNum = Num;
        PrevDen = Den;
        Num = T(NextNum);
        Den = T(NextDen);
        const Double Fractional = Rest - Whole;
        if(Fractional < 1e-12)
          break;
        Rest = 1 / Fractional;
      }
      if(Den == 0)
        return Fraction();
      return Fraction(Negative ? -Num : Num, Den);
    }
    // --- Accessors ---
    T getNumerator() const{ return numerator; }
    T getDenominator() const{ return denominator; }
    // --- Arithmetic operators ---
    Fraction operator+ (const Fraction& Other) const{
      const T Common = Gcd(denominator, Other.denominator);
      const T Scale = Other.denominator / Common;
      return Fraction(numerator * Scale + Other.numerator * (denominator / Common), denominator * Scale);
    }
    Fraction operator- (const Fraction& Other) const{
      return *this + (-Other);
    }
    Fraction operator* (const Fraction& Other) const{
      const T First = Gcd(Abs(numerator), Other.denominator);
      const T Second = Gcd(Abs(Other.numerator), denominator);
      return Fraction((numerator / First) * (Other.numerator / Second), (denominator / Second) * (Other.denominator / First));
    }
    Fraction operator/ (const Fraction& Other) const{
      if(Other.numerator == 0){
        LogError("Fraction.h", "Fraction::operator/", "Detected division by zero.");
        return Fraction();
      }
      return *this * Other.reciprocal();
    }
    Fraction operator- () const{
      Fraction Out = *this;
      Out.numerator = -Out.numerator;
      return Out;
    }
    Fraction& operator+= (const Fraction& Other){ return *this = *this + Other; }
    Fraction& operator-= (const Fraction& Other){ return *this = *this - Other; }
    Fraction& operator*= (const Fraction& Other){ return *this = *this * Other; }
    Fraction& operator/= (const Fraction& Other){ return *this = *this / Other; }
    // --- Comparison operators ---
    bool operator== (const Fraction& Other) const{ return numerator == Other.numerator && denominator == Other.denominator; }
    bool operator!= (const Fraction& Other) const{ return !(*this == Other); }
    bool operator<  (const Fraction& Other) const{ return (__int128)numerator.raw() * Other.denominator.raw() < (__int128)Other.numerator.raw() * denominator.raw(); }
    bool operator>  (const Fraction& Other) const{ return Other < *this; }
    bool operator<= (const Fraction& Other) const{ return !(Other < *this); }
    bool operator>= (const Fraction& Other) const{ return !(*this < Other); }
    // --- Other math ---
    Fraction reciprocal() const{
      if(numerator == 0){
        LogError("Fraction.h", "Fraction::reciprocal", "Zero has no reciprocal.");
        return Fraction();
      }
      return Fraction(denominator, numerator);
    }
    Fraction abs() const{
      return numerator < 0 ? -(*this) : *this;
    }
    Fraction pow(Long Exponent) const{
      if(Exponent < 0)
        return reciprocal().pow(-Exponent);
      Fraction Out(T(1));
      Fraction Base = *this;
      while(Exponent > 0){
        if(Exponent & 1)
          Out *= Base;
        Exponent >>= 1;
        if(Exponent > 0)
          Base *= Base;
      }
      return Out;
    }
    T floor() const{
      T Out = numerator / denominator;
      if(numerator % denominator != 0 && numerator < 0)
        Out -= 1;
      return Out;
    }
    T ceil() const{
      T Out = numerator / denominator;
      if(numerator % denominator != 0 && numerator > 0)
        Out += 1;
      return Out;
    }
    Double toDouble() const{
      return Double(numerator) / Double(denominator);
    }
    explicit operator double() const{
      return double(toDouble());
    }
    // --- Input/Output operators ---
    friend istream& operator>> (istream& In, Fraction& Value){
      T Top, Bottom = 1;
      In >> Top;
      if(In.peek() == '/'){
        In.get();
        In >> Bottom;
      }
      Value = Fraction(Top, Bottom);
      return In;
    }
    friend ostream& operator<< (ostream& Out, const Fraction& Value){
      Out << Value.numerator;
      if(Value.denominator != 1)
        Out << "/" << Value.denominator;
      return Out;
    }
};
