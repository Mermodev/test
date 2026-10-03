#pragma once
#include "Type.h" 
#include "Constants.h"
#include "Number.h" 

inline bool Equal(Float&In1, Float&In2){
  return Abs(In1 - In2) < Epsilon;
}

inline bool Equal(Double&In1, Double&In2){
  return Abs(In1 - In2) < Epsilon;
}

inline bool IsZero(Float&In1){
  return In1 < Epsilon;
}

inline bool IsZero(Double&In1){
  return In1 < Epsilon;
}

inline bool Lesser(Float&In1, Float&In2){
  return (In2 - In1) > Epsilon;
}

inline bool Lesser(Double&In1, Double&In2){
  return (In2 - In1) > Epsilon;
}

inline bool Greater(Float&In1, Float&In2){
  return (In1 - In2) > Epsilon;
}

inline bool Greater(Double&In1, Double&In2){
  return (In1 - In2) > Epsilon;
}

