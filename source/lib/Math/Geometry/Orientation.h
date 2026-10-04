#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "Vector2.h"

enum class Direction{
  Collinear,
  Clockwise,
  CounterClockwise
};

inline Direction Orientation(const Point&A, const Point&B, const Point&C){
  Double Cross = (B - A).cross(C - A);
  if(Cross > 0)
    return Direction::CounterClockwise;
  else if(Cross < 0)
    return Direction::Clockwise;
  else 
    return Direction::Collinear;
}

inline bool Collinear(const Point&A, const Point&B, const Point&C){
  if((B - A).cross(C - A) == 0)
    return true;
  return false;
}

inline bool LeftOf(const Point&A, const Point&B, const Point&C){
  if((B - A).cross(C - A) > 0)
    return true;
  return false;
}

inline bool RightOf(const Point&A, const Point&B, const Point&C){
  if((B - A).cross(C - A) < 0)
    return true;
  return false;
}

inline bool SameSide(const Point&A, const Point&B, const Point&C, const Point&D){
  Double Cross1 = (B - A).cross(C - A);
  Double Cross2 = (B - A).cross(D - A);
  if((Cross1 > 0 && Cross2 > 0) || (Cross1 < 0 && Cross2 < 0))
    return true;
  return false;
}

inline bool OppositeSide(const Point&A, const Point&B, const Point&C, const Point&D){
  Double Cross1 = (B - A).cross(C - A);
  Double Cross2 = (B - A).cross(D - A);
  if((Cross1 > 0 && Cross2 < 0) || (Cross1 < 0 && Cross2 > 0))
    return true;
  return false;
}
