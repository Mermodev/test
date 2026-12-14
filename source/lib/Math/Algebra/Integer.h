#pragma once
#include "../Core/Core.h"

// --- Divisors ---
/**
 * @brief Returns the greatest common divisor. Arguments must not be negative.
 *
 * @param In1 First argument. Accepted types: Integral.
 * @param In2 Second argument. Accepted types: Integral.
 * @return The greatest common divisor. Arguments must not be negative.
 */
template<typename T>
T Gcd(T In1, T In2){
  if(In1 < 0 || In2 < 0){
    LogError("Integer.h", "Gcd(T, T)", "Arguments must not be negative.", {DEBUG_VAR(In1), DEBUG_VAR(In2)});
    return T(-1);
  }
  while(In2 != 0){
    T Temp = In1 % In2;
    In1 = In2;
    In2 = Temp;
  }
  return In1;
}

/**
 * @brief Returns the least common multiple. Arguments must be positive.
 *
 * @param In1 First argument. Accepted types: Integral.
 * @param In2 Second argument. Accepted types: Integral.
 * @return The least common multiple. Arguments must be positive.
 */
template<typename T>
T Lcm(T In1, T In2){
  if(In1 <= 0 || In2 <= 0){
    LogError("Integer.h", "Lcm(T, T)", "Arguments must be positive numbers.", {DEBUG_VAR(In1), DEBUG_VAR(In2)});
    return T(0);
  }
  T Out = In1 / Gcd(In1, In2);
  return Out * In2;
}

/**
 * @brief Returns the pair (x, y) with `In1`*x + `In2`*y = Gcd(`In1`, `In2`).
 *
 * @param In1 First argument. Accepted types: Integral.
 * @param In2 Second argument. Accepted types: Integral.
 * @return The pair (x, y) with `In1`*x + `In2`*y = Gcd(`In1`, `In2`).
 */
template<typename T>
pair<T, T> ExtendedGcd(T In1, T In2){
  pair<T, T> Out = make_pair(1, 0);
  pair<T, T> OutNext = make_pair(0, 1);
  pair<T, T> InNext = make_pair(In1, In2);
  while(InNext.second){
    T Div = InNext.first / InNext.second;
    T Temp = Out.first;
    Out.first = OutNext.first;
    OutNext.first = Temp - Div * OutNext.first;
    Temp = Out.second;
    Out.second = OutNext.second;
    OutNext.second = Temp - Div * OutNext.second;
    Temp = InNext.first;
    InNext.first = InNext.second;
    InNext.second = Temp  - Div * InNext.second;
  }
  return Out;
}

// --- Parity ---
/**
 * @brief Returns true if `In` is even.
 *
 * @param In First argument. Accepted types: Integral.
 * @return `true` if `In` is even.
 */
template<typename T>
inline bool IsEven(const T&In){
  return (In % 2) == 0;
}

/**
 * @brief Returns true if `In` is odd.
 *
 * @param In First argument. Accepted types: Integral.
 * @return `true` if `In` is odd.
 */
template<typename T>
inline bool IsOdd(const T&In){
  return (In % 2) != 0;
}

// --- Powers of two ---
/**
 * @brief Returns true if `In` is a power of two.
 *
 * @param In First argument. Accepted types: Integral.
 * @return `true` if `In` is a power of two.
 */
template<typename T>
inline bool IsPowerOfTwo(const T&In){
  return (In > 0 && (In & (In - 1)) == 0);
}

/**
 * @brief Returns the smallest power of two greater than `Num`.
 *
 * @param Num First argument. Accepted types: Integral.
 * @return The smallest power of two greater than `Num`.
 */
template<typename T>
T NextPowerOfTwo(T Num){
  if(Num < 0){
    LogError("Integer.h", "NextPowerOfTwo(T)", "Argument must not be negative.", {DEBUG_VAR(Num)});
    return T(1);
  }
  for(Short Mov = 1; Mov < Num.bitLength; Mov <<= 1)
    Num |= Num >> Mov;
  return Num + 1;
}

/**
 * @brief Returns the biggest power of two lower than `Num`.
 *
 * @param Num First argument. Accepted types: Integral.
 * @return The biggest power of two lower than `Num`.
 */
template<typename T>
T PrevPowerOfTwo(T Num){
  if(Num <= 1)
    return 0;
  if(IsPowerOfTwo(Num))
    Num >>= 1;
  for(Short Mov = 1; Mov < Num.bitLength; Mov <<= 1)
    Num |= Num >> Mov;
  return Num - (Num >> 1);
}

// --- Bits and roots ---
/**
 * @brief Returns the number of set bits.
 *
 * @param Num First argument. Accepted types: Integral.
 * @return The number of set bits.
 */
template<typename T>
inline Integer BitCount(T Num){
  if(Num < 0){
    LogError("Integer.h", "BitCount(T)", "Argument must not be negative.", {DEBUG_VAR(Num)});
    return Integer(0);
  }
  Integer Out = 0;
  while(Num > 0){
    Out += Integer(Num & 1);
    Num >>= 1;
  }
  return Out;
}

/**
 * @brief Returns the integer square root rounded down.
 *
 * @param Num First argument. Accepted types: Integral.
 * @return The integer square root rounded down.
 */
template<typename T>
inline T Isqrt(const T&Num){
  if(Num < 0){
    LogError("Integer.h", "Isqrt(T)", "Argument must not be negative.", {DEBUG_VAR(Num)});
    return T(0);
  }
  return Num.root(2);
}
