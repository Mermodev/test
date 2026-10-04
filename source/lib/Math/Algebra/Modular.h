#pragma once
#include "../Core/Core.h"

template<typename T>
T Modulo(T Num, T Mod){
  if(Mod <= 0){
    LogError("Modular.h", "Modulo(T, T)", "Modulus must be a positive number.");
    return T(0);
  }
  T Out = Num % Mod;
  if(Out < 0)
    Out += Mod;
  return Out;
}

template<typename T>
T ModAdd(T Num1, T Num2, T Mod){
  Num1 = Modulo(Num1, Mod);
  Num2 = Modulo(Num2, Mod);
  return Num1 >= Mod - Num2 ? Num1 - (Mod - Num2) : Num1 + Num2;
}

template<typename T>
T ModSub(T Num1, T Num2, T Mod){
  Num1 = Modulo(Num1, Mod);
  Num2 = Modulo(Num2, Mod);
  return Num1 >= Num2 ? Num1 - Num2 : Mod - (Num2 - Num1);
}

template<typename T>
T ModMul(T Num1, T Num2, T Mod){
  Num1 = Modulo(Num1, Mod);
  Num2 = Modulo(Num2, Mod);
  return T(Long(Num1) * Long(Num2) % Long(Mod));
}

// TODO: Implement Montgomery multiplication
template<typename T>
T SafeModMul(T Num1, T Num2, T Mod){
  Num1 = Modulo(Num1, Mod);
  Num2 = Modulo(Num2, Mod);
  if(Num1 == 0 || Num2 == 0)
    return 0;
  if(Num1 < Num2.Max / Num2)
    return (Num1 * Num2) % Mod;
  T Out = 0;
  while(Num2 > 0){
    if(Num2 & 1)
      Out = Out >= Mod - Num1 ? Out - (Mod - Num1) : Out + Num1;
    Num1 = Num1 >= Mod - Num1 ? Num1 - (Mod - Num1) : Num1 + Num1;
    Num2 >>= 1;
  }
  return Out;
} 

template<typename T>
T ModPow(T Base, T Exponent, T Mod){
  if(Exponent < 0){
    LogError("Modular.h", "ModPow(T, T, T)", "Exponent must not be negative.");
    return T(0);
  }
  T Out = Modulo(T(1), Mod);
  Base = Modulo(Base, Mod);
  while(Exponent > 0){
    if(Exponent & 1)
      Out = ModMul(Out, Base, Mod);
    Base = ModMul(Base, Base, Mod);
    Exponent >>= 1;
  }
  return Out;
}

template<typename T>
T SafeModPow(T Base, T Exponent, T Mod){
  if(Exponent < 0){
    LogError("Modular.h", "SafeModPow(T, T, T)", "Exponent must not be negative.");
    return T(0);
  }
  T Out = Modulo(T(1), Mod);
  Base = Modulo(Base, Mod);
  while(Exponent > 0){
    if(Exponent & 1)
      Out = SafeModMul(Out, Base, Mod);
    Base = SafeModMul(Base, Base, Mod);
    Exponent >>= 1;
  }
  return Out;
}
