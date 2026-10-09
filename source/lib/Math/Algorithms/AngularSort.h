#pragma once 
#include <vector>
#include <algorithm>
#include "../Core/Core.h"
#include "../Geometry/Geometry.h"  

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

inline vector<Point> AngularSort(vector<Point> Vertices){
  sort(Vertices.begin(), Vertices.end(), [&](Point A, Point B){
    Double ValA = 3 * A.x.sign() + A.y.sign();
    Double ValB = 3 * B.x.sign() + B.y.sign();
    return (ValA > 0) != (ValB > 0) ? ValA > 0 : (A.cross(B) != 0 ? A.cross(B) < 0 : Vector2(A.coordinates()).lengthSquared() < Vector2(B.coordinates()).lengthSquared());
  });
  return Vertices;
}

inline vector<Point> AngularSort(Polygon Input){
  return AngularSort(Input.centroid(), Input.vertices);
}

inline void InPlaceAngularSort(Polygon&Input){
  Input.vertices = AngularSort(Input);
}
