#pragma once
#include "Type.h"
#include "Constants.h"

// --- Basic functions ---
template<typename T>
inline T Abs(const T&In){
  return (In < 0) ? -In : In;
}

template<typename T>
inline bool Positive(const T&In){
  return In > 0;
}

template<typename T>
inline T Sign(const T&In){
  return T((In > 0) ? 1 : ((In < 0) ? -1 : 0));
}

template<typename T>
inline T Square(const T&In){
  return In * In;
}

template<typename T>
inline T Cube(const T&In){
  return In * In * In;
}

// --- Comparison ---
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

template<typename T>
inline T Saturate(const T&Val){
  return Clamp(Val, T(0), T(1));
}

// --- Rounding ---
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

inline Float Trunc(const Float&In){
  return (In < 0) ? Ceil(In) : Floor(In);
}

inline Double Trunc(const Double&In){
  return (In < 0) ? Ceil(In) : Floor(In);
}

inline Float Fract(const Float&In){
  return In - Floor(In);
}

inline Double Fract(const Double&In){
  return In - Floor(In);
}

// --- Special values ---
inline bool IsNan(const Float&In){
  return In != In;
}

inline bool IsNan(const Double&In){
  return In != In;
}

inline bool IsInfinite(const Float&In){
  return In == In && Abs(In) > Float(std::numeric_limits<float>::max());
}

inline bool IsInfinite(const Double&In){
  return In == In && Abs(In) > Double(std::numeric_limits<double>::max());
}

inline bool IsFinite(const Float&In){
  return In == In && !IsInfinite(In);
}

inline bool IsFinite(const Double&In){
  return In == In && !IsInfinite(In);
}

// --- Interpolation ---
template<typename T, typename W>
inline T Lerp(const T&From, const T&To, const W&Time){
  return T(From + (To - From) * Time);
}

inline Double InverseLerp(const Double&From, const Double&To, const Double&Val){
  if(From == To){
    LogError("Number.h", "InverseLerp(Double, Double, Double)", "Bounds must be different.");
    return 0;
  }
  return (Val - From) / (To - From);
}

inline Double Remap(const Double&Val, const Double&FromLow, const Double&FromHigh, const Double&ToLow, const Double&ToHigh){
  return Lerp(ToLow, ToHigh, InverseLerp(FromLow, FromHigh, Val));
}

inline Double SmoothStep(const Double&Time){
  const Double T = Saturate(Time);
  return T * T * (3 - 2 * T);
}

inline Double SmootherStep(const Double&Time){
  const Double T = Saturate(Time);
  return T * T * T * (T * (T * 6 - 15) + 10);
}

inline Double MoveTowards(const Double&From, const Double&To, const Double&MaxStep){
  if(MaxStep < 0){
    LogError("Number.h", "MoveTowards(Double, Double, Double)", "Step must not be negative.");
    return From;
  }
  if(Abs(To - From) <= MaxStep)
    return To;
  return From + Sign(To - From) * MaxStep;
}

// --- Wrapping ---
inline Double FloorMod(const Double&Val, const Double&Mod){
  if(Mod == 0){
    LogError("Number.h", "FloorMod(Double, Double)", "Modulus must not be zero.");
    return 0;
  }
  return Val - Floor(Val / Mod) * Mod;
}

inline Double Wrap(const Double&Val, const Double&Low, const Double&High){
  if(Low >= High){
    LogError("Number.h", "Wrap(Double, Double, Double)", "Low bound must be smaller than high bound.");
    return Low;
  }
  return Low + FloorMod(Val - Low, High - Low);
}

inline Double WrapAngle(const Double&Radians){
  return Wrap(Radians, -Pi, Pi);
}

inline Double WrapAngleTwoPi(const Double&Radians){
  return FloorMod(Radians, TwoPi);
}
