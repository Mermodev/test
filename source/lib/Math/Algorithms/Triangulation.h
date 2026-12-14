#pragma once
#include <vector>
#include <array>
#include <algorithm>
#include "../Core/Core.h"
#include "../Geometry/Geometry.h"

/**
 * @brief Returns `vector<array<int, 3>>` of vertex index triples for a counter clockwise vertex list. Used by `Triangulate` and `Decompose`.
 *
 * @param V Polygon vertices, in order.
 * @return `vector<array<int, 3>>` of vertex index triples for a counter clockwise vertex list. Used by `Triangulate` and `Decompose`.
 */
inline vector<array<int, 3>> TriangulateIndices(vector<Point>&V){
  int N = V.size();
  vector<array<int, 3>> Result;
  if(N < 3)
    return Result;
  Result.reserve(N - 2);
  vector<int> Prev(N), Next(N);
  vector<char> Reflex(N);
  for(int i = 0; i < N; i++){
    Prev[i] = (i + N - 1) % N;
    Next[i] = (i + 1) % N;
  }
  auto Convex = [&](int i){
    return Orientation(V[Prev[i]], V[i], V[Next[i]]) == Direction::CounterClockwise;
  };
  for(int i = 0; i < N; i++)
    Reflex[i] = !Convex(i);
  auto Ear = [&](int i){
    if(Reflex[i])
      return false;
    Triangle T(V[Prev[i]], V[i], V[Next[i]]);
    for(int j = Next[Next[i]]; j != Prev[i]; j = Next[j])
      if(Reflex[j] && T.contains(V[j]))
        return false;
    return true;
  };
  auto Remove = [&](int i){
    Next[Prev[i]] = Next[i];
    Prev[Next[i]] = Prev[i];
    Reflex[Prev[i]] = !Convex(Prev[i]);
    Reflex[Next[i]] = !Convex(Next[i]);
  };
  int Left = N, Cur = 0, Fails = 0;
  while(Left > 3){
    if(Ear(Cur)){
      Result.push_back({Prev[Cur], Cur, Next[Cur]});
      int Back = Prev[Cur];
      Remove(Cur);
      Cur = Back;
      Left--;
      Fails = 0;
      continue;
    }
    Cur = Next[Cur];
    if(++Fails <= Left)
      continue;
    int Flat = -1;
    int j = Cur;
    for(int k = 0; k < Left; k++, j = Next[j])
      if(Orientation(V[Prev[j]], V[j], V[Next[j]]) == Direction::Collinear){
        Flat = j;
        break;
      }
    if(Flat == -1){
      LogError("Triangulation.h", "TriangulateIndices()", "Polygon is not simple", {DEBUG_VAR(Cur), DEBUG_VAR(Left)});
      return Result;
    }
    Cur = Prev[Flat];
    Remove(Flat);
    Left--;
    Fails = 0;
  }
  if(Left == 3 && Orientation(V[Prev[Cur]], V[Cur], V[Next[Cur]]) == Direction::CounterClockwise)
    Result.push_back({Prev[Cur], Cur, Next[Cur]});
  return Result;
}

/**
 * @brief Returns `vector<Triangle>` of counter clockwise triangles covering the polygon (ear clipping, O(N^2) worst case). Errors on polygons that are not simple and returns the triangles found so far.
 *
 * @param Vertices Polygon vertices, in order.
 * @return `vector<Triangle>` of counter clockwise triangles covering the polygon (ear clipping, O(N^2) worst case). Errors on polygons that are not simple and returns the triangles found so far.
 */
inline vector<Triangle> Triangulate(vector<Point> Vertices){
  vector<Triangle> Result;
  if(Vertices.size() < 3){
    LogWarning("Triangulation.h", "Triangulate(vector<Point>)", "A polygon needs at least 3 vertices, no triangles were made.", {DEBUG_VAR(Vertices.size())});
    return Result;
  }
  if(!Polygon(Vertices).isCounterClockwise())
    reverse(Vertices.begin(), Vertices.end());
  for(auto&e : TriangulateIndices(Vertices))
    Result.push_back(Triangle(Vertices[e[0]], Vertices[e[1]], Vertices[e[2]]));
  return Result;
}

/**
 * @brief Returns `vector<Triangle>` of counter clockwise triangles covering the polygon (ear clipping, O(N^2) worst case). Errors on polygons that are not simple and returns the triangles found so far.
 *
 * @param Input The `Input` argument.
 * @return `vector<Triangle>` of counter clockwise triangles covering the polygon (ear clipping, O(N^2) worst case). Errors on polygons that are not simple and returns the triangles found so far.
 */
inline vector<Triangle> Triangulate(Polygon Input){
  return Triangulate(Input.vertices);
}
