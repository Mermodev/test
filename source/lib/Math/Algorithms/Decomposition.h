#pragma once
#include <vector>
#include <array>
#include <algorithm>
#include <unordered_map>
#include "../Core/Core.h"
#include "../Geometry/Geometry.h"
#include "Triangulation.h"

/**
 * @brief Returns `vector<Polygon>` of counter clockwise convex pieces covering the polygon. Triangulates and then merges neighbouring pieces while they stay convex (Hertel-Mehlhorn), so the number of pieces is at most 4 times the minimum. Pieces may contain 180 degree vertices.
 *
 * @param Vertices Polygon vertices, in order.
 * @return `vector<Polygon>` of counter clockwise convex pieces covering the polygon. Triangulates and then merges neighbouring pieces while they stay convex (Hertel-Mehlhorn), so the number of pieces is at most 4 times the minimum. Pieces may contain 180 degree vertices.
 */
inline vector<Polygon> Decompose(vector<Point> Vertices){
  vector<Polygon> Result;
  int N = Vertices.size();
  if(N < 3)
    return Result;
  if(!Polygon(Vertices).isCounterClockwise())
    reverse(Vertices.begin(), Vertices.end());
  vector<array<int, 3>> Triangles = TriangulateIndices(Vertices);
  int M = Triangles.size();
  vector<vector<int>> Poly(M);
  unordered_map<long long, int> Owner;
  Owner.reserve(3 * M);
  auto Key = [&](int a, int b){
    return (long long)a * N + b;
  };
  for(int t = 0; t < M; t++){
    Poly[t] = {Triangles[t][0], Triangles[t][1], Triangles[t][2]};
    for(int k = 0; k < 3; k++)
      Owner[Key(Poly[t][k], Poly[t][(k + 1) % 3])] = t;
  }
  vector<pair<int, int>> Diagonals;
  for(int t = 0; t < M; t++)
    for(int k = 0; k < 3; k++){
      int a = Poly[t][k], b = Poly[t][(k + 1) % 3];
      if(a < b && Owner.count(Key(b, a)))
        Diagonals.push_back({a, b});
    }
  for(auto&D : Diagonals){
    int a = D.first, b = D.second;
    auto IP = Owner.find(Key(a, b));
    auto IQ = Owner.find(Key(b, a));
    if(IP == Owner.end() || IQ == Owner.end())
      continue;
    int P = IP->second, Q = IQ->second;
    if(P == Q)
      continue;
    vector<int>&Pp = Poly[P];
    vector<int>&Qp = Poly[Q];
    int Sp = Pp.size(), Sq = Qp.size();
    int ia = find(Pp.begin(), Pp.end(), a) - Pp.begin();
    int ib = (ia + 1) % Sp;
    int jb = find(Qp.begin(), Qp.end(), b) - Qp.begin();
    int ja = (jb + 1) % Sq;
    if(Orientation(Vertices[Pp[(ia + Sp - 1) % Sp]], Vertices[a], Vertices[Qp[(ja + 1) % Sq]]) == Direction::Clockwise)
      continue;
    if(Orientation(Vertices[Qp[(jb + Sq - 1) % Sq]], Vertices[b], Vertices[Pp[(ib + 1) % Sp]]) == Direction::Clockwise)
      continue;
    vector<int> Merged;
    Merged.reserve(Sp + Sq - 2);
    for(int k = 0; k < Sp; k++)
      Merged.push_back(Pp[(ib + k) % Sp]);
    for(int k = 1; k < Sq - 1; k++)
      Merged.push_back(Qp[(ja + k) % Sq]);
    Owner.erase(Key(a, b));
    Owner.erase(Key(b, a));
    Qp.clear();
    Pp = Merged;
    int S = Merged.size();
    for(int k = 0; k < S; k++)
      Owner[Key(Merged[k], Merged[(k + 1) % S])] = P;
  }
  for(auto&e : Poly){
    if(e.empty())
      continue;
    vector<Point> Points;
    Points.reserve(e.size());
    for(int Index : e)
      Points.push_back(Vertices[Index]);
    Result.push_back(Polygon(Points));
  }
  return Result;
}

/**
 * @brief Returns `vector<Polygon>` of counter clockwise convex pieces covering the polygon. Triangulates and then merges neighbouring pieces while they stay convex (Hertel-Mehlhorn), so the number of pieces is at most 4 times the minimum. Pieces may contain 180 degree vertices.
 *
 * @param Input The `Input` argument.
 * @return `vector<Polygon>` of counter clockwise convex pieces covering the polygon. Triangulates and then merges neighbouring pieces while they stay convex (Hertel-Mehlhorn), so the number of pieces is at most 4 times the minimum. Pieces may contain 180 degree vertices.
 */
inline vector<Polygon> Decompose(Polygon Input){
  return Decompose(Input.vertices);
}
