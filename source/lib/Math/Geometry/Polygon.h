#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"
#include "Segment.h"
#include "Triangle.h"
#include "Rectangle.h"
#include "Orientation.h"

struct Polygon{
  // --- Data ---
  vector<Point> vertices;

  // --- Constructors ---
  Polygon() {}
  Polygon(vector<Point> _vertices) : vertices(_vertices){
    if(vertices.size() < 3)
      LogError("Polygon.h", "Polygon(vector<Point>)", "A polygon needs at least 3 vertices.");
  }
  Polygon(const Triangle& Shape) : vertices({Shape.a, Shape.b, Shape.c}) {}
  Polygon(const AABB& Shape) : vertices(Shape.corners().begin(), Shape.corners().end()) {}
  Polygon(const Rectangle& Shape){
    array<Point, 4> C = Shape.corners();
    vertices.assign(C.begin(), C.end());
  }

  // --- Accessors ---
  int size() const{
    return int(vertices.size());
  }
  bool isValid() const{
    return vertices.size() >= 3;
  }
  Point vertex(int Index) const{
    if(Index < 0 || Index >= size()){
      LogError("Polygon.h", "Polygon::vertex(int)", "Index is out of range.");
      return Point();
    }
    return vertices[Index];
  }
  Segment edge(int Index) const{
    if(Index < 0 || Index >= size()){
      LogError("Polygon.h", "Polygon::edge(int)", "Index is out of range.");
      return Segment();
    }
    return Segment(vertices[Index], vertices[(Index + 1) % size()]);
  }

  // --- Measures ---
  Double signedArea() const{
    Double Sum = 0;
    for(int i = 0; i < size(); i++)
      Sum += vertices[i].toVector().cross(vertices[(i + 1) % size()].toVector());
    return Sum / 2;
  }
  Double area() const{
    return Abs(signedArea());
  }
  Double perimeter() const{
    Double Sum = 0;
    for(int i = 0; i < size(); i++)
      Sum += edge(i).length();
    return Sum;
  }
  Point centroid() const{
    Double Doubled = signedArea() * 2;
    if(Abs(Doubled) <= GeometryEpsilon){
      LogError("Polygon.h", "Polygon::centroid()", "The polygon has zero area.");
      return size() > 0 ? vertices[0] : Point();
    }
    Double X = 0, Y = 0;
    for(int i = 0; i < size(); i++){
      Point P = vertices[i], Q = vertices[(i + 1) % size()];
      Double Cross = P.toVector().cross(Q.toVector());
      X += (P.x + Q.x) * Cross;
      Y += (P.y + Q.y) * Cross;
    }
    return Point(X / (3 * Doubled), Y / (3 * Doubled));
  }
  AABB bounds() const{
    return AABB::fromPoints(vertices);
  }

  // --- Orientation ---
  bool isCounterClockwise() const{
    return signedArea() > 0;
  }
  void reverse(){
    std::reverse(vertices.begin(), vertices.end());
  }
  void makeCounterClockwise(){
    if(signedArea() < 0)
      reverse();
  }

  // --- Shape classification ---
  bool isConvex() const{
    if(size() < 3)
      return false;
    bool HasLeft = false, HasRight = false;
    for(int i = 0; i < size(); i++){
      Direction Turn = Orientation(vertices[i], vertices[(i + 1) % size()], vertices[(i + 2) % size()]);
      if(Turn == Direction::CounterClockwise)
        HasLeft = true;
      else if(Turn == Direction::Clockwise)
        HasRight = true;
    }
    return !(HasLeft && HasRight);
  }
  // True when no two edges that are not neighbours touch each other.
  bool isSimple() const{
    if(size() < 3)
      return false;
    for(int i = 0; i < size(); i++)
      for(int j = i + 1; j < size(); j++){
        if(j == i + 1 || (i == 0 && j == size() - 1))
          continue;
        if(segmentsTouch(edge(i), edge(j)))
          return false;
      }
    return true;
  }

  // --- Containment ---
  bool onBoundary(const Point& P, Double Tol = GeometryEpsilon) const{
    for(int i = 0; i < size(); i++)
      if(edge(i).contains(P, Tol))
        return true;
    return false;
  }
  // Boundary counts as inside.
  bool contains(const Point& P) const{
    if(size() < 3)
      return false;
    if(onBoundary(P))
      return true;
    bool Inside = false;
    for(int i = 0, j = size() - 1; i < size(); j = i++){
      const Point& Pi = vertices[i];
      const Point& Pj = vertices[j];
      if((Pi.y > P.y) != (Pj.y > P.y) && P.x < (Pj.x - Pi.x) * (P.y - Pi.y) / (Pj.y - Pi.y) + Pi.x)
        Inside = !Inside;
    }
    return Inside;
  }

  // --- Closest point ---
  Point closestBoundaryPoint(const Point& P) const{
    if(size() == 0){
      LogError("Polygon.h", "Polygon::closestBoundaryPoint(Point)", "The polygon is empty.");
      return P;
    }
    Point Best = edge(0).closestPoint(P);
    for(int i = 1; i < size(); i++){
      Point Candidate = edge(i).closestPoint(P);
      if(Candidate.distanceSquared(P) < Best.distanceSquared(P))
        Best = Candidate;
    }
    return Best;
  }
  Point closestPoint(const Point& P) const{
    return contains(P) ? P : closestBoundaryPoint(P);
  }
  Double distance(const Point& P) const{
    return closestPoint(P).distance(P);
  }

  // --- Transformation ---
  Polygon operator+ (const Vector2& Offset) const{
    Polygon Out = *this;
    Out += Offset;
    return Out;
  }
  Polygon operator- (const Vector2& Offset) const{
    return *this + (-Offset);
  }
  Polygon& operator+= (const Vector2& Offset){
    for(Point& P : vertices)
      P += Offset;
    return *this;
  }
  Polygon& operator-= (const Vector2& Offset){
    return *this += (-Offset);
  }
  void rotate(const Point& Pivot, Double Radians){
    for(Point& P : vertices)
      P.rotate(Pivot, Radians);
  }
  void rotate(const Point& Pivot, const Degree& Angle){
    rotate(Pivot, Angle.radians);
  }
  void scale(const Point& Pivot, Double Factor){
    for(Point& P : vertices)
      P = Pivot + (P - Pivot) * Factor;
  }

  // --- Triangulation helper (fan, valid only for convex polygons) ---
  vector<Triangle> fan() const{
    vector<Triangle> Out;
    if(!isConvex()){
      LogError("Polygon.h", "Polygon::fan()", "Fan triangulation needs a convex polygon.");
      return Out;
    }
    for(int i = 1; i + 1 < size(); i++)
      Out.push_back(Triangle(vertices[0], vertices[i], vertices[i + 1]));
    return Out;
  }

  // --- Comparison operators ---
  bool operator== (const Polygon& Other) const{
    if(size() != Other.size())
      return false;
    for(int i = 0; i < size(); i++)
      if(!vertices[i].approxEquals(Other.vertices[i]))
        return false;
    return true;
  }
  bool operator!= (const Polygon& Other) const{
    return !(*this == Other);
  }

  private:
    // --- Internal helpers ---
    static bool segmentsTouch(const Segment& First, const Segment& Second){
      Direction O1 = Orientation(First.a, First.b, Second.a);
      Direction O2 = Orientation(First.a, First.b, Second.b);
      Direction O3 = Orientation(Second.a, Second.b, First.a);
      Direction O4 = Orientation(Second.a, Second.b, First.b);
      if(O1 != O2 && O3 != O4)
        return true;
      if(O1 == Direction::Collinear && First.contains(Second.a))
        return true;
      if(O2 == Direction::Collinear && First.contains(Second.b))
        return true;
      if(O3 == Direction::Collinear && Second.contains(First.a))
        return true;
      if(O4 == Direction::Collinear && Second.contains(First.b))
        return true;
      return false;
    }
};
