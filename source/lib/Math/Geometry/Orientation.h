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
/**
 * @brief Returns the `Direction` of the turn A to B to C.
 *
 * @param A First point or value.
 * @param B Second point or value.
 * @param C Third point or value.
 * @return The `Direction` of the turn A to B to C.
 */
inline Direction Orientation(const Point&A, const Point&B, const Point&C){
  Double Cross = (B - A).cross(C - A);
  if(Cross > GeometryEpsilon)
    return Direction::CounterClockwise;
  else if(Cross < -GeometryEpsilon)
    return Direction::Clockwise;
  else 
    return Direction::Collinear;
}

/**
 * @brief Returns true if the three points lie on one line.
 *
 * @param A First point or value.
 * @param B Second point or value.
 * @param C Third point or value.
 * @return `true` if the three points lie on one line.
 */
inline bool Collinear(const Point&A, const Point&B, const Point&C){
  return Orientation(A, B, C) == Direction::Collinear;
}

/**
 * @brief Returns true if C is on the left of the directed line A to B.
 *
 * @param A First point or value.
 * @param B Second point or value.
 * @param C Third point or value.
 * @return `true` if C is on the left of the directed line A to B.
 */
inline bool LeftOf(const Point&A, const Point&B, const Point&C){
  return Orientation(A, B, C) == Direction::CounterClockwise;
}

/**
 * @brief Returns true if C is on the right of the directed line A to B.
 *
 * @param A First point or value.
 * @param B Second point or value.
 * @param C Third point or value.
 * @return `true` if C is on the right of the directed line A to B.
 */
inline bool RightOf(const Point&A, const Point&B, const Point&C){
  return Orientation(A, B, C) == Direction::Clockwise;
}

// --- Sides of a line ---
/**
 * @brief Returns true if C and D are strictly on the same side of the line AB.
 *
 * @param A First point or value.
 * @param B Second point or value.
 * @param C Third point or value.
 * @param D Fourth point or value.
 * @return `true` if C and D are strictly on the same side of the line AB.
 */
inline bool SameSide(const Point&A, const Point&B, const Point&C, const Point&D){
  Double Cross1 = (B - A).cross(C - A);
  Double Cross2 = (B - A).cross(D - A);
  return (Cross1 > GeometryEpsilon && Cross2 > GeometryEpsilon) || (Cross1 < -GeometryEpsilon && Cross2 < -GeometryEpsilon);
}

/**
 * @brief Returns true if C and D are on opposite sides of the line AB.
 *
 * @param A First point or value.
 * @param B Second point or value.
 * @param C Third point or value.
 * @param D Fourth point or value.
 * @return `true` if C and D are on opposite sides of the line AB.
 */
inline bool OppositeSide(const Point&A, const Point&B, const Point&C, const Point&D){
  Double Cross1 = (B - A).cross(C - A);
  Double Cross2 = (B - A).cross(D - A);
  return (Cross1 > GeometryEpsilon && Cross2 < -GeometryEpsilon) || (Cross1 < -GeometryEpsilon && Cross2 > GeometryEpsilon);
}
