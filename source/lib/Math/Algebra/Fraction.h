#pragma once
#include "../Core/Core.h"
#include "Integer.h"

/**
 * @brief Always reduced fraction with a positive denominator. Supports all arithmetic, comparison and stream operators (`3/4`).
 */
template<typename T>
class Fraction{
  static_assert(NumberDetail::IsNumber<T> && T::isInteger, "Fraction works only on Short, Integer and Long.");
  private:
    // --- Data (always reduced, the denominator is always positive) ---
    T numerator, denominator;
    /**
     * @brief Helper function (reduce).
     */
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
    /**
     * @brief Constructs a default Fraction.
     */
    Fraction() : numerator(0), denominator(1) {}
    /**
     * @brief Constructs a Fraction from a `T`.
     *
     * @param _numerator The `_numerator` argument.
     */
    Fraction(T _numerator) : numerator(_numerator), denominator(1) {}
    /**
     * @brief Constructs a Fraction from the given arguments.
     *
     * @param _numerator The `_numerator` argument.
     * @param _denominator The `_denominator` argument.
     */
    Fraction(T _numerator, T _denominator) : numerator(_numerator), denominator(_denominator){
      if(denominator == 0){
        LogError("Fraction.h", "Fraction(T, T)", "Denominator must not be zero.", {DEBUG_VAR(_numerator), DEBUG_VAR(_denominator)});
        numerator = 0;
        denominator = 1;
        return;
      }
      reduce();
    }
    // Continued fraction approximation of a decimal number.
    /**
     * @brief Returns the best continued-fraction approximation of Value.
     *
     * @param Value Value to process.
     * @param MaxDenominator Largest allowed denominator.
     * @return The best continued-fraction approximation of Value.
     */
    static Fraction approximate(Double Value, T MaxDenominator){
      if(MaxDenominator < 1 || Value != Value || Abs(Value) > Double(T::max)){
        LogError("Fraction.h", "Fraction::approximate(Double, T)", "Detected invalid value or denominator limit.", {DEBUG_VAR(Value), DEBUG_VAR(MaxDenominator)});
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
    /**
     * @brief Returns the numerator.
     *
     * @return The numerator.
     */
    T getNumerator() const{ return numerator; }
    /**
     * @brief Returns the denominator.
     *
     * @return The denominator.
     */
    T getDenominator() const{ return denominator; }
    // --- Arithmetic operators ---
    /**
     * @brief Computes `this + Other`.
     *
     * @param Other The other object.
     * @return The result of the operation.
     */
    Fraction operator+ (const Fraction& Other) const{
      const T Common = Gcd(denominator, Other.denominator);
      const T Scale = Other.denominator / Common;
      return Fraction(numerator * Scale + Other.numerator * (denominator / Common), denominator * Scale);
    }
    /**
     * @brief Computes `this - Other`.
     *
     * @param Other The other object.
     * @return The result of the operation.
     */
    Fraction operator- (const Fraction& Other) const{
      return *this + (-Other);
    }
    /**
     * @brief Computes `this * Other`.
     *
     * @param Other The other object.
     * @return The result of the operation.
     */
    Fraction operator* (const Fraction& Other) const{
      const T First = Gcd(Abs(numerator), Other.denominator);
      const T Second = Gcd(Abs(Other.numerator), denominator);
      return Fraction((numerator / First) * (Other.numerator / Second), (denominator / Second) * (Other.denominator / First));
    }
    /**
     * @brief Computes `this / Other`.
     *
     * @param Other The other object.
     * @return The result of the operation.
     */
    Fraction operator/ (const Fraction& Other) const{
      if(Other.numerator == 0){
        LogError("Fraction.h", "Fraction::operator/", "Detected division by zero.", {DEBUG_VAR(numerator), DEBUG_VAR(denominator), MakeVar("Other.numerator", Other.numerator), MakeVar("Other.denominator", Other.denominator)});
        return Fraction();
      }
      return *this * Other.reciprocal();
    }
    /**
     * @brief Computes `-this`.
     *
     * @return The result of the operation.
     */
    Fraction operator- () const{
      Fraction Out = *this;
      Out.numerator = -Out.numerator;
      return Out;
    }
    /**
     * @brief Computes `this += Other` in place.
     *
     * @param Other The other object.
     * @return Reference to this object.
     */
    Fraction& operator+= (const Fraction& Other){ return *this = *this + Other; }
    /**
     * @brief Computes `this -= Other` in place.
     *
     * @param Other The other object.
     * @return Reference to this object.
     */
    Fraction& operator-= (const Fraction& Other){ return *this = *this - Other; }
    /**
     * @brief Computes `this *= Other` in place.
     *
     * @param Other The other object.
     * @return Reference to this object.
     */
    Fraction& operator*= (const Fraction& Other){ return *this = *this * Other; }
    /**
     * @brief Computes `this /= Other` in place.
     *
     * @param Other The other object.
     * @return Reference to this object.
     */
    Fraction& operator/= (const Fraction& Other){ return *this = *this / Other; }
    // --- Comparison operators ---
    /**
     * @brief Tests `this == Other`.
     *
     * @param Other The other object.
     * @return `true` if the condition holds, otherwise `false`.
     */
    bool operator== (const Fraction& Other) const{ return numerator == Other.numerator && denominator == Other.denominator; }
    /**
     * @brief Tests `this != Other`.
     *
     * @param Other The other object.
     * @return `true` if the condition holds, otherwise `false`.
     */
    bool operator!= (const Fraction& Other) const{ return !(*this == Other); }
    /**
     * @brief Tests `this < Other`.
     *
     * @param Other The other object.
     * @return `true` if the condition holds, otherwise `false`.
     */
    bool operator<  (const Fraction& Other) const{ return (__int128)numerator.raw() * Other.denominator.raw() < (__int128)Other.numerator.raw() * denominator.raw(); }
    /**
     * @brief Tests `this > Other`.
     *
     * @param Other The other object.
     * @return `true` if the condition holds, otherwise `false`.
     */
    bool operator>  (const Fraction& Other) const{ return Other < *this; }
    /**
     * @brief Tests `this <= Other`.
     *
     * @param Other The other object.
     * @return `true` if the condition holds, otherwise `false`.
     */
    bool operator<= (const Fraction& Other) const{ return !(Other < *this); }
    /**
     * @brief Tests `this >= Other`.
     *
     * @param Other The other object.
     * @return `true` if the condition holds, otherwise `false`.
     */
    bool operator>= (const Fraction& Other) const{ return !(*this < Other); }
    // --- Other math ---
    /**
     * @brief Returns denominator / numerator.
     *
     * @return Denominator / numerator.
     */
    Fraction reciprocal() const{
      if(numerator == 0){
        LogError("Fraction.h", "Fraction::reciprocal", "Zero has no reciprocal.", {DEBUG_VAR(numerator), DEBUG_VAR(denominator)});
        return Fraction();
      }
      return Fraction(denominator, numerator);
    }
    /**
     * @brief Returns the absolute value.
     *
     * @return The absolute value.
     */
    Fraction abs() const{
      return numerator < 0 ? -(*this) : *this;
    }
    /**
     * @brief Returns the fraction to the power Exponent.
     *
     * @param Exponent Exponent.
     * @return The fraction to the power Exponent.
     */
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
    /**
     * @brief Returns the largest whole number not greater than the fraction.
     *
     * @return The largest whole number not greater than the fraction.
     */
    T floor() const{
      T Out = numerator / denominator;
      if(numerator % denominator != 0 && numerator < 0)
        Out -= 1;
      return Out;
    }
    /**
     * @brief Returns the smallest whole number not lower than the fraction.
     *
     * @return The smallest whole number not lower than the fraction.
     */
    T ceil() const{
      T Out = numerator / denominator;
      if(numerator % denominator != 0 && numerator > 0)
        Out += 1;
      return Out;
    }
    /**
     * @brief Returns the value as Double.
     *
     * @return The value as Double.
     */
    Double toDouble() const{
      return Double(numerator) / Double(denominator);
    }
    /**
     * @brief Converts the value to `double`.
     *
     * @return The converted value.
     */
    explicit operator double() const{
      return double(toDouble());
    }
    // --- Input/Output operators ---
    /**
     * @brief Reads the value from the input stream.
     *
     * @param In Input value.
     * @param Value Value to process.
     * @return Reference to this object.
     */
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
    /**
     * @brief Writes the value to the output stream.
     *
     * @param Out Output stream.
     * @param Value Value to process.
     * @return Reference to this object.
     */
    friend ostream& operator<< (ostream& Out, const Fraction& Value){
      Out << Value.numerator;
      if(Value.denominator != 1)
        Out << "/" << Value.denominator;
      return Out;
    }
};
