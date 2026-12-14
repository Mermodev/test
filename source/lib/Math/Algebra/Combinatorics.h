#pragma once
#include "../Core/Core.h"
#include "../Linear/Matrix.h"
#include "Integer.h"
#include "Modular.h"
#include "Prime.h"

// --- Factorials ---
/**
 * @brief Returns N!. Errors on negative N and overflow.
 *
 * @param N Number of elements (N). Accepted types: Integral.
 * @return N!. Errors on negative N and overflow.
 */
template<typename T>
T Factorial(T N){
  static_assert(NumberDetail::IsNumber<T> && T::isInteger, "Factorial works only on Short, Integer and Long.");
  if(N < 0){
    LogError("Combinatorics.h", "Factorial(T)", "Argument must not be negative.", {DEBUG_VAR(N)});
    return T(0);
  }
  unsigned __int128 Out = 1;
  for(int64_t i = 2; i <= int64_t(N.raw()); i++){
    Out *= i;
    if(Out > (unsigned __int128)T::max){
      LogError("Combinatorics.h", "Factorial(T)", "Detected overflow while computing factorial.", {DEBUG_VAR(N), DEBUG_VAR(i)});
      return T(T::max);
    }
  }
  return T(decltype(N.raw())(Out));
}

/**
 * @brief Returns N! modulo Mod.
 *
 * @param N Number of elements (N). Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return N! modulo Mod.
 */
template<typename T>
T FactorialMod(T N, T Mod){
  if(N < 0){
    LogError("Combinatorics.h", "FactorialMod(T, T)", "Argument must not be negative.", {DEBUG_VAR(N), DEBUG_VAR(Mod)});
    return T(0);
  }
  T Out = Modulo(T(1), Mod);
  for(T i = 2; i <= N && Out != 0; i++)
    Out = ModMul(Out, i, Mod);
  return Out;
}

// --- Choosing ---
/**
 * @brief Returns N choose K. Errors on negative arguments and overflow.
 *
 * @param N Number of elements (N). Accepted types: Integral.
 * @param K Selection size (K). Accepted types: Integral.
 * @return N choose K. Errors on negative arguments and overflow.
 */
template<typename T>
T Binomial(T N, T K){
  static_assert(NumberDetail::IsNumber<T> && T::isInteger, "Binomial works only on Short, Integer and Long.");
  if(N < 0){
    LogError("Combinatorics.h", "Binomial(T, T)", "The base must not be negative.", {DEBUG_VAR(N), DEBUG_VAR(K)});
    return T(0);
  }
  if(K < 0){
    LogError("Combinatorics.h", "Binomial(T, T)", "The choice count must not be negative.", {DEBUG_VAR(N), DEBUG_VAR(K)});
    return T(0);
  }
  if(K > N)
    return T(0);
  if(K > N - K)
    K = N - K;
  unsigned __int128 Out = 1;
  for(int64_t i = 1; i <= int64_t(K.raw()); i++){
    Out = Out * (unsigned __int128)(uint64_t(int64_t(N.raw()) - int64_t(K.raw()) + i)) / (unsigned __int128)i;
    if(Out > (unsigned __int128)T::max){
      LogError("Combinatorics.h", "Binomial(T, T)", "Detected overflow while computing binomial.", {DEBUG_VAR(N), DEBUG_VAR(K), DEBUG_VAR(i)});
      return T(T::max);
    }
  }
  return T(decltype(N.raw())(Out));
}

// Lucas theorem, the modulus must be a prime number.
/**
 * @brief Returns N choose K modulo a prime Mod (Lucas theorem).
 *
 * @param N Number of elements (N). Accepted types: Integral.
 * @param K Selection size (K). Accepted types: Integral.
 * @param Mod Modulus. Accepted types: Integral.
 * @return N choose K modulo a prime Mod (Lucas theorem).
 */
template<typename T>
T BinomialMod(T N, T K, T Mod){
  if(N < 0 || K < 0){
    LogError("Combinatorics.h", "BinomialMod(T, T, T)", "The base and the choice count must not be negative.", {DEBUG_VAR(N), DEBUG_VAR(K), DEBUG_VAR(Mod)});
    return T(0);
  }
  if(Mod < 2 || !IsPrime(Mod)){
    LogError("Combinatorics.h", "BinomialMod(T, T, T)", "The modulus must be a prime number.", {DEBUG_VAR(Mod)});
    return T(0);
  }
  if(K > N)
    return T(0);
  T Out = Modulo(T(1), Mod);
  while(N > 0 || K > 0){
    T DigitN = N % Mod;
    T DigitK = K % Mod;
    if(DigitK > DigitN)
      return T(0);
    if(DigitK > DigitN - DigitK)
      DigitK = DigitN - DigitK;
    T Top = Modulo(T(1), Mod);
    T Bottom = Modulo(T(1), Mod);
    for(T i = 1; i <= DigitK; i++){
      Top = ModMul(Top, DigitN - DigitK + i, Mod);
      Bottom = ModMul(Bottom, i, Mod);
    }
    Out = ModMul(Out, ModDiv(Top, Bottom, Mod), Mod);
    N /= Mod;
    K /= Mod;
  }
  return Out;
}

/**
 * @brief Returns the N-th row of Pascal's triangle.
 *
 * @param N Number of elements (N). Accepted types: Integral.
 * @return The N-th row of Pascal's triangle.
 */
template<typename T>
vector<T> PascalRow(T N){
  vector<T> Out;
  if(N < 0){
    LogError("Combinatorics.h", "PascalRow(T)", "The row index must not be negative.", {DEBUG_VAR(N)});
    return Out;
  }
  for(T K = 0; K <= N; K++)
    Out.push_back(Binomial(N, K));
  return Out;
}

// --- Arrangements ---
/**
 * @brief Returns the number of ordered selections of K from N.
 *
 * @param N Number of elements (N). Accepted types: Integral.
 * @param K Selection size (K). Accepted types: Integral.
 * @return The number of ordered selections of K from N.
 */
template<typename T>
T Permutations(T N, T K){
  static_assert(NumberDetail::IsNumber<T> && T::isInteger, "Permutations works only on Short, Integer and Long.");
  if(N < 0 || K < 0){
    LogError("Combinatorics.h", "Permutations(T, T)", "The base and the choice count must not be negative.", {DEBUG_VAR(N), DEBUG_VAR(K)});
    return T(0);
  }
  if(K > N)
    return T(0);
  unsigned __int128 Out = 1;
  for(int64_t i = 0; i < int64_t(K.raw()); i++){
    Out *= (uint64_t)(int64_t(N.raw()) - i);
    if(Out > (unsigned __int128)T::max){
      LogError("Combinatorics.h", "Permutations(T, T)", "Detected overflow while computing permutations.", {DEBUG_VAR(N), DEBUG_VAR(K), DEBUG_VAR(i)});
      return T(T::max);
    }
  }
  return T(decltype(N.raw())(Out));
}

/**
 * @brief Returns the N-th Catalan number.
 *
 * @param N Number of elements (N). Accepted types: Integral.
 * @return The N-th Catalan number.
 */
template<typename T>
T Catalan(T N){
  static_assert(NumberDetail::IsNumber<T> && T::isInteger, "Catalan works only on Short, Integer and Long.");
  if(N < 0){
    LogError("Combinatorics.h", "Catalan(T)", "Argument must not be negative.", {DEBUG_VAR(N)});
    return T(0);
  }
  unsigned __int128 Out = 1;
  for(int64_t i = 0; i < int64_t(N.raw()); i++){
    Out = Out * (unsigned __int128)(2 * (2 * i + 1)) / (unsigned __int128)(i + 2);
    if(Out > (unsigned __int128)T::max){
      LogError("Combinatorics.h", "Catalan(T)", "Detected overflow while computing Catalan number.", {DEBUG_VAR(N), DEBUG_VAR(i)});
      return T(T::max);
    }
  }
  return T(decltype(N.raw())(Out));
}

// --- Fibonacci (matrix powering) ---
/**
 * @brief Returns the N-th Fibonacci number using matrix powering. N must be in [-92, 92].
 *
 * @param N Number of elements (N).
 * @return The N-th Fibonacci number using matrix powering. N must be in [-92, 92].
 */
inline Long Fibonacci(Long N){
  if(N == 0)
    return Long(0);
  const bool Negative = N < 0;
  const Long Index = Negative ? -N : N;
  if(Index > 92){
    LogError("Combinatorics.h", "Fibonacci(Long)", "Detected overflow, the index must be in range [-92, 92].", {DEBUG_VAR(N), DEBUG_VAR(Index)});
    return Long(0);
  }
  Matrix<Long> Step({{1, 1}, {1, 0}});
  const Long Out = Step.power(Index).at(0, 1);
  return (Negative && IsEven(Index)) ? -Out : Out;
}

/**
 * @brief Returns the N-th Fibonacci number modulo Mod using matrix powering.
 *
 * @param N Number of elements (N).
 * @param Mod Modulus.
 * @return The N-th Fibonacci number modulo Mod using matrix powering.
 */
inline Long FibonacciMod(Long N, Long Mod){
  if(N < 0){
    LogError("Combinatorics.h", "FibonacciMod(Long, Long)", "Index must not be negative.", {DEBUG_VAR(N), DEBUG_VAR(Mod)});
    return Long(0);
  }
  if(Mod <= 0){
    LogError("Combinatorics.h", "FibonacciMod(Long, Long)", "Modulus must be a positive number.", {DEBUG_VAR(N), DEBUG_VAR(Mod)});
    return Long(0);
  }
  Long Base[2][2] = {{Modulo(Long(1), Mod), Modulo(Long(1), Mod)}, {Modulo(Long(1), Mod), Long(0)}};
  Long Out[2][2] = {{Modulo(Long(1), Mod), Long(0)}, {Long(0), Modulo(Long(1), Mod)}};
  while(N > 0){
    if(N & 1){
      Long Temp[2][2];
      for(int i = 0; i < 2; i++)
        for(int j = 0; j < 2; j++)
          Temp[i][j] = ModAdd(ModMul(Out[i][0], Base[0][j], Mod), ModMul(Out[i][1], Base[1][j], Mod), Mod);
      for(int i = 0; i < 2; i++)
        for(int j = 0; j < 2; j++)
          Out[i][j] = Temp[i][j];
    }
    Long Square[2][2];
    for(int i = 0; i < 2; i++)
      for(int j = 0; j < 2; j++)
        Square[i][j] = ModAdd(ModMul(Base[i][0], Base[0][j], Mod), ModMul(Base[i][1], Base[1][j], Mod), Mod);
    for(int i = 0; i < 2; i++)
      for(int j = 0; j < 2; j++)
        Base[i][j] = Square[i][j];
    N >>= 1;
  }
  return Out[0][1];
}
