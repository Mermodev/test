#pragma once
#include<bits/stdc++.h>
using namespace std;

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
  friend ostream& operator<<(ostream&os, Point P){
    return os << '(' << P.x << ", " << P.y << ')';
  }
};

template<typename T>
struct Rectangle{
  vector<Point<T>> Corners; // NOTE: Corners go from upper left in a clockwise direction;
                             // [0]=upper-left [1]=upper-right [2]=lower-right [3]=lower-left

  // INFO: Builds the axis-aligned bounding box of a point set.
  // Algorithm: single min/max scan.
  // Complexity: O(N) time, O(1) extra space, N = Points.size().
  // Input:  Points, non-empty vector of points.
  // Output: Rectangle whose Corners enclose all of Points.
  static Rectangle<T> From_points(const vector<Point<T>>&Points){
    T Min_x = Points[0].x, Max_x = Points[0].x;
    T Min_y = Points[0].y, Max_y = Points[0].y;
    for(const Point<T>&P : Points){
      Min_x = min(Min_x, P.x); Max_x = max(Max_x, P.x);
      Min_y = min(Min_y, P.y); Max_y = max(Max_y, P.y);
    }
    Rectangle<T> Box;
    Box.Corners = {
      Point<T>{Min_x, Max_y}, Point<T>{Max_x, Max_y},
      Point<T>{Max_x, Min_y}, Point<T>{Min_x, Min_y}
    };
    return Box;
  }

  // INFO: Classifies a point against this axis-aligned rectangle.
  // Algorithm: direct coordinate comparison against the four corners.
  // Complexity: O(1).
  // Input:  Check, a point in the same space as Corners.
  // Output: 0 = outside, 1 = strictly inside, 2 = exactly on the border.
  int Contains_point(Point<T> Check) const{
    if(Check.x < Corners[0].x || Check.x > Corners[1].x || Check.y > Corners[1].y || Check.y < Corners[2].y)
      return 0;
    else if(Check.x == Corners[0].x || Check.x == Corners[1].x || Check.y == Corners[1].y || Check.y == Corners[2].y)
      return 2;
    else
      return 1;
  }

  // INFO: Tests two axis-aligned rectangles for overlap, including one containing the other.
  // Algorithm: standard AABB overlap check (separation on any axis rules it out).
  // Complexity: O(1).
  // Input:  other, a Rectangle in the same space as this one.
  // Output: true if the rectangles overlap or touch, false if they are separated.
  bool Intersect(const Rectangle<T>&other) const{
    return !(other.Corners[1].x < Corners[0].x || other.Corners[0].x > Corners[1].x ||
              other.Corners[2].y > Corners[1].y || other.Corners[1].y < Corners[2].y);
  }

  // INFO: Returns a copy of this rectangle shifted by Delta, leaving the original untouched.
  // Algorithm: add Delta to each corner of a copy.
  // Complexity: O(1) (fixed 4 corners).
  // Input:  Delta, translation offset.
  // Output: new Rectangle with Corners = this->Corners + Delta.
  Rectangle<T> Translated(Point<T> Delta) const{
    Rectangle<T> Copy = *this;
    for(Point<T>&C : Copy.Corners) C = C + Delta;
    return Copy;
  }

  // INFO: Translates this rectangle in place by Delta.
  // Algorithm: add Delta to each corner.
  // Complexity: O(1) (fixed 4 corners).
  // Input:  Delta, translation offset.
  // Output: none (mutates Corners).
  void Move(Point<T> Delta){
    for(Point<T>&C : Corners) C = C + Delta;
  }
};

// NOTE ON COORDINATE FRAMES:
// Vertices, Convex_Polygons, and Bounding_box are all stored in LOCAL space, i.e.
// relative to Origin. They are computed once at Build() time and never touched again.
// Origin is the ONLY thing that changes when the hitbox moves. Anywhere a caller
// hands in or expects a point in WORLD space (Point_in_hitbox, Intersects_circle,
// Get_world_*), the conversion is just "local + Origin" / "world - Origin".
template<typename T>
class Hitbox{
  private:
    int Number_of_nodes;
    Rectangle<T> Bounding_box;                // LOCAL space
    Point<T> Origin{0, 0};                    // world-space offset of the local frame
    vector<Point<T>> Vertices;                // LOCAL space, original polygon, may be concave
    vector<vector<Point<T>>> Convex_Polygons; // LOCAL space decomposition, used for fast intersection

    // INFO: 2D cross product of (A-O) and (B-O); sign gives the turn direction O->A->B.
    // Algorithm: shoelace/determinant formula.
    // Complexity: O(1).
    // Input:  O, A, B, three points.
    // Output: signed scalar; >0 left turn (CCW), <0 right turn (CW), 0 collinear.
    static T Cross(Point<T> O, Point<T> A, Point<T> B){
      return (A.x - O.x) * (B.y - O.y) - (A.y - O.y) * (B.x - O.x);
    }

    // INFO: Tests whether P lies inside (or on the edge of) triangle ABC.
    // Algorithm: same-side/barycentric-sign test using three Cross products.
    // Complexity: O(1).
    // Input:  P, A, B, C, four points (A, B, C form the triangle).
    // Output: true if P is inside or on the boundary of triangle ABC.
    static bool Point_in_triangle(Point<T> P, Point<T> A, Point<T> B, Point<T> C){
      T D1 = Cross(A, B, P);
      T D2 = Cross(B, C, P);
      T D3 = Cross(C, A, P);
      bool Has_neg = (D1 < 0) || (D2 < 0) || (D3 < 0);
      bool Has_pos = (D1 > 0) || (D2 > 0) || (D3 > 0);
      return !(Has_neg && Has_pos);
    }

    // INFO: Shortest distance from point P to the segment AB.
    // Algorithm: project P onto line AB, clamp the projection parameter to [0,1], measure distance to the clamped point.
    // Complexity: O(1).
    // Input:  P, A, B, three points (A, B are the segment endpoints).
    // Output: Euclidean distance (double) from P to the nearest point on segment AB.
    static double Point_segment_distance(Point<T> P, Point<T> A, Point<T> B){
      double Dx = (double)(B.x - A.x);
      double Dy = (double)(B.y - A.y);
      double Len_sq = Dx * Dx + Dy * Dy;
      double T_param = 0.0;
      if(Len_sq > 0)
        T_param = ((double)(P.x - A.x) * Dx + (double)(P.y - A.y) * Dy) / Len_sq;
      T_param = max(0.0, min(1.0, T_param));
      double Closest_x = A.x + T_param * Dx;
      double Closest_y = A.y + T_param * Dy;
      double Diff_x = P.x - Closest_x;
      double Diff_y = P.y - Closest_y;
      return sqrt(Diff_x * Diff_x + Diff_y * Diff_y);
    }

    // INFO: Tests whether P lies inside a (possibly concave) simple polygon.
    // Algorithm: ray casting / even-odd rule, correct regardless of winding order.
    // Complexity: O(N), N = Poly.size().
    // Input:  P, point to test; Poly, ordered polygon vertices (local space).
    // Output: true if P is inside Poly (border case is not guaranteed either way).
    static bool Point_in_polygon(Point<T> P, const vector<Point<T>>&Poly){
      bool Inside = false;
      int N = (int)Poly.size();
      for(int i = 0, j = N - 1; i < N; j = i++){
        const Point<T>&A = Poly[i];
        const Point<T>&B = Poly[j];
        if(((A.y > P.y) != (B.y > P.y)) &&
           (P.x < (double)(B.x - A.x) * (P.y - A.y) / (double)(B.y - A.y) + A.x))
          Inside = !Inside;
      }
      return Inside;
    }

    // INFO: Tests two CONVEX polygons for intersection. Only valid if both A and B are convex.
    // Algorithm: Separating Axis Theorem (SAT) — tries every edge normal of both polygons as a candidate separating axis.
    // Complexity: O((|A| + |B|) * (|A| + |B|)) — for each of the |A|+|B| edge normals, project all |A|+|B| points.
    // Input:  A, B, vertex lists of two convex polygons (must share the same coordinate space).
    // Output: true if no separating axis is found, i.e. the polygons overlap.
    static bool Convex_intersect(const vector<Point<T>>&A, const vector<Point<T>>&B){
      const vector<Point<T>>*Polys[2] = {&A, &B};
      for(const vector<Point<T>>*Poly : Polys){
        int N = (int)Poly->size();
        for(int i = 0; i < N; i++){
          Point<T> P1 = (*Poly)[i];
          Point<T> P2 = (*Poly)[(i + 1) % N];
          double Nx = -(double)(P2.y - P1.y);
          double Ny =  (double)(P2.x - P1.x);
          double Min_a = INFINITY, Max_a = -INFINITY;
          double Min_b = INFINITY, Max_b = -INFINITY;
          for(const Point<T>&Pt : A){
            double Proj = Pt.x * Nx + Pt.y * Ny;
            Min_a = min(Min_a, Proj); Max_a = max(Max_a, Proj);
          }
          for(const Point<T>&Pt : B){
            double Proj = Pt.x * Nx + Pt.y * Ny;
            Min_b = min(Min_b, Proj); Max_b = max(Max_b, Proj);
          }
          if(Max_a < Min_b || Max_b < Min_a) return false; // separating axis found
        }
      }
      return true;
    }

    // INFO: Returns a translated copy of a polygon, used to move LOCAL-space geometry into WORLD space on demand.
    // Algorithm: elementwise vector add.
    // Complexity: O(N), N = Poly.size().
    // Input:  Poly, polygon vertices; Delta, translation offset.
    // Output: new vector, each entry = Poly[i] + Delta.
    static vector<Point<T>> Translated_polygon(const vector<Point<T>>&Poly, Point<T> Delta){
      vector<Point<T>> Out;
      Out.reserve(Poly.size());
      for(const Point<T>&P : Poly) Out.push_back(P + Delta);
      return Out;
    }

    // INFO: Decomposes Vertices (possibly concave) into convex triangles, stored in Convex_Polygons for fast intersection tests.
    // Algorithm: ear-clipping — repeatedly finds a convex "ear" vertex whose triangle contains no other vertex, clips it off, and repeats.
    // Complexity: O(N^2) worst case (N-2 ears found, each scan over remaining ~N vertices with an O(N) containment check).
    // Input:  none (reads Vertices, LOCAL space).
    // Output: none (fills Convex_Polygons with triangles in LOCAL space; on degenerate/self-intersecting input, stops early and leaves whatever was already clipped).
    void Concave_decomposition(){
      Convex_Polygons.clear();
      vector<Point<T>> Working = Vertices;
      int N = (int)Working.size();
      if(N < 3) return;

      // Force a consistent (CCW) winding for the ear-clip convexity test.
      T Signed_area = 0;
      for(int i = 0; i < N; i++){
        Point<T>&A = Working[i];
        Point<T>&B = Working[(i + 1) % N];
        Signed_area += A.x * B.y - B.x * A.y;
      }
      if(Signed_area < 0) reverse(Working.begin(), Working.end());

      while(Working.size() > 3){
        int M = (int)Working.size();
        bool Found_ear = false;
        for(int i = 0; i < M; i++){
          int Prev_i = (i - 1 + M) % M;
          int Next_i = (i + 1) % M;
          Point<T> Prev = Working[Prev_i];
          Point<T> Curr = Working[i];
          Point<T> Next = Working[Next_i];
          if(Cross(Prev, Curr, Next) <= 0) continue; // reflex vertex, can't be an ear

          bool Contains_other = false;
          for(int j = 0; j < M; j++){
            if(j == Prev_i || j == i || j == Next_i) continue;
            if(Point_in_triangle(Working[j], Prev, Curr, Next)){
              Contains_other = true;
              break;
            }
          }
          if(Contains_other) continue;

          Convex_Polygons.push_back({Prev, Curr, Next});
          Working.erase(Working.begin() + i);
          Found_ear = true;
          break;
        }
        if(!Found_ear) break; // degenerate/self-intersecting input, bail out safely
      }
      if(Working.size() == 3)
        Convex_Polygons.push_back(Working);
    }

    // INFO: (Re)builds all LOCAL-space geometry (Vertices, Bounding_box, Convex_Polygons) from a point set. Does NOT touch Origin.
    // Algorithm: store vertices, then From_points() + Concave_decomposition() (see those for their own complexity).
    // Complexity: O(N^2) dominated by Concave_decomposition, N = Points.size().
    // Input:  Points, polygon vertices already expressed in LOCAL space.
    // Output: none (mutates Vertices, Number_of_nodes, Bounding_box, Convex_Polygons).
    void Build(const vector<Point<T>>&Points){
      Vertices = Points;
      Number_of_nodes = (int)Points.size();
      Bounding_box = Rectangle<T>::From_points(Vertices);
      Concave_decomposition();
    }

  public:
    Hitbox() : Number_of_nodes(0) {}
    Hitbox(const vector<Point<T>>&Points){ Build(Points); }
    // Starts the hitbox at a given world-space Origin instead of the default {0,0}.
    Hitbox(const vector<Point<T>>&Points, Point<T> Start_origin){
      Origin = Start_origin;
      Build(Points);
    }

    // INFO: Tests whether a WORLD-space point falls inside this hitbox.
    // Algorithm: shift into LOCAL space, then a cheap Rectangle bounding-box reject before the exact ray-casting Point_in_polygon test.
    // Complexity: O(1) on bounding-box reject, else O(N) for the polygon test, N = Vertices.size().
    // Input:  Check, a point in WORLD space.
    // Output: true if Check lies inside the polygon.
    bool Point_in_hitbox(Point<T> Check) const{
      Point<T> Local_check = Check - Origin;
      if(!Bounding_box.Contains_point(Local_check)) return false;
      return Point_in_polygon(Local_check, Vertices);
    }

    // INFO: Tests whether this hitbox and Other overlap.
    // Algorithm: broad phase Rectangle::Intersect on the two WORLD-space bounding boxes, then narrow phase SAT (Convex_intersect) over every pair of convex pieces, each translated into WORLD space.
    // Complexity: O(1) broad phase; O(P_a * P_b * K) narrow phase, where P_a/P_b are convex-piece counts and K is the average per-pair SAT cost.
    // Input:  Other, another Hitbox (its own Origin/geometry are independent of this one).
    // Output: true if any convex piece of this overlaps any convex piece of Other.
    bool Intersects(const Hitbox<T>&Other) const{
      // Broad phase: compare bounding boxes in world space (local box + origin each).
      if(!Bounding_box.Translated(Origin).Intersect(Other.Bounding_box.Translated(Other.Origin)))
        return false;

      // Narrow phase: translate each convex piece into world space before SAT.
      for(const vector<Point<T>>&Piece_a : Convex_Polygons){
        vector<Point<T>> World_a = Translated_polygon(Piece_a, Origin);
        for(const vector<Point<T>>&Piece_b : Other.Convex_Polygons){
          vector<Point<T>> World_b = Translated_polygon(Piece_b, Other.Origin);
          if(Convex_intersect(World_a, World_b))
            return true;
        }
      }
      return false;
    }

    // INFO: Tests whether a WORLD-space circle overlaps this hitbox.
    // Algorithm: shift into LOCAL space; cheap AABB-vs-circle reject, then exact test as (center inside polygon) OR (circle within Radius of any edge segment).
    // Complexity: O(1) reject; else O(N) for the polygon + per-edge distance checks, N = Vertices.size().
    // Input:  Center, circle center in WORLD space; Radius, circle radius.
    // Output: true if the circle touches or overlaps the polygon.
    bool Intersects_circle(Point<T> Center, double Radius) const{
      Point<T> Local_center = Center - Origin;
      const Point<T>&BL = Bounding_box.Corners[0];
      const Point<T>&BR = Bounding_box.Corners[1];
      const Point<T>&BB = Bounding_box.Corners[2];
      if(Local_center.x + Radius < BL.x || Local_center.x - Radius > BR.x ||
         Local_center.y - Radius > BR.y || Local_center.y + Radius < BB.y)
        return false;
      if(Point_in_polygon(Local_center, Vertices)) return true;
      int N = (int)Vertices.size();
      for(int i = 0; i < N; i++){
        Point<T> A = Vertices[i];
        Point<T> B = Vertices[(i + 1) % N];
        if(Point_segment_distance(Local_center, A, B) <= Radius) return true;
      }
      return false;
    }

    // INFO: Moves the hitbox by translating only Origin; Vertices/Convex_Polygons/Bounding_box (all LOCAL space) are never touched.
    // Algorithm: single point addition.
    // Complexity: O(1).
    // Input:  Delta, world-space translation.
    // Output: none (mutates Origin).
    void Move(Point<T> Delta){ Origin = Origin + Delta; }

    // INFO: Directly sets the hitbox's world-space Origin (teleport, as opposed to Move's relative shift).
    // Algorithm: assignment.
    // Complexity: O(1).
    // Input:  New_origin, world-space position.
    // Output: none (mutates Origin).
    void Set_origin(Point<T> New_origin){ Origin = New_origin; }

    // INFO: Loads a polygon from disk and rebuilds all LOCAL-space geometry from it.
    // Algorithm: read count + "x y" pairs, then Build() (see Build for its own complexity).
    // Complexity: O(N) I/O + O(N^2) Build, N = vertex count in the file.
    // Input:  Path, file with vertex count on line 1 and one "x y" pair per line after;
    //         Keep_origin, if false (default) resets Origin to {0,0}, if true leaves Origin as-is.
    // Output: none (mutates Vertices, Number_of_nodes, Bounding_box, Convex_Polygons, and optionally Origin).
    void Load_from_file(const string&Path, bool Keep_origin = false){
      ifstream In(Path);
      int N; In >> N;
      vector<Point<T>> Points(N);
      for(int i = 0; i < N; i++) In >> Points[i].x >> Points[i].y;
      if(!Keep_origin) Origin = Point<T>{0, 0};
      Build(Points);
    }

    // INFO: Writes the LOCAL-space polygon to disk in the same format Load_from_file expects.
    // Algorithm: write count, then one "x y" line per vertex. Origin is intentionally NOT saved.
    // Complexity: O(N) I/O, N = Vertices.size().
    // Input:  Path, destination file.
    // Output: none (writes to Path).
    void Save_to_file(const string&Path) const{
      ofstream Out(Path);
      Out << Vertices.size() << '\n';
      for(const Point<T>&P : Vertices) Out << P.x << ' ' << P.y << '\n';
    }

    // Plain O(1) accessors. Vertices/Convex_Polygons/Bounding_box are LOCAL space
    // (relative to Origin, unaffected by Move); the Get_world_* versions below
    // return the same data translated into WORLD space (local + Origin).
    Point<T> Get_origin()                                  const {return Origin;}
    const vector<Point<T>>& Get_vertices()                 const {return Vertices;}
    const vector<vector<Point<T>>>& Get_convex_polygons()  const {return Convex_Polygons;}
    const Rectangle<T>& Get_bounding_box()                 const {return Bounding_box;}
    int Get_node_count()                                   const {return Number_of_nodes;}

    // INFO: WORLD-space vertices, computed on demand (e.g. for rendering).
    // Algorithm: Translated_polygon(Vertices, Origin).
    // Complexity: O(N), N = Vertices.size().
    // Input:  none.
    // Output: new vector, Vertices shifted by Origin.
    vector<Point<T>> Get_world_vertices() const {return Translated_polygon(Vertices, Origin);}

    // INFO: WORLD-space convex decomposition, computed on demand.
    // Algorithm: Translated_polygon() applied to each piece of Convex_Polygons.
    // Complexity: O(N), N = total vertices across all convex pieces.
    // Input:  none.
    // Output: new vector of pieces, each shifted by Origin.
    vector<vector<Point<T>>> Get_world_convex_polygons() const {
      vector<vector<Point<T>>> Out;
      Out.reserve(Convex_Polygons.size());
      for(const vector<Point<T>>&Piece : Convex_Polygons)
        Out.push_back(Translated_polygon(Piece, Origin));
      return Out;
    }

    // INFO: WORLD-space bounding box, computed on demand.
    // Algorithm: Rectangle::Translated(Origin).
    // Complexity: O(1) (fixed 4 corners).
    // Input:  none.
    // Output: new Rectangle, Bounding_box shifted by Origin.
    Rectangle<T> Get_world_bounding_box() const {return Bounding_box.Translated(Origin);}
};
