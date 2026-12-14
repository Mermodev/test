#pragma once
#include <vector>
#include "../Core/Core.h"
#include "Modular.h"
#include "Integer.h"

// --- Primality testing ---
/**
 * @brief Returns true if the number is prime and false if its not (deterministic Miller-Rabin).
 *
 * @param In First argument.
 * @return `true` if the number is prime and false if its not (deterministic Miller-Rabin).
 */
inline bool IsPrime(Integer In){
  Long N = In;
  if(N < 2)
    return false;
  vector<Long> Bases = {2, 3, 5, 7};  
  for(int i = 0 ; i < 4; i++){
    if(N == Bases[i])
      return true;
    if(Modulo(N, Bases[i]) == 0)
      return false;
  }
  Long Exp = N - 1;
  Long Step = 0;
  while((Exp & 1) == 0){
    Exp >>= 1;
    Step++;
  }
  for(int i = 0; i < 4; i++){
    Long X = ModPow(Bases[i], Exp, N);
    if(X == 1 || X == N - 1)
      continue;
    bool Comp = true;
    for(Integer r = 1; r < Step; r++){
      X = ModMul(X, X, N);
      if(X == N - 1){
        Comp = false;
        break;
      }
    }
    if(Comp)
      return false;
  }
  return true;
}

/**
 * @brief Returns true if the number is prime and false if its not (deterministic Miller-Rabin).
 *
 * @param In First argument.
 * @return `true` if the number is prime and false if its not (deterministic Miller-Rabin).
 */
inline bool IsPrime(Short In){
  return IsPrime(Integer(In));
}

/**
 * @brief Returns true if the number is prime and false if its not (deterministic Miller-Rabin).
 *
 * @param In First argument.
 * @return `true` if the number is prime and false if its not (deterministic Miller-Rabin).
 */
inline bool IsPrime(Long In){
  if(In < 2)
    return false;
  vector<Long> Bases = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
  for(int i = 0; i < 12; i++){
    if(In == Bases[i])
      return true;
    if(Modulo(In, Bases[i]) == 0)
      return false;
  }
  Bases = {2, 325, 9375, 28178, 450775, 9780504, 1795265022};
  Long Exp = In - 1;
  Long Step = 0;
  while((Exp & 1) == 0){
    Exp >>= 1;
    Step++;
  }
  for(int i = 0; i < 7; i++){
    Bases[i] = Modulo(Bases[i], In);
    if(Bases[i] == 0)
      continue;
    Long X = SafeModPow(Bases[i], Exp, In);
    if(X == 1 || X == In - 1)
      continue;
    bool Comp = true;
    for(int r = 1; r < Step; r++){
      X = SafeModMul(X, X, In);
      if(X == In - 1){
        Comp = false;
        break;
      }
    }
    if(Comp)
      return false;
  }
  return true;
}

// --- Factorization (Integer) ---
/**
 * @brief Returns a non-trivial divisor of a composite number (Pollard rho).
 *
 * @param N First argument.
 * @return A non-trivial divisor of a composite number (Pollard rho).
 */
inline Integer FindFactor(Integer N){
  if(N < 4 || IsPrime(N)){
    LogError("Prime.h", "FindFactor(Integer)", "Argument must be a composite number.", {DEBUG_VAR(N)});
    return N;
  }
  for(Integer C = 1;; C++){
    Integer X = 2;
    Integer Y = 2;
    Integer G = 1;
    while(G == 1){
      X = ModAdd(ModMul(X, X, N), C, N);
      Y = ModAdd(ModMul(Y, Y, N), C, N);
      Y = ModAdd(ModMul(Y, Y, N), C, N);
      G = Gcd(Abs(X - Y), N);
    }
    if(G != N)
      return G;
  }
}

/**
 * @brief Returns all prime factors in ascending order, with repetition. Argument must be at least 2.
 *
 * @param N First argument.
 * @return All prime factors in ascending order, with repetition. Argument must be at least 2.
 */
inline vector<Integer> Factorize(Integer N){
  vector<Integer> Out;
  if(N < 2){
    LogError("Prime.h", "Factorize(Integer)", "Argument must be at least 2.", {DEBUG_VAR(N)});
    return Out;
  }
  for(Long P = 2; P < 100; P++){
    while(N % P == 0){
      Out.push_back(P);
      N /= P;
    }
  }
  vector<Long> Stack;
  if(N > 1)
    Stack.push_back(N);
  while(!Stack.empty()){
    Long V = Stack.back();
    Stack.pop_back();
    if(IsPrime(V)){
      Out.push_back(V);
      continue;
    }
    Long D = FindFactor(V);
    Stack.push_back(D);
    Stack.push_back(V / D);
  }
  Integer Size = Integer(Out.size());
  for(int i = 1; i < Size; i++){
    Long Key = Out[i];
    int j = i - 1;
    while(j >= 0 && Out[j] > Key){
      Out[j + 1] = Out[j];
      j--;
    }
    Out[j + 1] = Key;
  }
  return Out;
}

/**
 * @brief Returns the distinct prime factors in ascending order.
 *
 * @param In First argument.
 * @return The distinct prime factors in ascending order.
 */
inline vector<Integer> PrimeFactors(Integer In){
  vector<Integer> All = Factorize(In);
  vector<Integer> Out;
  Integer Size = Integer(All.size());
  for(int i = 0; i < Size; i++){
    if(i == 0 || All[i] != All[i - 1])
      Out.push_back(All[i]);
  }
  return Out;
}

/**
 * @brief Returns all prime factors in ascending order, with repetition. Argument must be at least 2.
 *
 * @param In First argument.
 * @return All prime factors in ascending order, with repetition. Argument must be at least 2.
 */
inline vector<Short> Factorize(Short In){
  vector<Integer> Temp = Factorize(Integer(In));
  vector<Short> Out(Temp.size());
  for(int i = 0; i < Temp.size(); i++)
    Out[i] = Temp[i];
  return Out;
}

/**
 * @brief Returns the distinct prime factors in ascending order.
 *
 * @param In First argument.
 * @return The distinct prime factors in ascending order.
 */
inline vector<Short> PrimeFactors(Short In){
  vector<Integer> Temp = PrimeFactors(Integer(In));
  vector<Short> Out(Temp.size());
  for(int i = 0; i < Temp.size(); i++)
    Out[i] = Temp[i];
  return Out;
}

// --- Factorization (Long) ---
/**
 * @brief Returns a non-trivial divisor of a composite number (Pollard rho).
 *
 * @param N First argument.
 * @return A non-trivial divisor of a composite number (Pollard rho).
 */
inline Long FindFactor(Long N){
  if(N < 4 || IsPrime(N)){
    LogError("Prime.h", "FindFactor(Long)", "Argument must be a composite number.", {DEBUG_VAR(N)});
    return N;
  }
  for(Long C = 1;; C++){
    Long X = 2;
    Long Y = 2;
    Long G = 1;
    while(G == 1){
      X = ModAdd(SafeModMul(X, X, N), C, N);
      Y = ModAdd(SafeModMul(Y, Y, N), C, N);
      Y = ModAdd(SafeModMul(Y, Y, N), C, N);
      G = Gcd(Abs(X - Y), N);
    }
    if(G != N)
      return G;
  }
}

/**
 * @brief Returns all prime factors in ascending order, with repetition. Argument must be at least 2.
 *
 * @param N First argument.
 * @return All prime factors in ascending order, with repetition. Argument must be at least 2.
 */
inline vector<Long> Factorize(Long N){
  vector<Long> Out;
  if(N < 2){
    LogError("Prime.h", "Factorize(Long)", "Argument must be at least 2.", {DEBUG_VAR(N)});
    return Out;
  }
  for(Long P = 2; P < 100; P++){
    while(N % P == 0){
      Out.push_back(P);
      N /= P;
    }
  }
  vector<Long> Stack;
  if(N > 1)
    Stack.push_back(N);
  while(!Stack.empty()){
    Long V = Stack.back();
    Stack.pop_back();
    if(IsPrime(V)){
      Out.push_back(V);
      continue;
    }
    Long D = FindFactor(V);
    Stack.push_back(D);
    Stack.push_back(V / D);
  }
  Integer Size = Integer(Out.size());
  for(int i = 1; i < Size; i++){
    Long Key = Out[i];
    int j = i - 1;
    while(j >= 0 && Out[j] > Key){
      Out[j + 1] = Out[j];
      j--;
    }
    Out[j + 1] = Key;
  }
  return Out;
}

/**
 * @brief Returns the distinct prime factors in ascending order.
 *
 * @param In First argument.
 * @return The distinct prime factors in ascending order.
 */
inline vector<Long> PrimeFactors(Long In){
  vector<Long> All = Factorize(In);
  vector<Long> Out;
  Integer Size = Integer(All.size());
  for(int i = 0; i < Size; i++){
    if(i == 0 || All[i] != All[i - 1])
      Out.push_back(All[i]);
  }
  return Out;
}


