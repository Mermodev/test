#include<bits/stdc++.h>
using namespace std;

#pragma once

template<typename T>
struct Point{
  T x, y;
  bool operator<(Point other)  const {return tie(x, y) < tie(other.x, other.y);}
  bool operator>(Point other)  const {return tie(x, y) > tie(other.x, other.y);}
  bool operator==(Point other) const {return tie(x, y) == tie(other.x, other.y);}
  bool operator!=(Point other) const {return tie(x, y) != tie(other.x, other.y);}
  Point operator+(Point other) const {return Point{x + other.x, y + other.y};}
  Point operator-(Point other) const {return Point{x - other.x, y - other.y};}
  Point operator*(T scale)     const {return Point{x * scale, y * scale};}
  Point operator/(T scale)     const {return Point{x / scale, y / scale};}
  T Cross(Point A, Point B)    const {
    return (A.x - x) * (B.y - y) - (A.y - y) * (B.x - x);
  }
  T Distance_sq_to_segment(Point A, Point B) const {
    T ABx = B.x - A.x, ABy = B.y - A.y;
    T APx = x - A.x, APy = y - A.y;
    T Len_sq = ABx * ABx + ABy * ABy;
    T Ratio = Len_sq == 0 ? 0 : (APx * ABx + APy * ABy) / Len_sq;
    Ratio = max(T(0), min(T(1), Ratio));
    T Closest_x = A.x + Ratio * ABx;
    T Closest_y = A.y + Ratio * ABy;
    T Dx = x - Closest_x, Dy = y - Closest_y;
    return Dx * Dx + Dy * Dy;
  }
  friend ostream& operator<<(ostream&os, Point P){
    return os << '(' << P.x << ", " << P.y << ')';
  }
};

template<typename T>
struct Circle{
  Point<T> Center;
  T Radius;
  Circle<T> Translate(Point<T> Delta){
    return Circle<T>{Center + Delta, Radius};
  }
};

template<typename T>
struct Rectangle{
  vector<Point<T>> Corners;
  Rectangle<T> Form_box(vector<Point<T>>&Points){
    T MinX = Points[0].x, MaxX = Points[0].x; 
    T MinY = Points[0].y, MaxY = Points[0].y;
    for(Point<T>&P : Points){
      MinX = min(MinX, P.x);
      MinY = min(MinY, P.y);
      MaxX = max(MaxX, P.x);
      MaxY = max(MaxY, P.y);
    }
    Rectangle<T> Box;
    Box.Corners = {Point<T>{MinX, MaxY}, Point<T>{MaxX, MaxY}, Point<T>{MaxX, MinY}, Point<T>{MinX, MinY}};
    return Box;
  }
  Rectangle<T> Translate(Point<T> Delta){
    Rectangle<T> Copy = *this;
    for(Point<T>&P : Copy.Corners)
      P = P + Delta;
    return Copy;
  }
  bool Contains_point(Point<T> P){
    return !(P.x < Corners[0].x || P.x > Corners[1].x || P.y > Corners[1].y || P.y < Corners[2].y);
  }
  bool Intersects(Rectangle<T> other){
    return !(Corners[1].x < other.Corners[0].x || Corners[0].x > other.Corners[1].x ||
        Corners[0].y < other.Corners[2].y || Corners[2].y > other.Corners[0].y);
  }
  bool Intersects(Circle<T> C){
    T Closest_x = max(Corners[0].x, min(C.Center.x, Corners[1].x));
    T Closest_y = max(Corners[2].y, min(C.Center.y, Corners[0].y));
    T Dx = C.Center.x - Closest_x, Dy = C.Center.y - Closest_y;
    return Dx * Dx + Dy * Dy <= C.Radius * C.Radius;
  }
  void Move(Point<T> Delta){
    for(Point<T>&P : Corners)
      P = P + Delta;
  }
};

template<typename T>
struct Polygon{
  vector<Point<T>> Nodes;

  Polygon<T> Translate(Point<T> Delta){
    Polygon<T> Copy = *this;
    for(Point<T>&P : Copy.Nodes)
      P = P + Delta;
    return Copy;
  }

  T Signed_area(){
    T Area = 0;
    int N = Nodes.size();
    for(int i = 0; i < N; i++){
      Point<T> P1 = Nodes[i];
      Point<T> P2 = Nodes[(i + 1) % N];
      Area += P1.x * P2.y - P2.x * P1.y;
    }
    return Area / 2;
  }

  void Ensure_ccw(){
    if(Signed_area() < 0)
      reverse(Nodes.begin(), Nodes.end());
  }

  bool Is_reflex(int i){
    int N = Nodes.size();
    Point<T> Prev = Nodes[(i - 1 + N) % N];
    Point<T> Cur  = Nodes[i];
    Point<T> Next = Nodes[(i + 1) % N];
    return Prev.Cross(Cur, Next) < 0;
  }

  bool Is_convex(){
    int N = Nodes.size();
    for(int i = 0; i < N; i++)
      if(Is_reflex(i))
        return false;
    return true;
  }
  static bool Point_in_triangle(Point<T> P, Point<T> A, Point<T> B, Point<T> C){
    T D1 = A.Cross(B, P);
    T D2 = B.Cross(C, P);
    T D3 = C.Cross(A, P);
    bool Has_neg = (D1 < 0) || (D2 < 0) || (D3 < 0);
    bool Has_pos = (D1 > 0) || (D2 > 0) || (D3 > 0);
    return !(Has_neg && Has_pos);
  }
  vector<array<int, 3>> Triangulate_indices(){
    int N = Nodes.size();
    vector<int> Idx(N);
    iota(Idx.begin(), Idx.end(), 0);
    vector<array<int, 3>> Triangles;

    while(Idx.size() > 3){
      int M = Idx.size();
      bool Clipped = false;
      for(int k = 0; k < M; k++){
        int Prev = Idx[(k - 1 + M) % M];
        int Cur  = Idx[k];
        int Next = Idx[(k + 1) % M];
        // Reflex vertices can never be ears.
        if(Nodes[Prev].Cross(Nodes[Cur], Nodes[Next]) < 0)
          continue;
        bool Ear = true;
        for(int m = 0; m < M; m++){
          int Vi = Idx[m];
          if(Vi == Prev || Vi == Cur || Vi == Next)
            continue;
          if(Point_in_triangle(Nodes[Vi], Nodes[Prev], Nodes[Cur], Nodes[Next])){
            Ear = false;
            break;
          }
        }
        if(!Ear)
          continue;
        Triangles.push_back({Prev, Cur, Next});
        Idx.erase(Idx.begin() + k);
        Clipped = true;
        break;
      }
      if(!Clipped){
        for(int k = 1; k + 1 < (int)Idx.size(); k++)
          Triangles.push_back({Idx[0], Idx[k], Idx[k + 1]});
        Idx.clear();
        break;
      }
    }
    if(Idx.size() == 3)
      Triangles.push_back({Idx[0], Idx[1], Idx[2]});
    return Triangles;
  }
  vector<Polygon<T>> Decompose(){
    Ensure_ccw();
    if(Is_convex())
      return {*this};
    vector<array<int, 3>> Triangles = Triangulate_indices();
    int Tri_count = Triangles.size();
    if(Tri_count <= 1)
      return {*this};
    vector<int> Parent(Tri_count);
    iota(Parent.begin(), Parent.end(), 0);
    function<int(int)> Find = [&](int x){
      while(Parent[x] != x){ Parent[x] = Parent[Parent[x]]; x = Parent[x]; }
      return x;
    };
    vector<vector<int>> Boundary(Tri_count);
    for(int t = 0; t < Tri_count; t++)
      Boundary[t] = {Triangles[t][0], Triangles[t][1], Triangles[t][2]};
    map<pair<int, int>, int> Edge_owner;
    for(int t = 0; t < Tri_count; t++)
      for(int e = 0; e < 3; e++)
        Edge_owner[{Triangles[t][e], Triangles[t][(e + 1) % 3]}] = t;

    vector<pair<int, int>> Diagonals;
    set<pair<int, int>> Seen;
    for(auto&[Key, T_id] : Edge_owner){
      int a = Key.first, b = Key.second;
      pair<int, int> Un_ordered = {min(a, b), max(a, b)};
      if(Seen.count(Un_ordered))
        continue;
      if(!Edge_owner.count({b, a}))
        continue; 
      Seen.insert(Un_ordered);
      Diagonals.push_back({a, b});
    }
    for(auto&[u, v] : Diagonals){
      int P1 = Find(Edge_owner[{u, v}]);
      int P2 = Find(Edge_owner[{v, u}]);
      if(P1 == P2)
        continue;
      vector<int>&L1 = Boundary[P1];
      vector<int>&L2 = Boundary[P2];
      int Len1 = L1.size(), Len2 = L2.size();
      int p = -1, q = -1;
      for(int i = 0; i < Len1; i++)
        if(L1[i] == u && L1[(i + 1) % Len1] == v){ p = i; break; }
      for(int i = 0; i < Len2; i++)
        if(L2[i] == v && L2[(i + 1) % Len2] == u){ q = i; break; }
      if(p < 0 || q < 0)
        continue; 
      int Pred_u = L1[(p - 1 + Len1) % Len1];
      int Succ_u = L2[(q + 2) % Len2];
      int Pred_v = L2[(q - 1 + Len2) % Len2];
      int Succ_v = L1[(p + 2) % Len1];
      bool Convex_u = Nodes[Pred_u].Cross(Nodes[u], Nodes[Succ_u]) >= 0;
      bool Convex_v = Nodes[Pred_v].Cross(Nodes[v], Nodes[Succ_v]) >= 0;
      if(!Convex_u || !Convex_v)
        continue; 
      vector<int> Merged(Len1);
      for(int i = 0; i < Len1; i++)
        Merged[i] = L1[(p + 1 + i) % Len1];
      for(int k = 1; k <= Len2 - 2; k++)
        Merged.push_back(L2[(q + 1 + k) % Len2]);

      Parent[P2] = P1;
      Boundary[P1] = Merged;
    }
    vector<Polygon<T>> Result;
    for(int t = 0; t < Tri_count; t++){
      if(Find(t) != t)
        continue;
      Polygon<T> Piece;
      Piece.Nodes.reserve(Boundary[t].size());
      for(int Idx : Boundary[t])
        Piece.Nodes.push_back(Nodes[Idx]);
      Result.push_back(Piece);
    }
    return Result;
  }
  bool Contains_point(Point<T> P){
    int N = Nodes.size();
    for(int i = 0; i < N; i++){
      Point<T> P1 = Nodes[i];
      Point<T> P2 = Nodes[(i + 1) % N];
      if(P1.Cross(P2, P) < 0)
        return false;
    }
    return true;
  }
  static bool Separating_axis_exists(Polygon<T>&A, Polygon<T>&B){
    int Na = A.Nodes.size(), Nb = B.Nodes.size();

    int Support = 0;
    T Best = A.Nodes[0].Cross(A.Nodes[1 % Na], B.Nodes[0]);
    for(int k = 1; k < Nb; k++){
      T Val = A.Nodes[0].Cross(A.Nodes[1 % Na], B.Nodes[k]);
      if(Val > Best){ Best = Val; Support = k; }
    }
    int Steps_left = Nb;
    for(int i = 0; i < Na; i++){
      Point<T> P1 = A.Nodes[i], P2 = A.Nodes[(i + 1) % Na];
      while(Steps_left > 0){
        int Next = (Support + 1) % Nb;
        T Cur = P1.Cross(P2, B.Nodes[Support]);
        T Nxt = P1.Cross(P2, B.Nodes[Next]);
        if(Nxt > Cur){ Support = Next; Steps_left--; }
        else break;
      }
      if(P1.Cross(P2, B.Nodes[Support]) < 0)
        return true; // this edge separates A and B
    }
    return false;
  }
  bool Intersects(Polygon<T>&Other){
    if(Separating_axis_exists(*this, Other))
      return false;
    if(Separating_axis_exists(Other, *this))
      return false;
    return true;
  }
  bool Intersects(Circle<T> C){
    if(Contains_point(C.Center))
      return true;
    int N = Nodes.size();
    for(int i = 0; i < N; i++)
      if(C.Center.Distance_sq_to_segment(Nodes[i], Nodes[(i + 1) % N]) <= C.Radius * C.Radius)
        return true;
    return false;
  }
};

template<typename T>
class Hitbox{
  private:
    int Node_amount;
    Point<T> Origin;
    Rectangle<T> Bounding_box;
    vector<Polygon<T>> Convex_Hitboxes;
    vector<Rectangle<T>> Subhitboxes_Bounding_box;
    vector<Polygon<T>> Concave_decomposition(vector<Point<T>> Concave_polygon){
      Polygon<T> Base{Concave_polygon};
      Base.Ensure_ccw();
      return Base.Decompose();
    }

  public:
    Hitbox(Point<T> Input_origin, vector<Point<T>> Input_polygon){
      Origin = Input_origin;
      Node_amount = Input_polygon.size();
      Bounding_box = Bounding_box.Form_box(Input_polygon);
      Convex_Hitboxes = Concave_decomposition(Input_polygon);
      Subhitboxes_Bounding_box.resize(Convex_Hitboxes.size());
      for(int i = 0; i < (int)Convex_Hitboxes.size(); i++)
        Subhitboxes_Bounding_box[i] = Subhitboxes_Bounding_box[i].Form_box(Convex_Hitboxes[i].Nodes);
    }

    bool Intersects(Hitbox<T>&Other){
      Rectangle<T> World_box = Bounding_box.Translate(Origin);
      Rectangle<T> Other_world_box = Other.Bounding_box.Translate(Other.Origin);
      if(!World_box.Intersects(Other_world_box))
        return false;
      for(int i = 0; i < (int)Convex_Hitboxes.size(); i++){
        Rectangle<T> Box_i = Subhitboxes_Bounding_box[i].Translate(Origin);
        Polygon<T> Poly_i = Convex_Hitboxes[i].Translate(Origin);
        for(int j = 0; j < (int)Other.Convex_Hitboxes.size(); j++){
          Rectangle<T> Box_j = Other.Subhitboxes_Bounding_box[j].Translate(Other.Origin);
          if(!Box_i.Intersects(Box_j))
            continue;
          Polygon<T> Poly_j = Other.Convex_Hitboxes[j].Translate(Other.Origin);
          if(Poly_i.Intersects(Poly_j))
            return true;
        }
      }
      return false;
    }

    bool Intersects(Circle<T> Other){
      Rectangle<T> World_box = Bounding_box.Translate(Origin);
      if(!World_box.Intersects(Other))
        return false;
      for(int i = 0; i < (int)Convex_Hitboxes.size(); i++){
        Rectangle<T> Box = Subhitboxes_Bounding_box[i].Translate(Origin);
        if(!Box.Intersects(Other))
          continue;
        Polygon<T> Poly = Convex_Hitboxes[i].Translate(Origin);
        if(Poly.Intersects(Other))
          return true;
      }
      return false;
    }
    void Move(Point<T> Delta){
      Origin = Origin + Delta;
    }
};
