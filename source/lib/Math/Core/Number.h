#pragma once
#include "Type.h"
#include "Constants.h"

// --- Basic functions ---
/**
 * @brief Returns the absolute value.
 *
 * @param In First argument. Accepted types: Number.
 * @return The absolute value.
 */
template<typename T>
inline T Abs(const T&In){
  return (In < 0) ? -In : In;
}

/**
 * @brief Returns true if `In` is greater than 0.
 *
 * @param In First argument. Accepted types: Number.
 * @return `true` if `In` is greater than 0.
 */
template<typename T>
inline bool Positive(const T&In){
  return In > 0;
}

/**
 * @brief Returns -1, 0 or 1 depending on the sign.
 *
 * @param In First argument. Accepted types: Number.
 * @return -1, 0 or 1 depending on the sign.
 */
template<typename T>
inline T Sign(const T&In){
  return T((In > 0) ? 1 : ((In < 0) ? -1 : 0));
}

/**
 * @brief Returns `In` * `In`.
 *
 * @param In First argument. Accepted types: Number.
 * @return `In` * `In`.
 */
template<typename T>
inline T Square(const T&In){
  return In * In;
}

/**
 * @brief Returns `In` * `In` * `In`.
 *
 * @param In First argument. Accepted types: Number.
 * @return `In` * `In` * `In`.
 */
template<typename T>
inline T Cube(const T&In){
  return In * In * In;
}

// --- Comparison ---
/**
 * @brief Returns the smaller argument.
 *
 * @param In1 First argument. Accepted types: Number.
 * @param In2 Second argument. Accepted types: Number.
 * @return The smaller argument.
 */
template<typename T>
inline T Min(const T&In1, const T&In2){
  return (In1 < In2) ? In1 : In2;
}

/**
 * @brief Returns the bigger argument.
 *
 * @param In1 First argument. Accepted types: Number.
 * @param In2 Second argument. Accepted types: Number.
 * @return The bigger argument.
 */
template<typename T>
inline T Max(const T&In1, const T&In2){
  return (In1 > In2) ? In1 : In2;
}

/**
 * @brief Returns Val limited to [Low, High].
 *
 * @param Val Value to process. Accepted types: Number.
 * @param Low Lower bound. Accepted types: Number.
 * @param High Upper bound. Accepted types: Number.
 * @return Val limited to [Low, High].
 */
template<typename T>
inline T Clamp(const T&Val, const T&Low, const T&High){
  if(Low > High){
    LogWarning("Number.h", "Clamp(T, T, T)", "Low bound is greater than high bound.", {DEBUG_VAR(Val), DEBUG_VAR(Low), DEBUG_VAR(High)});
    return Low;
  }
  return (Val < Low) ? Low : ((Val > High) ? High : Val);
}

/**
 * @brief Returns `Val` limited to [0, 1].
 *
 * @param Val First argument. Accepted types: Number.
 * @return `Val` limited to [0, 1].
 */
template<typename T>
inline T Saturate(const T&Val){
  return Clamp(Val, T(0), T(1));
}

// --- Rounding ---
/**
 * @brief Returns the largest whole number not greater than `In`.
 *
 * @param In First argument.
 * @return The largest whole number not greater than `In`.
 */
inline Float Floor(const Float&In){
  if(!(In < 8388608.0f && In > -8388608.0f))
    return In;
  return Float(Long(In));
}

/**
 * @brief Returns the largest whole number not greater than `In`.
 *
 * @param In First argument.
 * @return The largest whole number not greater than `In`.
 */
inline Double Floor(const Double&In){
  if(!(In < 4503599627370496.0 && In > -4503599627370496.0))
    return In;
  return Double(Long(In));
}

/**
 * @brief Returns the smallest whole number not lower than `In`.
 *
 * @param In First argument.
 * @return The smallest whole number not lower than `In`.
 */
inline Float Ceil(const Float&In){
  const Float Down = Floor(In);
  return (In != Down) ? Down + 1 : Down;
}

/**
 * @brief Returns the smallest whole number not lower than `In`.
 *
 * @param In First argument.
 * @return The smallest whole number not lower than `In`.
 */
inline Double Ceil(const Double&In){
  const Double Down = Floor(In);
  return (In != Down) ? Down + 1 : Down;
}

/**
 * @brief Returns the nearest whole number, halves go away from zero.
 *
 * @param In First argument.
 * @return The nearest whole number, halves go away from zero.
 */
inline Float Round(const Float&In){
  if(In < 0)
    return -Round(-In);
  const Float Down = Floor(In);
  return (In - Down >= 0.5f) ? Down + 1 : Down;
}

/**
 * @brief Returns the nearest whole number, halves go away from zero.
 *
 * @param In First argument.
 * @return The nearest whole number, halves go away from zero.
 */
inline Double Round(const Double&In){
  if(In < 0)
    return -Round(-In);
  const Double Down = Floor(In);
  return (In - Down >= 0.5) ? Down + 1 : Down;
}

/**
 * @brief Returns `In` with the fractional part removed.
 *
 * @param In First argument.
 * @return `In` with the fractional part removed.
 */
inline Float Trunc(const Float&In){
  return (In < 0) ? Ceil(In) : Floor(In);
}

/**
 * @brief Returns `In` with the fractional part removed.
 *
 * @param In First argument.
 * @return `In` with the fractional part removed.
 */
inline Double Trunc(const Double&In){
  return (In < 0) ? Ceil(In) : Floor(In);
}

/**
 * @brief Returns `In` minus Floor(`In`).
 *
 * @param In First argument.
 * @return `In` minus Floor(`In`).
 */
inline Float Fract(const Float&In){
  return In - Floor(In);
}

/**
 * @brief Returns `In` minus Floor(`In`).
 *
 * @param In First argument.
 * @return `In` minus Floor(`In`).
 */
inline Double Fract(const Double&In){
  return In - Floor(In);
}

// --- Special values ---
/**
 * @brief Returns true if `In` is NaN.
 *
 * @param In First argument.
 * @return `true` if `In` is NaN.
 */
inline bool IsNan(const Float&In){
  return In != In;
}

/**
 * @brief Returns true if `In` is NaN.
 *
 * @param In First argument.
 * @return `true` if `In` is NaN.
 */
inline bool IsNan(const Double&In){
  return In != In;
}

/**
 * @brief Returns true if `In` is infinite.
 *
 * @param In First argument.
 * @return `true` if `In` is infinite.
 */
inline bool IsInfinite(const Float&In){
  return In == In && Abs(In) > Float(std::numeric_limits<float>::max());
}

/**
 * @brief Returns true if `In` is infinite.
 *
 * @param In First argument.
 * @return `true` if `In` is infinite.
 */
inline bool IsInfinite(const Double&In){
  return In == In && Abs(In) > Double(std::numeric_limits<double>::max());
}

/**
 * @brief Returns true if `In` is neither NaN nor infinite.
 *
 * @param In First argument.
 * @return `true` if `In` is neither NaN nor infinite.
 */
inline bool IsFinite(const Float&In){
  return In == In && !IsInfinite(In);
}

/**
 * @brief Returns true if `In` is neither NaN nor infinite.
 *
 * @param In First argument.
 * @return `true` if `In` is neither NaN nor infinite.
 */
inline bool IsFinite(const Double&In){
  return In == In && !IsInfinite(In);
}

// --- Interpolation ---
/**
 * @brief Returns From + (To - From) * Time.
 *
 * @param From Start value. Accepted types: Number.
 * @param To End value. Accepted types: Number.
 * @param Time Interpolation parameter, usually in [0, 1]. Accepted types: Number.
 * @return From + (To - From) * Time.
 */
template<typename T, typename W>
inline T Lerp(const T&From, const T&To, const W&Time){
  return T(From + (To - From) * Time);
}

/**
 * @brief Returns the Time for which Lerp(From, To, Time) equals Val.
 *
 * @param From Start value.
 * @param To End value.
 * @param Val Value to process.
 * @return The Time for which Lerp(From, To, Time) equals Val.
 */
inline Double InverseLerp(const Double&From, const Double&To, const Double&Val){
  if(From == To){
    LogError("Number.h", "InverseLerp(Double, Double, Double)", "Bounds must be different.", {DEBUG_VAR(From), DEBUG_VAR(To), DEBUG_VAR(Val)});
    return 0;
  }
  return (Val - From) / (To - From);
}

/**
 * @brief Returns Val moved from the first range to the second one.
 *
 * @param Val Value to process.
 * @param FromLow Lower bound of the source range.
 * @param FromHigh Upper bound of the source range.
 * @param ToLow Lower bound of the target range.
 * @param ToHigh Upper bound of the target range.
 * @return Val moved from the first range to the second one.
 */
inline Double Remap(const Double&Val, const Double&FromLow, const Double&FromHigh, const Double&ToLow, const Double&ToHigh){
  return Lerp(ToLow, ToHigh, InverseLerp(FromLow, FromHigh, Val));
}

/**
 * @brief Returns the Hermite curve (3t^2 - 2t^3) of Time limited to [0, 1].
 *
 * @param Time Interpolation parameter, usually in [0, 1].
 * @return The Hermite curve (3t^2 - 2t^3) of Time limited to [0, 1].
 */
inline Double SmoothStep(const Double&Time){
  const Double T = Saturate(Time);
  return T * T * (3 - 2 * T);
}

/**
 * @brief Returns the smoother Hermite curve (6t^5 - 15t^4 + 10t^3) of Time limited to [0, 1].
 *
 * @param Time Interpolation parameter, usually in [0, 1].
 * @return The smoother Hermite curve (6t^5 - 15t^4 + 10t^3) of Time limited to [0, 1].
 */
inline Double SmootherStep(const Double&Time){
  const Double T = Saturate(Time);
  return T * T * T * (T * (T * 6 - 15) + 10);
}

/**
 * @brief Returns From moved towards To by at most MaxStep.
 *
 * @param From Start value.
 * @param To End value.
 * @param MaxStep Largest allowed step.
 * @return From moved towards To by at most MaxStep.
 */
inline Double MoveTowards(const Double&From, const Double&To, const Double&MaxStep){
  if(MaxStep < 0){
    LogError("Number.h", "MoveTowards(Double, Double, Double)", "Step must not be negative.", {DEBUG_VAR(From), DEBUG_VAR(To), DEBUG_VAR(MaxStep)});
    return From;
  }
  if(Abs(To - From) <= MaxStep)
    return To;
  return From + Sign(To - From) * MaxStep;
}

// --- Wrapping ---
/**
 * @brief Returns Val modulo Mod with the sign of Mod (always in [0, Mod) for positive Mod).
 *
 * @param Val Value to process.
 * @param Mod Modulus.
 * @return Val modulo Mod with the sign of Mod (always in [0, Mod) for positive Mod).
 */
inline Double FloorMod(const Double&Val, const Double&Mod){
  if(Mod == 0){
    LogError("Number.h", "FloorMod(Double, Double)", "Modulus must not be zero.", {DEBUG_VAR(Val), DEBUG_VAR(Mod)});
    return 0;
  }
  return Val - Floor(Val / Mod) * Mod;
}

/**
 * @brief Returns Val wrapped into [Low, High).
 *
 * @param Val Value to process.
 * @param Low Lower bound.
 * @param High Upper bound.
 * @return Val wrapped into [Low, High).
 */
inline Double Wrap(const Double&Val, const Double&Low, const Double&High){
  if(Low >= High){
    LogError("Number.h", "Wrap(Double, Double, Double)", "Low bound must be smaller than high bound.", {DEBUG_VAR(Val), DEBUG_VAR(Low), DEBUG_VAR(High)});
    return Low;
  }
  return Low + FloorMod(Val - Low, High - Low);
}

/**
 * @brief Returns the angle wrapped into [-Pi, Pi).
 *
 * @param Radians Angle in radians.
 * @return The angle wrapped into [-Pi, Pi).
 */
inline Double WrapAngle(const Double&Radians){
  return Wrap(Radians, -Pi, Pi);
}

/**
 * @brief Returns the angle wrapped into [0, 2*Pi).
 *
 * @param Radians Angle in radians.
 * @return The angle wrapped into [0, 2*Pi).
 */
inline Double WrapAngleTwoPi(const Double&Radians){
  return FloorMod(Radians, TwoPi);
}
