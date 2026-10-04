#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "Vector2.h"

enum class Direction{
  Collinear,
  Clockwise,
  CounterClockwise
};

// --- Orientation of three points ---
inline Direction Orientation(const Point&A, const Point&B, const Point&C){
  Double Cross = (B - A).cross(C - A);
  if(Cross > GeometryEpsilon)
    return Direction::CounterClockwise;
  else if(Cross < -GeometryEpsilon)
    return Direction::Clockwise;
  else 
    return Direction::Collinear;
}

inline bool Collinear(const Point&A, const Point&B, const Point&C){
  return Orientation(A, B, C) == Direction::Collinear;
}

inline bool LeftOf(const Point&A, const Point&B, const Point&C){
  return Orientation(A, B, C) == Direction::CounterClockwise;
}

inline bool RightOf(const Point&A, const Point&B, const Point&C){
  return Orientation(A, B, C) == Direction::Clockwise;
}

// --- Sides of a line ---
inline bool SameSide(const Point&A, const Point&B, const Point&C, const Point&D){
  Double Cross1 = (B - A).cross(C - A);
  Double Cross2 = (B - A).cross(D - A);
  return (Cross1 > GeometryEpsilon && Cross2 > GeometryEpsilon) || (Cross1 < -GeometryEpsilon && Cross2 < -GeometryEpsilon);
}

inline bool OppositeSide(const Point&A, const Point&B, const Point&C, const Point&D){
  Double Cross1 = (B - A).cross(C - A);
  Double Cross2 = (B - A).cross(D - A);
  return (Cross1 > GeometryEpsilon && Cross2 < -GeometryEpsilon) || (Cross1 < -GeometryEpsilon && Cross2 > GeometryEpsilon);
}
