#pragma once
#include "Type.h" 
#include "Constants.h"
#include "Number.h" 

// --- Equality ---
inline bool Equal(const Float&In1, const Float&In2, const Double&Tol = Epsilon){
  return Abs(Double(In1) - Double(In2)) < Tol;
}

inline bool Equal(const Double&In1, const Double&In2, const Double&Tol = Epsilon){
  return Abs(In1 - In2) < Tol;
}

inline bool IsZero(const Float&In1, const Double&Tol = Epsilon){
  return Abs(Double(In1)) < Tol;
}

inline bool IsZero(const Double&In1, const Double&Tol = Epsilon){
  return Abs(In1) < Tol;
}

// --- Ordering ---
inline bool Lesser(const Float&In1, const Float&In2, const Double&Tol = Epsilon){
  return (Double(In2) - Double(In1)) > Tol;
}

inline bool Lesser(const Double&In1, const Double&In2, const Double&Tol = Epsilon){
  return (In2 - In1) > Tol;
}

inline bool Greater(const Float&In1, const Float&In2, const Double&Tol = Epsilon){
  return (Double(In1) - Double(In2)) > Tol;
}

inline bool Greater(const Double&In1, const Double&In2, const Double&Tol = Epsilon){
  return (In1 - In2) > Tol;
}

inline bool LesserEqual(const Double&In1, const Double&In2, const Double&Tol = Epsilon){
  return !Greater(In1, In2, Tol);
}

inline bool GreaterEqual(const Double&In1, const Double&In2, const Double&Tol = Epsilon){
  return !Lesser(In1, In2, Tol);
}

// --- Tolerant sign ---
inline Integer TolerantSign(const Double&In, const Double&Tol = Epsilon){
  if(In > Tol)
    return 1;
  if(In < -Tol)
    return -1;
  return 0;
}
