#pragma once
#include "../Core/Core.h"

template<typename T>
T Gcd(T In1, T In2){
  if(In1 <= 0 || In2 <= 0){
    LogError("Integer.h", "Gcd(T, T)", "Arguments must be positive numbers.");
    return -1;
  }
  if(In1 == In2)
    return In1;
  if(In1 < In2)
    return Gcd(In1, In2 % In1);
  return Gcd(In1 % In2, In2);
}

template<typename T>
T Lcm(T&In1, T&In2){
  if(In1 <= 0 || In2 <= 0){
    LogError("Integer.h", "Lcm(T, T)", "Arguments must be positive numbers.");
  }
  T Out = In1 / Gcd(In1, In2);
  return Out * In2;
}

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

template<typename T>
inline bool IsPowerOfTwo(T&In){
  return (In > 0 && (In & (In - 1)) == 0);
}

template<typename T>
T NextPowerOfTwo(T Num){
  for(Short Mov = 1; Mov < Num.BitLength; Mov <<= 1)
    Num |= Num >> Mov;
  return Num + 1;
}

template<typename T>
T PrevPowerOfTwo(T Num){
  if(Num <= 1)
    return 0;
  if(IsPowerOfTwo(Num))
    Num >>= 1;
  for(Short Mov = 1; Mov < Num.BitLength; Mov <<= 1)
    Num |= Num >> Mov;
  return Num - (Num >> 1);
}


