#pragma once
#include "Type.h" 
#include "Constants.h"
#include "Number.h" 

// --- Equality ---
/**
 * @brief Returns true if the difference of the arguments is smaller than Tol.
 *
 * @param In1 First argument.
 * @param In2 Second argument.
 * @param Tol Tolerance used for the comparison.
 * @return `true` if the difference of the arguments is smaller than Tol.
 */
inline bool Equal(const Float&In1, const Float&In2, const Double&Tol = Epsilon){
  return Abs(Double(In1) - Double(In2)) < Tol;
}

/**
 * @brief Returns true if the difference of the arguments is smaller than Tol.
 *
 * @param In1 First argument.
 * @param In2 Second argument.
 * @param Tol Tolerance used for the comparison.
 * @return `true` if the difference of the arguments is smaller than Tol.
 */
inline bool Equal(const Double&In1, const Double&In2, const Double&Tol = Epsilon){
  return Abs(In1 - In2) < Tol;
}

/**
 * @brief Returns true if the absolute value of `In1` is smaller than Tol.
 *
 * @param In1 First argument.
 * @param Tol Tolerance used for the comparison.
 * @return `true` if the absolute value of `In1` is smaller than Tol.
 */
inline bool IsZero(const Float&In1, const Double&Tol = Epsilon){
  return Abs(Double(In1)) < Tol;
}

/**
 * @brief Returns true if the absolute value of `In1` is smaller than Tol.
 *
 * @param In1 First argument.
 * @param Tol Tolerance used for the comparison.
 * @return `true` if the absolute value of `In1` is smaller than Tol.
 */
inline bool IsZero(const Double&In1, const Double&Tol = Epsilon){
  return Abs(In1) < Tol;
}

// --- Ordering ---
/**
 * @brief Returns true if `In1` is lower than `In2` by more than Tol.
 *
 * @param In1 First argument.
 * @param In2 Second argument.
 * @param Tol Tolerance used for the comparison.
 * @return `true` if `In1` is lower than `In2` by more than Tol.
 */
inline bool Lesser(const Float&In1, const Float&In2, const Double&Tol = Epsilon){
  return (Double(In2) - Double(In1)) > Tol;
}

/**
 * @brief Returns true if `In1` is lower than `In2` by more than Tol.
 *
 * @param In1 First argument.
 * @param In2 Second argument.
 * @param Tol Tolerance used for the comparison.
 * @return `true` if `In1` is lower than `In2` by more than Tol.
 */
inline bool Lesser(const Double&In1, const Double&In2, const Double&Tol = Epsilon){
  return (In2 - In1) > Tol;
}

/**
 * @brief Returns true if `In1` is bigger than `In2` by more than Tol.
 *
 * @param In1 First argument.
 * @param In2 Second argument.
 * @param Tol Tolerance used for the comparison.
 * @return `true` if `In1` is bigger than `In2` by more than Tol.
 */
inline bool Greater(const Float&In1, const Float&In2, const Double&Tol = Epsilon){
  return (Double(In1) - Double(In2)) > Tol;
}

/**
 * @brief Returns true if `In1` is bigger than `In2` by more than Tol.
 *
 * @param In1 First argument.
 * @param In2 Second argument.
 * @param Tol Tolerance used for the comparison.
 * @return `true` if `In1` is bigger than `In2` by more than Tol.
 */
inline bool Greater(const Double&In1, const Double&In2, const Double&Tol = Epsilon){
  return (In1 - In2) > Tol;
}

/**
 * @brief Returns true if `In1` is not greater than `In2` within Tol.
 *
 * @param In1 First argument.
 * @param In2 Second argument.
 * @param Tol Tolerance used for the comparison.
 * @return `true` if `In1` is not greater than `In2` within Tol.
 */
inline bool LesserEqual(const Double&In1, const Double&In2, const Double&Tol = Epsilon){
  return !Greater(In1, In2, Tol);
}

/**
 * @brief Returns true if `In1` is not lesser than `In2` within Tol.
 *
 * @param In1 First argument.
 * @param In2 Second argument.
 * @param Tol Tolerance used for the comparison.
 * @return `true` if `In1` is not lesser than `In2` within Tol.
 */
inline bool GreaterEqual(const Double&In1, const Double&In2, const Double&Tol = Epsilon){
  return !Lesser(In1, In2, Tol);
}

// --- Tolerant sign ---
/**
 * @brief Returns -1, 0 or 1, values closer to zero than Tol give 0.
 *
 * @param In First argument.
 * @param Tol Tolerance used for the comparison.
 * @return -1, 0 or 1, values closer to zero than Tol give 0.
 */
inline Integer TolerantSign(const Double&In, const Double&Tol = Epsilon){
  if(In > Tol)
    return 1;
  if(In < -Tol)
    return -1;
  return 0;
}
