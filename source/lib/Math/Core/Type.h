#pragma once
#include "../../Debug.h"
#include <cstdint>
#include <cmath>
#include <limits>
#include <type_traits>
#include <iostream>
#include <string>
#include <vector>
#include <utility>
#include <algorithm>
#include <array>

using namespace std;

class Short;
class Integer;
class Long;
class Float;
class Double;

namespace NumberDetail{
  // --- Type classification ---
  template<typename T, typename = void>
  struct IsNumberImpl : std::false_type {};
  template<typename T>
  struct IsNumberImpl<T, std::void_t<typename T::numberTag>> : std::true_type {};
  template<typename T>
  inline constexpr bool IsNumber = IsNumberImpl<T>::value;
  // Standard type -> number type it corresponds to.
  template<typename T> struct BuiltinMap{ using Type = void; };
  template<> struct BuiltinMap<short>{ using Type = Short; };
  template<> struct BuiltinMap<int>{ using Type = Integer; };
  template<> struct BuiltinMap<long>{ using Type = Long; };
  template<> struct BuiltinMap<long long>{ using Type = Long; };
  template<> struct BuiltinMap<float>{ using Type = Float; };
  template<> struct BuiltinMap<double>{ using Type = Double; };
  template<typename T>
  inline constexpr bool IsBuiltin = !std::is_void_v<typename BuiltinMap<T>::Type>;
  template<typename T>
  inline constexpr bool IsOperand = IsNumber<T> || IsBuiltin<T>;
  template<typename T, bool = IsNumber<T>>
  struct AsNumberImpl{ using Type = typename BuiltinMap<T>::Type; };
  template<typename T>
  struct AsNumberImpl<T, true>{ using Type = T; };
  template<typename T>
  using AsNumber = typename AsNumberImpl<T>::Type;
  template<typename T, typename = void>
  struct IsIntegerOperandImpl : std::false_type {};
  template<typename T>
  struct IsIntegerOperandImpl<T, std::enable_if_t<IsOperand<T>>> : std::bool_constant<AsNumber<T>::isInteger> {};
  template<typename T>
  inline constexpr bool IsIntegerOperand = IsIntegerOperandImpl<T>::value;
  // --- Promotion rules (same as the standard usual arithmetic conversions) ---
  template<typename T> struct Rank : std::integral_constant<int, 0> {};
  template<> struct Rank<Short> : std::integral_constant<int, 1> {};
  template<> struct Rank<Integer> : std::integral_constant<int, 2> {};
  template<> struct Rank<Long> : std::integral_constant<int, 3> {};
  template<> struct Rank<Float> : std::integral_constant<int, 4> {};
  template<> struct Rank<Double> : std::integral_constant<int, 5> {};
  template<typename A, typename B>
  using Common = std::conditional_t<(Rank<AsNumber<A>>::value >= Rank<AsNumber<B>>::value), AsNumber<A>, AsNumber<B>>;
  // --- Operator constraints ---
  // At least one side is a number type, both sides are supported, and the sides are not the same number type.
  template<typename A, typename B>
  inline constexpr bool IsMixed = (IsNumber<A> || IsNumber<B>) && IsOperand<A> && IsOperand<B> && !std::is_same_v<A, B>;
  template<typename A, typename B>
  inline constexpr bool IsMixedInteger = IsMixed<A, B> && IsIntegerOperand<A> && IsIntegerOperand<B>;
  template<typename A, typename B>
  inline constexpr bool IsCompound = IsNumber<A> && !std::is_const_v<A> && IsOperand<B> && !std::is_same_v<A, B>;
  template<typename A, typename B>
  inline constexpr bool IsCompoundInteger = IsCompound<A, B> && IsIntegerOperand<A> && IsIntegerOperand<B>;
  // --- Raw value of a number type or of a standard type ---
  template<typename T>
  constexpr auto RawOf(const T& Value) noexcept{
    if constexpr(IsNumber<T>) return Value.raw();
    else return Value;
  }
  // --- Checked conversion from a standard type ---
  enum class ConvertStatus{ Ok, Overflow, Underflow, Invalid };
  // Floors a floating point value which is known to fit into long long.
  template<typename F>
  constexpr long long FloorToLongLong(F Value) noexcept{
    const long long Truncated = static_cast<long long>(Value);
    return (static_cast<F>(Truncated) > Value) ? Truncated - 1 : Truncated;
  }
  template<typename Target, typename T>
  constexpr ConvertStatus Convert(T Source, Target& Result) noexcept{
    if constexpr(std::is_integral_v<T>){
      Result = static_cast<Target>(Source);
      if constexpr(std::is_integral_v<Target> && (sizeof(Target) < sizeof(T))){
        if(Source > static_cast<T>(std::numeric_limits<Target>::max()))
          return ConvertStatus::Overflow;
        if(Source < static_cast<T>(std::numeric_limits<Target>::min()))
          return ConvertStatus::Underflow;
      }
      return ConvertStatus::Ok;
    } else if constexpr(std::is_integral_v<Target>){
      // Floating point -> integer: floor, like the conversions between number types.
      constexpr T Upper = static_cast<T>(std::numeric_limits<Target>::max() / 2 + 1) * static_cast<T>(2);
      constexpr T Lower = static_cast<T>(std::numeric_limits<Target>::min());
      Result = 0;
      if(Source != Source)
        return ConvertStatus::Invalid;
      if(Source >= Upper){
        Result = std::numeric_limits<Target>::max();
        return ConvertStatus::Overflow;
      }
      if(Source < Lower){
        Result = std::numeric_limits<Target>::min();
        return ConvertStatus::Underflow;
      }
      Result = static_cast<Target>(FloorToLongLong(Source));
      return ConvertStatus::Ok;
    } else {
      // Floating point -> floating point.
      Result = static_cast<Target>(Source);
      if(Source > static_cast<T>(std::numeric_limits<Target>::max()))
        return ConvertStatus::Overflow;
      if(Source < static_cast<T>(std::numeric_limits<Target>::lowest()))
        return ConvertStatus::Underflow;
      return ConvertStatus::Ok;
    }
  }
  // --- Dependent type (lets a member template use a class which is not complete yet) ---
  template<typename T, typename U>
  struct DependentImpl{ using Type = T; };
  template<typename T, typename U>
  using Dependent = typename DependentImpl<T, U>::Type;
  // --- Roots (Newton-Raphson) ---
  enum class RootStatus{ Ok, ZeroDegree, NegativeValue };
  template<typename T>
  constexpr T FastPower(T Base, uint64_t Exp) noexcept{
    T Result = 1;
    while(Exp > 0){
      if(Exp & 1)
        Result *= Base;
      Exp >>= 1;
      if(Exp > 0)
        Base *= Base;
    }
    return Result;
  }
  // Base^Exp, or UINT64_MAX if the result does not fit.
  constexpr uint64_t SaturatingPower(uint64_t Base, uint64_t Exp) noexcept{
    uint64_t Result = 1;
    while(Exp > 0){
      if(Exp & 1){
        if(Base != 0 && Result > UINT64_MAX / Base)
          return UINT64_MAX;
        Result *= Base;
      }
      Exp >>= 1;
      if(Exp > 0){
        if(Base != 0 && Base > UINT64_MAX / Base)
          return UINT64_MAX;
        Base *= Base;
      }
    }
    return Result;
  }
  // Largest R with R^Degree <= Value, for Degree >= 1. Newton-Raphson on integers, starting above the root.
  constexpr uint64_t UnsignedRoot(uint64_t Value, uint64_t Degree) noexcept{
    if(Value < 2 || Degree == 1)
      return Value;
    if(Degree >= 64)
      return 1;
    uint64_t Bits = 0;
    for(uint64_t Temp = Value; Temp > 0; Temp >>= 1)
      ++Bits;
    uint64_t Guess = uint64_t(1) << ((Bits + Degree - 1) / Degree);
    while(true){
      const uint64_t Next = ((Degree - 1) * Guess + Value / SaturatingPower(Guess, Degree - 1)) / Degree;
      if(Next >= Guess)
        return Guess;
      Guess = Next;
    }
  }
  // Degree-th root of a floating point value. Newton-Raphson starting above the root.
  // Negative degree gives 1 / root, a negative value needs an odd integer degree.
  template<typename T>
  T FloatRoot(T Value, T Degree, RootStatus& Status) noexcept{
    Status = RootStatus::Ok;
    if(Value != Value || Degree != Degree)
      return std::numeric_limits<T>::quiet_NaN();
    if(Degree == 0){
      Status = RootStatus::ZeroDegree;
      return 0;
    }
    if(Degree < 0){
      const T Inverse = FloatRoot(Value, -Degree, Status);
      return Inverse == 0 ? 0 : 1 / Inverse;
    }
    if(Value == 0)
      return 0;
    const bool Integer = Degree == std::floor(Degree) && Degree < static_cast<T>(9.0e18);
    const bool Negative = Value < 0;
    if(Negative && !(Integer && std::fmod(Degree, static_cast<T>(2)) == 1)){
      Status = RootStatus::NegativeValue;
      return 0;
    }
    const T Magnitude = Negative ? -Value : Value;
    T Result = Magnitude;
    if(Degree < 1)
      Result = std::pow(Magnitude, 1 / Degree);
    else if(Degree > 1 && !std::isinf(Magnitude)){
      int Exponent = 0;
      std::frexp(Magnitude, &Exponent);
      T Guess = std::ldexp(static_cast<T>(1), static_cast<int>(std::ceil(static_cast<T>(Exponent) / Degree)));
      if(Guess > std::numeric_limits<T>::max())
        Guess = std::numeric_limits<T>::max();
      for(int i = 0; i < 100000; ++i){
        const T Power = Integer ? FastPower(Guess, static_cast<uint64_t>(Degree) - 1) : std::pow(Guess, Degree - 1);
        const T Next = ((Degree - 1) * Guess + Magnitude / Power) / Degree;
        if(!(Next < Guess))
          break;
        Guess = Next;
      }
      Result = Guess;
    }
    return Negative ? -Result : Result;
  }
}

class Short{
  private:
    int16_t value = 0;
  public:
    // --- Constant values ---
    static constexpr int16_t bitLength = 16;
    static constexpr int16_t min = -32768;
    static constexpr int16_t max = 32767;
    using numberTag = void;
    static constexpr bool isInteger = true;
    // --- Constructors ---
    constexpr Short() noexcept : value(0) {}
    constexpr Short(int16_t _value) noexcept : value(_value) {}
    template<typename T, typename = typename T::numberTag>
    Short(const T& Other) noexcept : value(0){
      if constexpr(T::isInteger){
        value = static_cast<int16_t>(Other.raw());
        if(Other.raw() > max)
          LogError("Number.h", "Short(T)", "Detected overflow while converting value.");
        else if(Other.raw() < min)
          LogError("Number.h", "Short(T)", "Detected underflow while converting value.");
      } else {
        const auto Floored = std::floor(Other.raw());
        value = static_cast<int16_t>(Floored);
        if(Floored > static_cast<decltype(Floored)>(max))
          LogError("Number.h", "Short(T)", "Detected overflow while converting value.");
        else if(Floored < static_cast<decltype(Floored)>(min))
          LogError("Number.h", "Short(T)", "Detected underflow while converting value.");
      }
    }
    template<typename T, std::enable_if_t<NumberDetail::IsBuiltin<T>, int> = 0>
    constexpr Short(T Other) noexcept : value(0){
      const NumberDetail::ConvertStatus Status = NumberDetail::Convert(Other, value);
      if(Status == NumberDetail::ConvertStatus::Overflow)
        LogError("Number.h", "Short(T)", "Detected overflow while converting value.");
      else if(Status == NumberDetail::ConvertStatus::Underflow)
        LogError("Number.h", "Short(T)", "Detected underflow while converting value.");
      else if(Status == NumberDetail::ConvertStatus::Invalid)
        LogError("Number.h", "Short(T)", "Detected invalid value while converting value.");
    }
    // --- Accessors ---
    constexpr int16_t raw() const noexcept{ return value; }
    // --- Arithmetic operators ---
    Short operator+ (const Short& Other) const noexcept{
      Short Result;
      Result.value = static_cast<int16_t>(value + Other.value);
      const bool APositive = !(value & 0x8000);
      const bool BPositive = !(Other.value & 0x8000);
      const bool RPositive = !(Result.value & 0x8000);
      if(APositive && BPositive && !RPositive)
        LogError("Number.h", "Short::operator+", "Detected overflow while adding values.");
      if(!APositive && !BPositive && RPositive)
        LogError("Number.h", "Short::operator+", "Detected underflow while adding values.");
      return Result;
    }
    Short operator- (const Short& Other) const noexcept{
      Short Result;
      Result.value = static_cast<int16_t>(value - Other.value);
      const bool APositive = !(value & 0x8000);
      const bool BPositive = (Other.value & 0x8000);
      const bool RPositive = !(Result.value & 0x8000);
      if(APositive && BPositive && !RPositive)
        LogError("Number.h", "Short::operator-", "Detected overflow while subtracting values.");
      if(!APositive && !BPositive && RPositive)
        LogError("Number.h", "Short::operator-", "Detected underflow while subtracting values.");
      return Result;
    }
    Short operator* (const Short& Other) const noexcept{
      Short Result;
      Result.value = static_cast<int16_t>(value * Other.value);
      if(value == min && Other.value == -1)
        LogError("Number.h", "Short::operator*", "Detected overflow while multiplying values.");
      else if(value != 0 && Other.value != 0 && Result.value / Other.value != value)
        LogError("Number.h", "Short::operator*", "Detected overflow while multiplying values.");
      return Result;
    }
    Short operator/ (const Short& Other) const noexcept{
      Short Result;
      if(Other.value == 0){
        LogError("Number.h", "Short::operator/", "Detected division by zero.");
        return Result;
      }
      if(value == min && Other.value == -1){
        LogError("Number.h", "Short::operator/", "Detected overflow while dividing values.");
        return Result;
      }
      Result.value = static_cast<int16_t>(value / Other.value);
      return Result;
    }
    Short operator% (const Short& Other) const noexcept{
      Short Result;
      if(Other.value == 0){
        LogError("Number.h", "Short::operator%", "Detected modulo by zero.");
        return Result;
      }
      Result.value = static_cast<int16_t>(value % Other.value);
      return Result;
    }
    Short operator- () const noexcept{
      if(value == min){
        LogError("Number.h", "Short::operator-", "Detected overflow while negating value.");
        return Short(max);
      }
      return Short(static_cast<int16_t>(-value));
    }
    Short& operator+= (const Short& Other) noexcept{ return *this = *this + Other; }
    Short& operator-= (const Short& Other) noexcept{ return *this = *this - Other; }
    Short& operator*= (const Short& Other) noexcept{ return *this = *this * Other; }
    Short& operator/= (const Short& Other) noexcept{ return *this = *this / Other; }
    Short& operator%= (const Short& Other) noexcept{ return *this = *this % Other; }
    Short& operator++ () noexcept{ return *this = *this + Short(int16_t(1)); }
    Short operator++ (int) noexcept{ Short Temp = *this; ++(*this); return Temp; }
    Short& operator-- () noexcept{ return *this = *this - Short(int16_t(1)); }
    Short operator-- (int) noexcept{ Short Temp = *this; --(*this); return Temp; }
    // --- Bitwise operators ---
    Short operator& (const Short& Other) const noexcept{ return Short(static_cast<int16_t>(value & Other.value)); }
    Short operator| (const Short& Other) const noexcept{ return Short(static_cast<int16_t>(value | Other.value)); }
    Short operator^ (const Short& Other) const noexcept{ return Short(static_cast<int16_t>(value ^ Other.value)); }
    Short operator~ () const noexcept{ return Short(static_cast<int16_t>(~value)); }
    Short operator<< (const Short& Shift) const noexcept{
      if(Shift.value < 0 || Shift.value >= bitLength){
        LogError("Number.h", "Short::operator<<", "Detected invalid shift amount.");
        return Short();
      }
      return Short(static_cast<int16_t>(value << Shift.value));
    }
    Short operator>> (const Short& Shift) const noexcept{
      if(Shift.value < 0 || Shift.value >= bitLength){
        LogError("Number.h", "Short::operator>>", "Detected invalid shift amount.");
        return Short();
      }
      return Short(static_cast<int16_t>(value >> Shift.value));
    }
    Short& operator&= (const Short& Other) noexcept{ return *this = *this & Other; }
    Short& operator|= (const Short& Other) noexcept{ return *this = *this | Other; }
    Short& operator^= (const Short& Other) noexcept{ return *this = *this ^ Other; }
    Short& operator<<= (const Short& Shift) noexcept{ return *this = *this << Shift; }
    Short& operator>>= (const Short& Shift) noexcept{ return *this = *this >> Shift; }
    // --- Comparison operators ---
    bool operator== (const Short& Other) const noexcept{ return value == Other.value; }
    bool operator!= (const Short& Other) const noexcept{ return value != Other.value; }
    bool operator<  (const Short& Other) const noexcept{ return value <  Other.value; }
    bool operator<= (const Short& Other) const noexcept{ return value <= Other.value; }
    bool operator>  (const Short& Other) const noexcept{ return value >  Other.value; }
    bool operator>= (const Short& Other) const noexcept{ return value >= Other.value; }
    // --- Other math ---
    template<typename E, std::enable_if_t<NumberDetail::IsOperand<E>, int> = 0>
    Short root(const E& Degree) const noexcept{
      if constexpr(NumberDetail::IsIntegerOperand<E>){
        const auto Raw = NumberDetail::RawOf(Degree);
        if(Raw > 0){
          if(value < 0 && Raw % 2 == 0){
            LogError("Number.h", "Short::root", "Detected negative value with even degree while computing root.");
            return Short();
          }
          const uint64_t Magnitude = value < 0 ? 0 - static_cast<uint64_t>(value) : static_cast<uint64_t>(value);
          const uint64_t Result = NumberDetail::UnsignedRoot(Magnitude, static_cast<uint64_t>(Raw));
          return Short(static_cast<int64_t>(value < 0 ? 0 - Result : Result));
        }
      }
      using D = NumberDetail::Dependent<Double, E>;
      return Short(D(*this).root(D(Degree)));
    }
    template<typename E, std::enable_if_t<NumberDetail::IsIntegerOperand<E>, int> = 0>
    Short pow(const E& Exponent) const noexcept{
      const auto Raw = NumberDetail::RawOf(Exponent);
      uint64_t Exp = Raw < 0 ? 0 - static_cast<uint64_t>(Raw) : static_cast<uint64_t>(Raw);
      Short Result = Short(int16_t(1));
      Short Current = *this;
      while(Exp > 0){
        if(Exp & 1)
          Result = Result * Current;
        Exp >>= 1;
        if(Exp > 0)
          Current = Current * Current;
      }
      if(Raw < 0)
        return Short(int16_t(1)) / Result;
      return Result;
    }
    // --- Casting operators ---
    explicit operator short() const noexcept{ return static_cast<short>(value); }
    explicit operator int() const noexcept{ return static_cast<int>(value); }
    explicit operator long() const noexcept{ return static_cast<long>(value); }
    explicit operator long long() const noexcept{ return static_cast<long long>(value); }
    explicit operator float() const noexcept{ return static_cast<float>(value); }
    explicit operator double() const noexcept{ return static_cast<double>(value); }
    explicit operator bool() const noexcept{ return value != 0; }
    // --- Input/Output operators ---
    friend std::istream& operator>> (std::istream& In, Short& Value) noexcept{
      int16_t Raw;
      In >> Raw;
      Value = Short(Raw);
      return In;
    }
    friend std::ostream& operator<< (std::ostream& Out, const Short& Value) noexcept{
      Out << Value.value;
      return Out;
    }
};

class Integer{
  private:
    int32_t value = 0;
  public:
    // --- Constant values ---
    static constexpr int32_t bitLength = 32;
    static constexpr int32_t min = INT32_MIN;
    static constexpr int32_t max = INT32_MAX;
    using numberTag = void;
    static constexpr bool isInteger = true;
    // --- Constructors ---
    constexpr Integer() noexcept : value(0) {}
    constexpr Integer(int32_t _value) noexcept : value(_value) {}
    template<typename T, typename = typename T::numberTag>
    Integer(const T& Other) noexcept : value(0){
      if constexpr(T::isInteger){
        value = static_cast<int32_t>(Other.raw());
        if(Other.raw() > max)
          LogError("Number.h", "Int(T)", "Detected overflow while converting value.");
        else if(Other.raw() < min)
          LogError("Number.h", "Int(T)", "Detected underflow while converting value.");
      } else {
        const auto Floored = std::floor(Other.raw());
        value = static_cast<int32_t>(Floored);
        if(Floored > static_cast<decltype(Floored)>(max))
          LogError("Number.h", "Int(T)", "Detected overflow while converting value.");
        else if(Floored < static_cast<decltype(Floored)>(min))
          LogError("Number.h", "Int(T)", "Detected underflow while converting value.");
      }
    }
    template<typename T, std::enable_if_t<NumberDetail::IsBuiltin<T>, int> = 0>
    constexpr Integer(T Other) noexcept : value(0){
      const NumberDetail::ConvertStatus Status = NumberDetail::Convert(Other, value);
      if(Status == NumberDetail::ConvertStatus::Overflow)
        LogError("Number.h", "Int(T)", "Detected overflow while converting value.");
      else if(Status == NumberDetail::ConvertStatus::Underflow)
        LogError("Number.h", "Int(T)", "Detected underflow while converting value.");
      else if(Status == NumberDetail::ConvertStatus::Invalid)
        LogError("Number.h", "Int(T)", "Detected invalid value while converting value.");
    }
    // --- Accessors ---
    constexpr int32_t raw() const noexcept{ return value; }
    // --- Arithmetic operators ---
    Integer operator+ (const Integer& Other) const noexcept{
      Integer Result;
      Result.value = static_cast<int32_t>(static_cast<uint32_t>(value) + static_cast<uint32_t>(Other.value));
      const bool APositive = !(value & 0x80000000);
      const bool BPositive = !(Other.value & 0x80000000);
      const bool RPositive = !(Result.value & 0x80000000);
      if(APositive && BPositive && !RPositive)
        LogError("Number.h", "Int::operator+", "Detected overflow while adding values.");
      if(!APositive && !BPositive && RPositive)
        LogError("Number.h", "Int::operator+", "Detected underflow while adding values.");
      return Result;
    }
    Integer operator- (const Integer& Other) const noexcept{
      Integer Result;
      Result.value = static_cast<int32_t>(static_cast<uint32_t>(value) - static_cast<uint32_t>(Other.value));
      const bool APositive = !(value & 0x80000000);
      const bool BPositive = (Other.value & 0x80000000);
      const bool RPositive = !(Result.value & 0x80000000);
      if(APositive && BPositive && !RPositive)
        LogError("Number.h", "Int::operator-", "Detected overflow while subtracting values.");
      if(!APositive && !BPositive && RPositive)
        LogError("Number.h", "Int::operator-", "Detected underflow while subtracting values.");
      return Result;
    }
    Integer operator* (const Integer& Other) const noexcept{
      Integer Result;
      Result.value = static_cast<int32_t>(static_cast<uint32_t>(value) * static_cast<uint32_t>(Other.value));
      if(value == min && Other.value == -1)
        LogError("Number.h", "Int::operator*", "Detected overflow while multiplying values.");
      else if(value != 0 && Other.value != 0 && Result.value / Other.value != value)
        LogError("Number.h", "Int::operator*", "Detected overflow while multiplying values.");
      return Result;
    }
    Integer operator/ (const Integer& Other) const noexcept{
      Integer Result;
      if(Other.value == 0){
        LogError("Number.h", "Int::operator/", "Detected division by zero.");
        return Result;
      }
      if(value == min && Other.value == -1){
        LogError("Number.h", "Int::operator/", "Detected overflow while dividing values.");
        return Result;
      }
      Result.value = value / Other.value;
      return Result;
    }
    Integer operator% (const Integer& Other) const noexcept{
      Integer Result;
      if(Other.value == 0){
        LogError("Number.h", "Int::operator%", "Detected modulo by zero.");
        return Result;
      }
      Result.value = value % Other.value;
      return Result;
    }
    Integer operator- () const noexcept{
      if(value == min){
        LogError("Number.h", "Int::operator-", "Detected overflow while negating value.");
        return Integer(max);
      }
      return Integer(-value);
    }
    Integer& operator+= (const Integer& Other) noexcept{ return *this = *this + Other; }
    Integer& operator-= (const Integer& Other) noexcept{ return *this = *this - Other; }
    Integer& operator*= (const Integer& Other) noexcept{ return *this = *this * Other; }
    Integer& operator/= (const Integer& Other) noexcept{ return *this = *this / Other; }
    Integer& operator%= (const Integer& Other) noexcept{ return *this = *this % Other; }
    Integer& operator++ () noexcept{ return *this = *this + Integer(1); }
    Integer operator++ (int) noexcept{ Integer Temp = *this; ++(*this); return Temp; }
    Integer& operator-- () noexcept{ return *this = *this - Integer(1); }
    Integer operator-- (int) noexcept{ Integer Temp = *this; --(*this); return Temp; }
    // --- Bitwise operators ---
    Integer operator& (const Integer& Other) const noexcept{ return Integer(value & Other.value); }
    Integer operator| (const Integer& Other) const noexcept{ return Integer(value | Other.value); }
    Integer operator^ (const Integer& Other) const noexcept{ return Integer(value ^ Other.value); }
    Integer operator~ () const noexcept{ return Integer(~value); }
    Integer operator<< (const Integer& Shift) const noexcept{
      if(Shift.value < 0 || Shift.value >= bitLength){
        LogError("Number.h", "Int::operator<<", "Detected invalid shift amount.");
        return Integer();
      }
      return Integer(static_cast<int32_t>(static_cast<uint32_t>(value) << Shift.value));
    }
    Integer operator>> (const Integer& Shift) const noexcept{
      if(Shift.value < 0 || Shift.value >= bitLength){
        LogError("Number.h", "Int::operator>>", "Detected invalid shift amount.");
        return Integer();
      }
      return Integer(value >> Shift.value);
    }
    Integer& operator&= (const Integer& Other) noexcept{ return *this = *this & Other; }
    Integer& operator|= (const Integer& Other) noexcept{ return *this = *this | Other; }
    Integer& operator^= (const Integer& Other) noexcept{ return *this = *this ^ Other; }
    Integer& operator<<= (const Integer& Shift) noexcept{ return *this = *this << Shift; }
    Integer& operator>>= (const Integer& Shift) noexcept{ return *this = *this >> Shift; }
    // --- Comparison operators ---
    bool operator== (const Integer& Other) const noexcept{ return value == Other.value; }
    bool operator!= (const Integer& Other) const noexcept{ return value != Other.value; }
    bool operator<  (const Integer& Other) const noexcept{ return value <  Other.value; }
    bool operator<= (const Integer& Other) const noexcept{ return value <= Other.value; }
    bool operator>  (const Integer& Other) const noexcept{ return value >  Other.value; }
    bool operator>= (const Integer& Other) const noexcept{ return value >= Other.value; }
    // --- Other math ---
    template<typename E, std::enable_if_t<NumberDetail::IsOperand<E>, int> = 0>
    Integer root(const E& Degree) const noexcept{
      if constexpr(NumberDetail::IsIntegerOperand<E>){
        const auto Raw = NumberDetail::RawOf(Degree);
        if(Raw > 0){
          if(value < 0 && Raw % 2 == 0){
            LogError("Number.h", "Int::root", "Detected negative value with even degree while computing root.");
            return Integer();
          }
          const uint64_t Magnitude = value < 0 ? 0 - static_cast<uint64_t>(value) : static_cast<uint64_t>(value);
          const uint64_t Result = NumberDetail::UnsignedRoot(Magnitude, static_cast<uint64_t>(Raw));
          return Integer(static_cast<int64_t>(value < 0 ? 0 - Result : Result));
        }
      }
      using D = NumberDetail::Dependent<Double, E>;
      return Integer(D(*this).root(D(Degree)));
    }
    template<typename E, std::enable_if_t<NumberDetail::IsIntegerOperand<E>, int> = 0>
    Integer pow(const E& Exponent) const noexcept{
      const auto Raw = NumberDetail::RawOf(Exponent);
      uint64_t Exp = Raw < 0 ? 0 - static_cast<uint64_t>(Raw) : static_cast<uint64_t>(Raw);
      Integer Result = Integer(1);
      Integer Current = *this;
      while(Exp > 0){
        if(Exp & 1)
          Result = Result * Current;
        Exp >>= 1;
        if(Exp > 0)
          Current = Current * Current;
      }
      if(Raw < 0)
        return Integer(1) / Result;
      return Result;
    }
    // --- Casting operators ---
    explicit operator short() const noexcept{ return static_cast<short>(value); }
    explicit operator int() const noexcept{ return static_cast<int>(value); }
    explicit operator long() const noexcept{ return static_cast<long>(value); }
    explicit operator long long() const noexcept{ return static_cast<long long>(value); }
    explicit operator float() const noexcept{ return static_cast<float>(value); }
    explicit operator double() const noexcept{ return static_cast<double>(value); }
    explicit operator bool() const noexcept{ return value != 0; }
    // --- Input/Output operators ---
    friend std::istream& operator>> (std::istream& In, Integer& Value) noexcept{
      int32_t Raw;
      In >> Raw;
      Value = Integer(Raw);
      return In;
    }
    friend std::ostream& operator<< (std::ostream& Out, const Integer& Value) noexcept{
      Out << Value.value;
      return Out;
    }
};

class Long{
  private:
    int64_t value = 0;
  public:
    // --- Constant values ---
    static constexpr int64_t bitLength = 64;
    static constexpr int64_t min = INT64_MIN;
    static constexpr int64_t max = INT64_MAX;
    using numberTag = void;
    static constexpr bool isInteger = true;
    // --- Constructors ---
    constexpr Long() noexcept : value(0) {}
    constexpr Long(int64_t _value) noexcept : value(_value) {}
    template<typename T, typename = typename T::numberTag>
    Long(const T& Other) noexcept : value(0){
      if constexpr(T::isInteger){
        value = static_cast<int64_t>(Other.raw());
      } else {
        const auto Floored = std::floor(Other.raw());
        value = static_cast<int64_t>(Floored);
        if(Floored > static_cast<decltype(Floored)>(max))
          LogError("Number.h", "Long(T)", "Detected overflow while converting value.");
        else if(Floored < static_cast<decltype(Floored)>(min))
          LogError("Number.h", "Long(T)", "Detected underflow while converting value.");
      }
    }
    template<typename T, std::enable_if_t<NumberDetail::IsBuiltin<T>, int> = 0>
    constexpr Long(T Other) noexcept : value(0){
      const NumberDetail::ConvertStatus Status = NumberDetail::Convert(Other, value);
      if(Status == NumberDetail::ConvertStatus::Overflow)
        LogError("Number.h", "Long(T)", "Detected overflow while converting value.");
      else if(Status == NumberDetail::ConvertStatus::Underflow)
        LogError("Number.h", "Long(T)", "Detected underflow while converting value.");
      else if(Status == NumberDetail::ConvertStatus::Invalid)
        LogError("Number.h", "Long(T)", "Detected invalid value while converting value.");
    }
    // --- Accessors ---
    constexpr int64_t raw() const noexcept{ return value; }
    // --- Arithmetic operators ---
    Long operator+ (const Long& Other) const noexcept{
      Long Result;
      Result.value = static_cast<int64_t>(static_cast<uint64_t>(value) + static_cast<uint64_t>(Other.value));
      const bool APositive = !(value & 0x8000000000000000LL);
      const bool BPositive = !(Other.value & 0x8000000000000000LL);
      const bool RPositive = !(Result.value & 0x8000000000000000LL);
      if(APositive && BPositive && !RPositive)
        LogError("Number.h", "Long::operator+", "Detected overflow while adding values.");
      if(!APositive && !BPositive && RPositive)
        LogError("Number.h", "Long::operator+", "Detected underflow while adding values.");
      return Result;
    }
    Long operator- (const Long& Other) const noexcept{
      Long Result;
      Result.value = static_cast<int64_t>(static_cast<uint64_t>(value) - static_cast<uint64_t>(Other.value));
      const bool APositive = !(value & 0x8000000000000000LL);
      const bool BPositive = (Other.value & 0x8000000000000000LL);
      const bool RPositive = !(Result.value & 0x8000000000000000LL);
      if(APositive && BPositive && !RPositive)
        LogError("Number.h", "Long::operator-", "Detected overflow while subtracting values.");
      if(!APositive && !BPositive && RPositive)
        LogError("Number.h", "Long::operator-", "Detected underflow while subtracting values.");
      return Result;
    }
    Long operator* (const Long& Other) const noexcept{
      Long Result;
      Result.value = static_cast<int64_t>(static_cast<uint64_t>(value) * static_cast<uint64_t>(Other.value));
      if(value == min && Other.value == -1)
        LogError("Number.h", "Long::operator*", "Detected overflow while multiplying values.");
      else if(value != 0 && Other.value != 0 && Result.value / Other.value != value)
        LogError("Number.h", "Long::operator*", "Detected overflow while multiplying values.");
      return Result;
    }
    Long operator/ (const Long& Other) const noexcept{
      Long Result;
      if(Other.value == 0){
        LogError("Number.h", "Long::operator/", "Detected division by zero.");
        return Result;
      }
      if(value == min && Other.value == -1){
        LogError("Number.h", "Long::operator/", "Detected overflow while dividing values.");
        return Result;
      }
      Result.value = value / Other.value;
      return Result;
    }
    Long operator% (const Long& Other) const noexcept{
      Long Result;
      if(Other.value == 0){
        LogError("Number.h", "Long::operator%", "Detected modulo by zero.");
        return Result;
      }
      Result.value = value % Other.value;
      return Result;
    }
    Long operator- () const noexcept{
      if(value == min){
        LogError("Number.h", "Long::operator-", "Detected overflow while negating value.");
        return Long(max);
      }
      return Long(-value);
    }
    Long& operator+= (const Long& Other) noexcept{ return *this = *this + Other; }
    Long& operator-= (const Long& Other) noexcept{ return *this = *this - Other; }
    Long& operator*= (const Long& Other) noexcept{ return *this = *this * Other; }
    Long& operator/= (const Long& Other) noexcept{ return *this = *this / Other; }
    Long& operator%= (const Long& Other) noexcept{ return *this = *this % Other; }
    Long& operator++ () noexcept{ return *this = *this + Long(int64_t(1)); }
    Long operator++ (int) noexcept{ Long Temp = *this; ++(*this); return Temp; }
    Long& operator-- () noexcept{ return *this = *this - Long(int64_t(1)); }
    Long operator-- (int) noexcept{ Long Temp = *this; --(*this); return Temp; }
    // --- Bitwise operators ---
    Long operator& (const Long& Other) const noexcept{ return Long(value & Other.value); }
    Long operator| (const Long& Other) const noexcept{ return Long(value | Other.value); }
    Long operator^ (const Long& Other) const noexcept{ return Long(value ^ Other.value); }
    Long operator~ () const noexcept{ return Long(~value); }
    Long operator<< (const Long& Shift) const noexcept{
      if(Shift.value < 0 || Shift.value >= bitLength){
        LogError("Number.h", "Long::operator<<", "Detected invalid shift amount.");
        return Long();
      }
      return Long(static_cast<int64_t>(static_cast<uint64_t>(value) << Shift.value));
    }
    Long operator>> (const Long& Shift) const noexcept{
      if(Shift.value < 0 || Shift.value >= bitLength){
        LogError("Number.h", "Long::operator>>", "Detected invalid shift amount.");
        return Long();
      }
      return Long(value >> Shift.value);
    }
    Long& operator&= (const Long& Other) noexcept{ return *this = *this & Other; }
    Long& operator|= (const Long& Other) noexcept{ return *this = *this | Other; }
    Long& operator^= (const Long& Other) noexcept{ return *this = *this ^ Other; }
    Long& operator<<= (const Long& Shift) noexcept{ return *this = *this << Shift; }
    Long& operator>>= (const Long& Shift) noexcept{ return *this = *this >> Shift; }
    // --- Comparison operators ---
    bool operator== (const Long& Other) const noexcept{ return value == Other.value; }
    bool operator!= (const Long& Other) const noexcept{ return value != Other.value; }
    bool operator<  (const Long& Other) const noexcept{ return value <  Other.value; }
    bool operator<= (const Long& Other) const noexcept{ return value <= Other.value; }
    bool operator>  (const Long& Other) const noexcept{ return value >  Other.value; }
    bool operator>= (const Long& Other) const noexcept{ return value >= Other.value; }
    // --- Other math ---
    template<typename E, std::enable_if_t<NumberDetail::IsOperand<E>, int> = 0>
    Long root(const E& Degree) const noexcept{
      if constexpr(NumberDetail::IsIntegerOperand<E>){
        const auto Raw = NumberDetail::RawOf(Degree);
        if(Raw > 0){
          if(value < 0 && Raw % 2 == 0){
            LogError("Number.h", "Long::root", "Detected negative value with even degree while computing root.");
            return Long();
          }
          const uint64_t Magnitude = value < 0 ? 0 - static_cast<uint64_t>(value) : static_cast<uint64_t>(value);
          const uint64_t Result = NumberDetail::UnsignedRoot(Magnitude, static_cast<uint64_t>(Raw));
          return Long(static_cast<int64_t>(value < 0 ? 0 - Result : Result));
        }
      }
      using D = NumberDetail::Dependent<Double, E>;
      return Long(D(*this).root(D(Degree)));
    }
    template<typename E, std::enable_if_t<NumberDetail::IsIntegerOperand<E>, int> = 0>
    Long pow(const E& Exponent) const noexcept{
      const auto Raw = NumberDetail::RawOf(Exponent);
      uint64_t Exp = Raw < 0 ? 0 - static_cast<uint64_t>(Raw) : static_cast<uint64_t>(Raw);
      Long Result = Long(int64_t(1));
      Long Current = *this;
      while(Exp > 0){
        if(Exp & 1)
          Result = Result * Current;
        Exp >>= 1;
        if(Exp > 0)
          Current = Current * Current;
      }
      if(Raw < 0)
        return Long(int64_t(1)) / Result;
      return Result;
    }
    // --- Casting operators ---
    explicit operator short() const noexcept{ return static_cast<short>(value); }
    explicit operator int() const noexcept{ return static_cast<int>(value); }
    explicit operator long() const noexcept{ return static_cast<long>(value); }
    explicit operator long long() const noexcept{ return static_cast<long long>(value); }
    explicit operator float() const noexcept{ return static_cast<float>(value); }
    explicit operator double() const noexcept{ return static_cast<double>(value); }
    explicit operator bool() const noexcept{ return value != 0; }
    // --- Input/Output operators ---
    friend std::istream& operator>> (std::istream& In, Long& Value) noexcept{
      int64_t Raw;
      In >> Raw;
      Value = Long(Raw);
      return In;
    }
    friend std::ostream& operator<< (std::ostream& Out, const Long& Value) noexcept{
      Out << Value.value;
      return Out;
    }
};

class Float{
  private:
    float value = 0.0f;
  public:
    // --- Constant values ---
    static constexpr int16_t bitLength = 32;
    static constexpr float min = -std::numeric_limits<float>::max();
    static constexpr float max = std::numeric_limits<float>::max();
    using numberTag = void;
    static constexpr bool isInteger = false;
    // --- Constructors ---
    constexpr Float() noexcept : value(0.0f) {}
    constexpr Float(float _value) noexcept : value(_value) {}
    template<typename T, typename = typename T::numberTag>
    Float(const T& Other) noexcept : value(0.0f){
      if constexpr(T::isInteger){
        value = static_cast<float>(Other.raw());
      } else {
        value = static_cast<float>(Other.raw());
        if(Other.raw() > static_cast<double>(max))
          LogError("Number.h", "Float(T)", "Detected overflow while converting value.");
        else if(Other.raw() < static_cast<double>(min))
          LogError("Number.h", "Float(T)", "Detected underflow while converting value.");
      }
    }
    template<typename T, std::enable_if_t<NumberDetail::IsBuiltin<T>, int> = 0>
    constexpr Float(T Other) noexcept : value(0){
      const NumberDetail::ConvertStatus Status = NumberDetail::Convert(Other, value);
      if(Status == NumberDetail::ConvertStatus::Overflow)
        LogError("Number.h", "Float(T)", "Detected overflow while converting value.");
      else if(Status == NumberDetail::ConvertStatus::Underflow)
        LogError("Number.h", "Float(T)", "Detected underflow while converting value.");
      else if(Status == NumberDetail::ConvertStatus::Invalid)
        LogError("Number.h", "Float(T)", "Detected invalid value while converting value.");
    }
    // --- Accessors ---
    constexpr float raw() const noexcept{ return value; }
    // --- Arithmetic operators ---
    Float operator+ (const Float& Other) const noexcept{ return Float(value + Other.value); }
    Float operator- (const Float& Other) const noexcept{ return Float(value - Other.value); }
    Float operator* (const Float& Other) const noexcept{ return Float(value * Other.value); }
    Float operator/ (const Float& Other) const noexcept{
      if(Other.value == 0.0f){
        LogError("Number.h", "Float::operator/", "Detected division by zero.");
        return Float();
      }
      return Float(value / Other.value);
    }
    Float operator- () const noexcept{ return Float(-value); }
    Float& operator+= (const Float& Other) noexcept{ return *this = *this + Other; }
    Float& operator-= (const Float& Other) noexcept{ return *this = *this - Other; }
    Float& operator*= (const Float& Other) noexcept{ return *this = *this * Other; }
    Float& operator/= (const Float& Other) noexcept{ return *this = *this / Other; }
    Float& operator++ () noexcept{ return *this = *this + Float(1.0f); }
    Float operator++ (int) noexcept{ Float Temp = *this; ++(*this); return Temp; }
    Float& operator-- () noexcept{ return *this = *this - Float(1.0f); }
    Float operator-- (int) noexcept{ Float Temp = *this; --(*this); return Temp; }
    // --- Comparison operators ---
    bool operator== (const Float& Other) const noexcept{ return value == Other.value; }
    bool operator!= (const Float& Other) const noexcept{ return value != Other.value; }
    bool operator<  (const Float& Other) const noexcept{ return value <  Other.value; }
    bool operator<= (const Float& Other) const noexcept{ return value <= Other.value; }
    bool operator>  (const Float& Other) const noexcept{ return value >  Other.value; }
    bool operator>= (const Float& Other) const noexcept{ return value >= Other.value; }
    // --- Other math ---
    template<typename E, std::enable_if_t<NumberDetail::IsOperand<E>, int> = 0>
    Float root(const E& Degree) const noexcept{
      NumberDetail::RootStatus Status = NumberDetail::RootStatus::Ok;
      const float Result = NumberDetail::FloatRoot(value, static_cast<float>(NumberDetail::RawOf(Degree)), Status);
      if(Status == NumberDetail::RootStatus::ZeroDegree)
        LogError("Number.h", "Float::root", "Detected zero degree while computing root.");
      else if(Status == NumberDetail::RootStatus::NegativeValue)
        LogError("Number.h", "Float::root", "Detected negative value with even or fractional degree while computing root.");
      return Float(Result);
    }
    template<typename E, std::enable_if_t<NumberDetail::IsIntegerOperand<E>, int> = 0>
    Float pow(const E& Exponent) const noexcept{
      const auto Raw = NumberDetail::RawOf(Exponent);
      uint64_t Exp = Raw < 0 ? 0 - static_cast<uint64_t>(Raw) : static_cast<uint64_t>(Raw);
      Float Result = Float(1.0f);
      Float Current = *this;
      while(Exp > 0){
        if(Exp & 1)
          Result = Result * Current;
        Exp >>= 1;
        if(Exp > 0)
          Current = Current * Current;
      }
      if(Raw < 0)
        return Float(1.0f) / Result;
      return Result;
    }
    // --- Casting operators ---
    explicit operator short() const noexcept{ return static_cast<short>(value); }
    explicit operator int() const noexcept{ return static_cast<int>(value); }
    explicit operator long() const noexcept{ return static_cast<long>(value); }
    explicit operator long long() const noexcept{ return static_cast<long long>(value); }
    explicit operator float() const noexcept{ return static_cast<float>(value); }
    explicit operator double() const noexcept{ return static_cast<double>(value); }
    explicit operator bool() const noexcept{ return value != 0; }
    // --- Input/Output operators ---
    friend std::istream& operator>> (std::istream& In, Float& Value) noexcept{
      float Raw;
      In >> Raw;
      Value = Float(Raw);
      return In;
    }
    friend std::ostream& operator<< (std::ostream& Out, const Float& Value) noexcept{
      Out << Value.value;
      return Out;
    }
};

class Double{
  private:
    double value = 0.0;
  public:
    // --- Constant values ---
    static constexpr int16_t bitLength = 64;
    static constexpr double min = -std::numeric_limits<double>::max();
    static constexpr double max = std::numeric_limits<double>::max();
    using numberTag = void;
    static constexpr bool isInteger = false;
    // --- Constructors ---
    constexpr Double() noexcept : value(0.0) {}
    constexpr Double(double _value) noexcept : value(_value) {}
    template<typename T, typename = typename T::numberTag>
    Double(const T& Other) noexcept : value(static_cast<double>(Other.raw())) {}
    // --- Accessors ---
    constexpr double raw() const noexcept{ return value; }
    // --- Arithmetic operators ---
    Double operator+ (const Double& Other) const noexcept{ return Double(value + Other.value); }
    Double operator- (const Double& Other) const noexcept{ return Double(value - Other.value); }
    Double operator* (const Double& Other) const noexcept{ return Double(value * Other.value); }
    Double operator/ (const Double& Other) const noexcept{
      if(Other.value == 0.0){
        LogError("Number.h", "Double::operator/", "Detected division by zero.");
        return Double();
      }
      return Double(value / Other.value);
    }
    Double operator- () const noexcept{ return Double(-value); }
    Double& operator+= (const Double& Other) noexcept{ return *this = *this + Other; }
    Double& operator-= (const Double& Other) noexcept{ return *this = *this - Other; }
    Double& operator*= (const Double& Other) noexcept{ return *this = *this * Other; }
    Double& operator/= (const Double& Other) noexcept{ return *this = *this / Other; }
    Double& operator++ () noexcept{ return *this = *this + Double(1.0); }
    Double operator++ (int) noexcept{ Double Temp = *this; ++(*this); return Temp; }
    Double& operator-- () noexcept{ return *this = *this - Double(1.0); }
    Double operator-- (int) noexcept{ Double Temp = *this; --(*this); return Temp; }
    // --- Comparison operators ---
    bool operator== (const Double& Other) const noexcept{ return value == Other.value; }
    bool operator!= (const Double& Other) const noexcept{ return value != Other.value; }
    bool operator<  (const Double& Other) const noexcept{ return value <  Other.value; }
    bool operator<= (const Double& Other) const noexcept{ return value <= Other.value; }
    bool operator>  (const Double& Other) const noexcept{ return value >  Other.value; }
    bool operator>= (const Double& Other) const noexcept{ return value >= Other.value; }
    // --- Other math ---
    template<typename E, std::enable_if_t<NumberDetail::IsOperand<E>, int> = 0>
    Double root(const E& Degree) const noexcept{
      NumberDetail::RootStatus Status = NumberDetail::RootStatus::Ok;
      const double Result = NumberDetail::FloatRoot(value, static_cast<double>(NumberDetail::RawOf(Degree)), Status);
      if(Status == NumberDetail::RootStatus::ZeroDegree)
        LogError("Number.h", "Double::root", "Detected zero degree while computing root.");
      else if(Status == NumberDetail::RootStatus::NegativeValue)
        LogError("Number.h", "Double::root", "Detected negative value with even or fractional degree while computing root.");
      return Double(Result);
    }
    template<typename E, std::enable_if_t<NumberDetail::IsIntegerOperand<E>, int> = 0>
    Double pow(const E& Exponent) const noexcept{
      const auto Raw = NumberDetail::RawOf(Exponent);
      uint64_t Exp = Raw < 0 ? 0 - static_cast<uint64_t>(Raw) : static_cast<uint64_t>(Raw);
      Double Result = Double(1.0);
      Double Current = *this;
      while(Exp > 0){
        if(Exp & 1)
          Result = Result * Current;
        Exp >>= 1;
        if(Exp > 0)
          Current = Current * Current;
      }
      if(Raw < 0)
        return Double(1.0) / Result;
      return Result;
    }
    // --- Casting operators ---
    explicit operator short() const noexcept{ return static_cast<short>(value); }
    explicit operator int() const noexcept{ return static_cast<int>(value); }
    explicit operator long() const noexcept{ return static_cast<long>(value); }
    explicit operator long long() const noexcept{ return static_cast<long long>(value); }
    explicit operator float() const noexcept{ return static_cast<float>(value); }
    explicit operator double() const noexcept{ return static_cast<double>(value); }
    explicit operator bool() const noexcept{ return value != 0; }
    // --- Input/Output operators ---
    friend std::istream& operator>> (std::istream& In, Double& Value) noexcept{
      double Raw;
      In >> Raw;
      Value = Double(Raw);
      return In;
    }
    friend std::ostream& operator<< (std::ostream& Out, const Double& Value) noexcept{
      Out << Value.value;
      return Out;
    }
};

// --- Operators between different number types and standard types ---
// The result has the larger of the two types (Short < Int < Long < Float < Double),
// the same way the standard arithmetic conversions work.
// Operators between two values of the same number type are the members above.
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixed<A, B>, int> = 0>
NumberDetail::Common<A, B> operator+ (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) + C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixed<A, B>, int> = 0>
NumberDetail::Common<A, B> operator- (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) - C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixed<A, B>, int> = 0>
NumberDetail::Common<A, B> operator* (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) * C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixed<A, B>, int> = 0>
NumberDetail::Common<A, B> operator/ (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) / C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixedInteger<A, B>, int> = 0>
NumberDetail::Common<A, B> operator% (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) % C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixedInteger<A, B>, int> = 0>
NumberDetail::Common<A, B> operator& (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) & C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixedInteger<A, B>, int> = 0>
NumberDetail::Common<A, B> operator| (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) | C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixedInteger<A, B>, int> = 0>
NumberDetail::Common<A, B> operator^ (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) ^ C(Right);
}
// --- Compound assignment: computed in the larger type, then converted back to the left type ---
template<typename A, typename B, std::enable_if_t<NumberDetail::IsCompound<A, B>, int> = 0>
A& operator+= (A& Left, const B& Right) noexcept{ return Left = A(Left + Right); }
template<typename A, typename B, std::enable_if_t<NumberDetail::IsCompound<A, B>, int> = 0>
A& operator-= (A& Left, const B& Right) noexcept{ return Left = A(Left - Right); }
template<typename A, typename B, std::enable_if_t<NumberDetail::IsCompound<A, B>, int> = 0>
A& operator*= (A& Left, const B& Right) noexcept{ return Left = A(Left * Right); }
template<typename A, typename B, std::enable_if_t<NumberDetail::IsCompound<A, B>, int> = 0>
A& operator/= (A& Left, const B& Right) noexcept{ return Left = A(Left / Right); }
template<typename A, typename B, std::enable_if_t<NumberDetail::IsCompoundInteger<A, B>, int> = 0>
A& operator%= (A& Left, const B& Right) noexcept{ return Left = A(Left % Right); }
template<typename A, typename B, std::enable_if_t<NumberDetail::IsCompoundInteger<A, B>, int> = 0>
A& operator&= (A& Left, const B& Right) noexcept{ return Left = A(Left & Right); }
template<typename A, typename B, std::enable_if_t<NumberDetail::IsCompoundInteger<A, B>, int> = 0>
A& operator|= (A& Left, const B& Right) noexcept{ return Left = A(Left | Right); }
template<typename A, typename B, std::enable_if_t<NumberDetail::IsCompoundInteger<A, B>, int> = 0>
A& operator^= (A& Left, const B& Right) noexcept{ return Left = A(Left ^ Right); }
// --- Comparison operators ---
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixed<A, B>, int> = 0>
bool operator== (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) == C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixed<A, B>, int> = 0>
bool operator!= (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) != C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixed<A, B>, int> = 0>
bool operator<  (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) <  C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixed<A, B>, int> = 0>
bool operator<= (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) <= C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixed<A, B>, int> = 0>
bool operator>  (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) >  C(Right);
}
template<typename A, typename B, std::enable_if_t<NumberDetail::IsMixed<A, B>, int> = 0>
bool operator>= (const A& Left, const B& Right) noexcept{
  using C = NumberDetail::Common<A, B>;
  return C(Left) >= C(Right);
}
