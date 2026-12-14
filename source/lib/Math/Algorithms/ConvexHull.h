#pragma once
#include "../Core/Core.h"
#include "../Geometry/Geometry.h"
#include "AngularSort.h"

/**
 * @brief Returns the convex hull as a clockwise Polygon. Angular sort around the mean of the points, then one stack scan, O(N log N). Points lying on a hull edge are dropped. Fewer than 3 points are returned as they are, and collinear input gives the two extreme points.
 *
 * @param Vertices Polygon vertices, in order.
 * @return The convex hull as a clockwise Polygon. Angular sort around the mean of the points, then one stack scan, O(N log N). Points lying on a hull edge are dropped. Fewer than 3 points are returned as they are, and collinear input gives the two extreme points.
 */
inline Polygon ConvexHull(vector<Point> Vertices){
  int N = Vertices.size();
  if(N < 3)
    return Polygon(Vertices);
  bool Line = true;
  for(int i = 2; i < N && Line; i++)
    if(Orientation(Vertices[0], Vertices[1], Vertices[i]) != Direction::Collinear)
      Line = false;
  if(Line){
    LogWarning("ConvexHull.h", "ConvexHull(vector<Point>)", "All points are collinear, only the two extreme points are returned.", {DEBUG_VAR(N)});
    auto Ends = minmax_element(Vertices.begin(), Vertices.end());
    return Polygon(vector<Point>{*Ends.first, *Ends.second});
  }
  Double SumX = 0, SumY = 0;
  for(auto&e : Vertices){
    SumX += e.x;
    SumY += e.y;
  }
  Point Pivot(SumX / N, SumY / N);
  Vertices.erase(remove(Vertices.begin(), Vertices.end(), Pivot), Vertices.end());
  N = Vertices.size();
  Vertices = AngularSort(Pivot, Vertices);
  int Top = 0;
  for(int i = 1; i < N; i++)
    if(Vertices[i].y > Vertices[Top].y || (Vertices[i].y == Vertices[Top].y && Vertices[i].x < Vertices[Top].x))
      Top = i;
  rotate(Vertices.begin(), Vertices.begin() + Top, Vertices.end());
  vector<Point> Stack;
  Stack.reserve(N + 1);
  Stack.push_back(Vertices[0]);
  for(int i = 1; i <= N; i++){
    Point&Current = Vertices[i % N];
    while(Stack.size() > 1 && Orientation(Stack[Stack.size() - 2], Stack.back(), Current) != Direction::Clockwise)
      Stack.pop_back();
    Stack.push_back(Current);
  }
  Stack.pop_back();
  return Polygon(Stack);
}

/**
 * @brief Returns the convex hull as a clockwise Polygon. Angular sort around the mean of the points, then one stack scan, O(N log N). Points lying on a hull edge are dropped. Fewer than 3 points are returned as they are, and collinear input gives the two extreme points.
 *
 * @param Input The `Input` argument.
 * @return The convex hull as a clockwise Polygon. Angular sort around the mean of the points, then one stack scan, O(N log N). Points lying on a hull edge are dropped. Fewer than 3 points are returned as they are, and collinear input gives the two extreme points.
 */
inline Polygon ConvexHull(Polygon Input){
  return ConvexHull(Input.vertices);
}
