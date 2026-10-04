#pragma once
#include "Type.h"
#include "Constants.h"

template<typename T>
inline T Abs(const T&In){
  return (In < 0) ? -In : In;
}

template<typename T>
inline bool Positive(const T&In){
  return In > 0;
}

template<typename T>
inline T Min(const T&In1, const T&In2){
  return (In1 < In2) ? In1 : In2;
}

template<typename T>
inline T Max(const T&In1, const T&In2){
  return (In1 > In2) ? In1 : In2;
}

template<typename T>
inline T Clamp(const T&Val, const T&Low, const T&High){
  if(Low > High){
    LogError("Number.h", "Clamp(T, T, T)", "Low bound is greater than high bound.");
    return Low;
  }
  return (Val < Low) ? Low : ((Val > High) ? High : Val);
}

inline Float Floor(const Float&In){
  if(!(In < 8388608.0f && In > -8388608.0f))
    return In;
  return Float(Long(In));
}

inline Double Floor(const Double&In){
  if(!(In < 4503599627370496.0 && In > -4503599627370496.0))
    return In;
  return Double(Long(In));
}

inline Float Ceil(const Float&In){
  const Float Down = Floor(In);
  return (In != Down) ? Down + 1 : Down;
}

inline Double Ceil(const Double&In){
  const Double Down = Floor(In);
  return (In != Down) ? Down + 1 : Down;
}

inline Float Round(const Float&In){
  if(In < 0)
    return -Round(-In);
  const Float Down = Floor(In);
  return (In - Down >= 0.5f) ? Down + 1 : Down;
}

inline Double Round(const Double&In){
  if(In < 0)
    return -Round(-In);
  const Double Down = Floor(In);
  return (In - Down >= 0.5) ? Down + 1 : Down;
}

template<typename T, typename W>
inline T Lerp(const T&From, const T&To, const W&Time){
  return T(From + (To - From) * Time);
}

