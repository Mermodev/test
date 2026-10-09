#pragma once 
#include <vector>
#include <algorithm>
#include "../Core/Core.h"
#include "../Geometry/Geometry.h"  

/**
 * @brief Returns the vertices sorted clockwise by angle around Origin, starting from straight up. Points at the same angle are ordered nearest first. The returned points keep their original coordinates. Runs in O(N log N).
 *
 * @param Origin Origin point.
 * @param Vertices Polygon vertices, in order.
 * @return The vertices sorted clockwise by angle around Origin, starting from straight up. Points at the same angle are ordered nearest first. The returned points keep their original coordinates. Runs in O(N log N).
 */
inline vector<Point> AngularSort(Point Origin, vector<Point> Vertices){
  Vector2 MoveOrigin = Origin.coordinates();
  sort(Vertices.begin(), Vertices.end(), [&](Point A, Point B){
    A -= MoveOrigin;
    B -= MoveOrigin;
    Double ValA = 3 * A.x.sign() + A.y.sign();
    Double ValB = 3 * B.x.sign() + B.y.sign();
    return (ValA > 0) != (ValB > 0) ? ValA > 0 : (A.cross(B) != 0 ? A.cross(B) < 0 : Vector2(A.coordinates()).lengthSquared() < Vector2(B.coordinates()).lengthSquared());
  });
  return Vertices;
}

/**
 * @brief Returns the vertices of the polygon sorted like the previous overload, around the centroid of the polygon.
 *
 * @param Vertices Input (`Polygon`).
 * @return The vertices of the polygon sorted like the previous overload, around the centroid of the polygon.
 */
inline vector<Point> AngularSort(vector<Point> Vertices){
  sort(Vertices.begin(), Vertices.end(), [&](Point A, Point B){
    Double ValA = 3 * A.x.sign() + A.y.sign();
    Double ValB = 3 * B.x.sign() + B.y.sign();
    return (ValA > 0) != (ValB > 0) ? ValA > 0 : (A.cross(B) != 0 ? A.cross(B) < 0 : Vector2(A.coordinates()).lengthSquared() < Vector2(B.coordinates()).lengthSquared());
  });
  return Vertices;
}

/**
 * @brief Returns the vertices of the polygon sorted like the previous overload, around the centroid of the polygon.
 *
 * @param Input Input (`Polygon`).
 * @return The vertices of the polygon sorted like the previous overload, around the centroid of the polygon.
 */
inline vector<Point> AngularSort(Polygon Input){
  return AngularSort(Input.centroid(), Input.vertices);
}

/**
 * @brief Sorts the vertices of the polygon in place, around its centroid.
 *
 * @param Input Input (`Polygon&`).
 */
inline void InPlaceAngularSort(Polygon&Input){
  Input.vertices = AngularSort(Input);
}
