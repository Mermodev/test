#pragma once

#include "Debug.h"
#include <cstdint>
#include <cmath>
#include <limits>
#include <iostream>

class Short;
class Int;
class Long;
class Float;
class Double;

class Short{
  private:
    int16_t value = 0;
  public:
    // --- Constant values ---
    static constexpr int16_t BitLength = 16;
    static constexpr int16_t Min = -32768;
    static constexpr int16_t Max = 32767;
    using NumberTag = void;
    static constexpr bool IsInteger = true;
    // --- Constructors ---
    constexpr Short() noexcept : value(0) {}
    constexpr Short(int16_t _value) noexcept : value(_value) {}
    template<typename T, typename = typename T::NumberTag>
    Short(const T& Other) noexcept : value(0){
      if constexpr(T::IsInteger){
        value = static_cast<int16_t>(Other.Raw());
        if(Other.Raw() > Max)
          LogError("Number.h", "Short(T)", "Detected overflow while converting value.");
        else if(Other.Raw() < Min)
          LogError("Number.h", "Short(T)", "Detected underflow while converting value.");
      } else {
        const auto Floored = std::floor(Other.Raw());
        value = static_cast<int16_t>(Floored);
        if(Floored > static_cast<decltype(Floored)>(Max))
          LogError("Number.h", "Short(T)", "Detected overflow while converting value.");
        else if(Floored < static_cast<decltype(Floored)>(Min))
          LogError("Number.h", "Short(T)", "Detected underflow while converting value.");
      }
    }
    // --- Accessors ---
    constexpr int16_t Raw() const noexcept{ return value; }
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
      if(value == Min && Other.value == -1)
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
      if(value == Min && Other.value == -1){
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
      if(value == Min){
        LogError("Number.h", "Short::operator-", "Detected overflow while negating value.");
        return Short(Max);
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
      if(Shift.value < 0 || Shift.value >= BitLength){
        LogError("Number.h", "Short::operator<<", "Detected invalid shift amount.");
        return Short();
      }
      return Short(static_cast<int16_t>(value << Shift.value));
    }
    Short operator>> (const Short& Shift) const noexcept{
      if(Shift.value < 0 || Shift.value >= BitLength){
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
    Short abs() const noexcept{
      if(value == Min){
        LogError("Number.h", "Short::abs", "Detected overflow while computing absolute value.");
        return Short(Max);
      }
      return value < 0 ? Short(static_cast<int16_t>(-value)) : *this;
    }
    Short gcd(Short Other) const noexcept{
      Short A = abs();
      Short B = Other.abs();
      while(B.Raw() != 0){
        Short Temp = A % B;
        A = B;
        B = Temp;
      }
      return A;
    }
    Short lcm(const Short& Other) const noexcept{
      if(value == 0 || Other.value == 0)
        return Short(int16_t(0));
      const Short Quotient = *this / gcd(Other);
      Short Result;
      Result.value = static_cast<int16_t>(Quotient.value * Other.value);
      if(Quotient.value == Min && Other.value == -1)
        LogError("Number.h", "Short::lcm", "Detected overflow while computing lcm.");
      else if(Quotient.value != 0 && Other.value != 0 && Result.value / Other.value != Quotient.value)
        LogError("Number.h", "Short::lcm", "Detected overflow while computing lcm.");
      return Result;
    }
    template<typename D = Double>
    Short sqrt() const noexcept{ return Short(D(*this).sqrt()); }
    template<typename D = Double>
    Short root(const D& Exponent) const noexcept{ return Short(D(*this).root(D(Exponent))); }
    template<typename E = Long>
    Short pow(const E& Exponent) const noexcept{
      if(Exponent.Raw() < 0)
        return Short(int16_t(1)) / pow(-Exponent);
      Short Result(int16_t(1));
      Short Current = *this;
      auto Exp = Exponent.Raw();
      while(Exp > 0){
        if(Exp & 1)
          Result = Result * Current;
        Exp >>= 1;
        if(Exp > 0)
          Current = Current * Current;
      }
      return Result;
    }
    // --- Casting operators ---
    explicit operator short() const noexcept{ return static_cast<short>(value); }
    explicit operator int() const noexcept{ return static_cast<int>(value); }
    explicit operator long long() const noexcept{ return static_cast<long long>(value); }
    explicit operator float() const noexcept{ return static_cast<float>(value); }
    explicit operator double() const noexcept{ return static_cast<double>(value); }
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

class Int{
  private:
    int32_t value = 0;
  public:
    // --- Constant values ---
    static constexpr int32_t BitLength = 32;
    static constexpr int32_t Min = INT32_MIN;
    static constexpr int32_t Max = INT32_MAX;
    using NumberTag = void;
    static constexpr bool IsInteger = true;
    // --- Constructors ---
    constexpr Int() noexcept : value(0) {}
    constexpr Int(int32_t _value) noexcept : value(_value) {}
    template<typename T, typename = typename T::NumberTag>
    Int(const T& Other) noexcept : value(0){
      if constexpr(T::IsInteger){
        value = static_cast<int32_t>(Other.Raw());
        if(Other.Raw() > Max)
          LogError("Number.h", "Int(T)", "Detected overflow while converting value.");
        else if(Other.Raw() < Min)
          LogError("Number.h", "Int(T)", "Detected underflow while converting value.");
      } else {
        const auto Floored = std::floor(Other.Raw());
        value = static_cast<int32_t>(Floored);
        if(Floored > static_cast<decltype(Floored)>(Max))
          LogError("Number.h", "Int(T)", "Detected overflow while converting value.");
        else if(Floored < static_cast<decltype(Floored)>(Min))
          LogError("Number.h", "Int(T)", "Detected underflow while converting value.");
      }
    }
    // --- Accessors ---
    constexpr int32_t Raw() const noexcept{ return value; }
    // --- Arithmetic operators ---
    Int operator+ (const Int& Other) const noexcept{
      Int Result;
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
    Int operator- (const Int& Other) const noexcept{
      Int Result;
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
    Int operator* (const Int& Other) const noexcept{
      Int Result;
      Result.value = static_cast<int32_t>(static_cast<uint32_t>(value) * static_cast<uint32_t>(Other.value));
      if(value == Min && Other.value == -1)
        LogError("Number.h", "Int::operator*", "Detected overflow while multiplying values.");
      else if(value != 0 && Other.value != 0 && Result.value / Other.value != value)
        LogError("Number.h", "Int::operator*", "Detected overflow while multiplying values.");
      return Result;
    }
    Int operator/ (const Int& Other) const noexcept{
      Int Result;
      if(Other.value == 0){
        LogError("Number.h", "Int::operator/", "Detected division by zero.");
        return Result;
      }
      if(value == Min && Other.value == -1){
        LogError("Number.h", "Int::operator/", "Detected overflow while dividing values.");
        return Result;
      }
      Result.value = value / Other.value;
      return Result;
    }
    Int operator% (const Int& Other) const noexcept{
      Int Result;
      if(Other.value == 0){
        LogError("Number.h", "Int::operator%", "Detected modulo by zero.");
        return Result;
      }
      Result.value = value % Other.value;
      return Result;
    }
    Int operator- () const noexcept{
      if(value == Min){
        LogError("Number.h", "Int::operator-", "Detected overflow while negating value.");
        return Int(Max);
      }
      return Int(-value);
    }
    Int& operator+= (const Int& Other) noexcept{ return *this = *this + Other; }
    Int& operator-= (const Int& Other) noexcept{ return *this = *this - Other; }
    Int& operator*= (const Int& Other) noexcept{ return *this = *this * Other; }
    Int& operator/= (const Int& Other) noexcept{ return *this = *this / Other; }
    Int& operator%= (const Int& Other) noexcept{ return *this = *this % Other; }
    Int& operator++ () noexcept{ return *this = *this + Int(1); }
    Int operator++ (int) noexcept{ Int Temp = *this; ++(*this); return Temp; }
    Int& operator-- () noexcept{ return *this = *this - Int(1); }
    Int operator-- (int) noexcept{ Int Temp = *this; --(*this); return Temp; }
    // --- Bitwise operators ---
    Int operator& (const Int& Other) const noexcept{ return Int(value & Other.value); }
    Int operator| (const Int& Other) const noexcept{ return Int(value | Other.value); }
    Int operator^ (const Int& Other) const noexcept{ return Int(value ^ Other.value); }
    Int operator~ () const noexcept{ return Int(~value); }
    Int operator<< (const Int& Shift) const noexcept{
      if(Shift.value < 0 || Shift.value >= BitLength){
        LogError("Number.h", "Int::operator<<", "Detected invalid shift amount.");
        return Int();
      }
      return Int(static_cast<int32_t>(static_cast<uint32_t>(value) << Shift.value));
    }
    Int operator>> (const Int& Shift) const noexcept{
      if(Shift.value < 0 || Shift.value >= BitLength){
        LogError("Number.h", "Int::operator>>", "Detected invalid shift amount.");
        return Int();
      }
      return Int(value >> Shift.value);
    }
    Int& operator&= (const Int& Other) noexcept{ return *this = *this & Other; }
    Int& operator|= (const Int& Other) noexcept{ return *this = *this | Other; }
    Int& operator^= (const Int& Other) noexcept{ return *this = *this ^ Other; }
    Int& operator<<= (const Int& Shift) noexcept{ return *this = *this << Shift; }
    Int& operator>>= (const Int& Shift) noexcept{ return *this = *this >> Shift; }
    // --- Comparison operators ---
    bool operator== (const Int& Other) const noexcept{ return value == Other.value; }
    bool operator!= (const Int& Other) const noexcept{ return value != Other.value; }
    bool operator<  (const Int& Other) const noexcept{ return value <  Other.value; }
    bool operator<= (const Int& Other) const noexcept{ return value <= Other.value; }
    bool operator>  (const Int& Other) const noexcept{ return value >  Other.value; }
    bool operator>= (const Int& Other) const noexcept{ return value >= Other.value; }
    // --- Other math ---
    Int abs() const noexcept{
      if(value == Min){
        LogError("Number.h", "Int::abs", "Detected overflow while computing absolute value.");
        return Int(Max);
      }
      return value < 0 ? Int(-value) : *this;
    }
    Int gcd(Int Other) const noexcept{
      Int A = abs();
      Int B = Other.abs();
      while(B.Raw() != 0){
        Int Temp = A % B;
        A = B;
        B = Temp;
      }
      return A;
    }
    Int lcm(const Int& Other) const noexcept{
      if(value == 0 || Other.value == 0)
        return Int(0);
      const Int Quotient = *this / gcd(Other);
      Int Result;
      Result.value = static_cast<int32_t>(static_cast<uint32_t>(Quotient.value) * static_cast<uint32_t>(Other.value));
      if(Quotient.value == Min && Other.value == -1)
        LogError("Number.h", "Int::lcm", "Detected overflow while computing lcm.");
      else if(Quotient.value != 0 && Other.value != 0 && Result.value / Other.value != Quotient.value)
        LogError("Number.h", "Int::lcm", "Detected overflow while computing lcm.");
      return Result;
    }
    template<typename D = Double>
    Int sqrt() const noexcept{ return Int(D(*this).sqrt()); }
    template<typename D = Double>
    Int root(const D& Exponent) const noexcept{ return Int(D(*this).root(D(Exponent))); }
    template<typename E = Long>
    Int pow(const E& Exponent) const noexcept{
      if(Exponent.Raw() < 0)
        return Int(1) / pow(-Exponent);
      Int Result(1);
      Int Current = *this;
      auto Exp = Exponent.Raw();
      while(Exp > 0){
        if(Exp & 1)
          Result = Result * Current;
        Exp >>= 1;
        if(Exp > 0)
          Current = Current * Current;
      }
      return Result;
    }
    // --- Casting operators ---
    explicit operator short() const noexcept{ return static_cast<short>(value); }
    explicit operator int() const noexcept{ return static_cast<int>(value); }
    explicit operator long long() const noexcept{ return static_cast<long long>(value); }
    explicit operator float() const noexcept{ return static_cast<float>(value); }
    explicit operator double() const noexcept{ return static_cast<double>(value); }
    // --- Input/Output operators ---
    friend std::istream& operator>> (std::istream& In, Int& Value) noexcept{
      int32_t Raw;
      In >> Raw;
      Value = Int(Raw);
      return In;
    }
    friend std::ostream& operator<< (std::ostream& Out, const Int& Value) noexcept{
      Out << Value.value;
      return Out;
    }
};

class Long{
  private:
    int64_t value = 0;
  public:
    // --- Constant values ---
    static constexpr int64_t BitLength = 64;
    static constexpr int64_t Min = INT64_MIN;
    static constexpr int64_t Max = INT64_MAX;
    using NumberTag = void;
    static constexpr bool IsInteger = true;
    // --- Constructors ---
    constexpr Long() noexcept : value(0) {}
    constexpr Long(int64_t _value) noexcept : value(_value) {}
    template<typename T, typename = typename T::NumberTag>
    Long(const T& Other) noexcept : value(0){
      if constexpr(T::IsInteger){
        value = static_cast<int64_t>(Other.Raw());
      } else {
        const auto Floored = std::floor(Other.Raw());
        value = static_cast<int64_t>(Floored);
        if(Floored > static_cast<decltype(Floored)>(Max))
          LogError("Number.h", "Long(T)", "Detected overflow while converting value.");
        else if(Floored < static_cast<decltype(Floored)>(Min))
          LogError("Number.h", "Long(T)", "Detected underflow while converting value.");
      }
    }
    // --- Accessors ---
    constexpr int64_t Raw() const noexcept{ return value; }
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
      if(value == Min && Other.value == -1)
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
      if(value == Min && Other.value == -1){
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
      if(value == Min){
        LogError("Number.h", "Long::operator-", "Detected overflow while negating value.");
        return Long(Max);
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
      if(Shift.value < 0 || Shift.value >= BitLength){
        LogError("Number.h", "Long::operator<<", "Detected invalid shift amount.");
        return Long();
      }
      return Long(static_cast<int64_t>(static_cast<uint64_t>(value) << Shift.value));
    }
    Long operator>> (const Long& Shift) const noexcept{
      if(Shift.value < 0 || Shift.value >= BitLength){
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
    Long abs() const noexcept{
      if(value == Min){
        LogError("Number.h", "Long::abs", "Detected overflow while computing absolute value.");
        return Long(Max);
      }
      return value < 0 ? Long(-value) : *this;
    }
    Long gcd(Long Other) const noexcept{
      Long A = abs();
      Long B = Other.abs();
      while(B.Raw() != 0){
        Long Temp = A % B;
        A = B;
        B = Temp;
      }
      return A;
    }
    Long lcm(const Long& Other) const noexcept{
      if(value == 0 || Other.value == 0)
        return Long(int64_t(0));
      const Long Quotient = *this / gcd(Other);
      Long Result;
      Result.value = static_cast<int64_t>(static_cast<uint64_t>(Quotient.value) * static_cast<uint64_t>(Other.value));
      if(Quotient.value == Min && Other.value == -1)
        LogError("Number.h", "Long::lcm", "Detected overflow while computing lcm.");
      else if(Quotient.value != 0 && Other.value != 0 && Result.value / Other.value != Quotient.value)
        LogError("Number.h", "Long::lcm", "Detected overflow while computing lcm.");
      return Result;
    }
    template<typename D = Double>
    Long sqrt() const noexcept{ return Long(D(*this).sqrt()); }
    template<typename D = Double>
    Long root(const D& Exponent) const noexcept{ return Long(D(*this).root(D(Exponent))); }
    template<typename E = Long>
    Long pow(const E& Exponent) const noexcept{
      if(Exponent.Raw() < 0)
        return Long(int64_t(1)) / pow(-Exponent);
      Long Result(int64_t(1));
      Long Current = *this;
      auto Exp = Exponent.Raw();
      while(Exp > 0){
        if(Exp & 1)
          Result = Result * Current;
        Exp >>= 1;
        if(Exp > 0)
          Current = Current * Current;
      }
      return Result;
    }
    // --- Casting operators ---
    explicit operator short() const noexcept{ return static_cast<short>(value); }
    explicit operator int() const noexcept{ return static_cast<int>(value); }
    explicit operator long long() const noexcept{ return static_cast<long long>(value); }
    explicit operator float() const noexcept{ return static_cast<float>(value); }
    explicit operator double() const noexcept{ return static_cast<double>(value); }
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
    static constexpr int16_t BitLength = 32;
    static constexpr float Min = -std::numeric_limits<float>::max();
    static constexpr float Max = std::numeric_limits<float>::max();
    using NumberTag = void;
    static constexpr bool IsInteger = false;
    // --- Constructors ---
    constexpr Float() noexcept : value(0.0f) {}
    constexpr Float(float _value) noexcept : value(_value) {}
    template<typename T, typename = typename T::NumberTag>
    Float(const T& Other) noexcept : value(0.0f){
      if constexpr(T::IsInteger){
        value = static_cast<float>(Other.Raw());
      } else {
        value = static_cast<float>(Other.Raw());
        if(Other.Raw() > static_cast<double>(Max))
          LogError("Number.h", "Float(T)", "Detected overflow while converting value.");
        else if(Other.Raw() < static_cast<double>(Min))
          LogError("Number.h", "Float(T)", "Detected underflow while converting value.");
      }
    }
    // --- Accessors ---
    constexpr float Raw() const noexcept{ return value; }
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
    Float abs() const noexcept{ return value < 0.0f ? Float(-value) : *this; }
    template<typename D = Double>
    Float sqrt() const noexcept{ return Float(D(*this).sqrt()); }
    template<typename D = Double>
    Float root(const D& Exponent) const noexcept{ return Float(D(*this).root(D(Exponent))); }
    template<typename E = Long>
    Float pow(const E& Exponent) const noexcept{
      if(Exponent.Raw() < 0)
        return Float(1.0f) / pow(-Exponent);
      Float Result(1.0f);
      Float Current = *this;
      auto Exp = Exponent.Raw();
      while(Exp > 0){
        if(Exp & 1)
          Result = Result * Current;
        Exp >>= 1;
        if(Exp > 0)
          Current = Current * Current;
      }
      return Result;
    }
    // --- Casting operators ---
    explicit operator short() const noexcept{ return static_cast<short>(value); }
    explicit operator int() const noexcept{ return static_cast<int>(value); }
    explicit operator long long() const noexcept{ return static_cast<long long>(value); }
    explicit operator float() const noexcept{ return static_cast<float>(value); }
    explicit operator double() const noexcept{ return static_cast<double>(value); }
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
    static constexpr int16_t BitLength = 64;
    static constexpr double Min = -std::numeric_limits<double>::max();
    static constexpr double Max = std::numeric_limits<double>::max();
    using NumberTag = void;
    static constexpr bool IsInteger = false;
    // --- Constructors ---
    constexpr Double() noexcept : value(0.0) {}
    constexpr Double(double _value) noexcept : value(_value) {}
    template<typename T, typename = typename T::NumberTag>
    Double(const T& Other) noexcept : value(static_cast<double>(Other.Raw())) {}
    // --- Accessors ---
    constexpr double Raw() const noexcept{ return value; }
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
    Double abs() const noexcept{ return value < 0.0 ? Double(-value) : *this; }
    Double sqrt() const noexcept{
      if(value < 0.0){
        LogError("Number.h", "Double::sqrt", "Detected negative value while computing square root.");
        return Double();
      }
      if(value == 0.0)
        return Double();
      double Guess = value;
      double Prev = 0.0;
      while(Guess != Prev){
        Prev = Guess;
        Guess = 0.5 * (Guess + value / Guess);
      }
      return Double(Guess);
    }
    Double root(const Double& Exponent) const noexcept{
      if(Exponent.value == 0.0){
        LogError("Number.h", "Double::root", "Detected zero degree while computing root.");
        return Double();
      }
      if(value == 0.0)
        return Double();
      const bool Negative = value < 0.0;
      if(Negative && std::fmod(Exponent.value, 2.0) == 0.0){
        LogError("Number.h", "Double::root", "Detected negative value with even degree while computing root.");
        return Double();
      }
      const double Magnitude = Negative ? -value : value;
      double Guess = Magnitude > 1.0 ? Magnitude : 1.0;
      double Prev = 0.0;
      while(Guess != Prev){
        Prev = Guess;
        Guess = ((Exponent.value - 1.0) * Guess + Magnitude / std::pow(Guess, Exponent.value - 1.0)) / Exponent.value;
      }
      return Double(Negative ? -Guess : Guess);
    }
    template<typename E = Long>
    Double pow(const E& Exponent) const noexcept{
      if(Exponent.Raw() < 0)
        return Double(1.0) / pow(-Exponent);
      Double Result(1.0);
      Double Current = *this;
      auto Exp = Exponent.Raw();
      while(Exp > 0){
        if(Exp & 1)
          Result = Result * Current;
        Exp >>= 1;
        if(Exp > 0)
          Current = Current * Current;
      }
      return Result;
    }
    // --- Casting operators ---
    explicit operator short() const noexcept{ return static_cast<short>(value); }
    explicit operator int() const noexcept{ return static_cast<int>(value); }
    explicit operator long long() const noexcept{ return static_cast<long long>(value); }
    explicit operator float() const noexcept{ return static_cast<float>(value); }
    explicit operator double() const noexcept{ return static_cast<double>(value); }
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
