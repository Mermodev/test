#pragma once
#include "../Core/Core.h"
#include "Point.h"
#include "AABB.h"
#include "Segment.h"
#include "Triangle.h"
#include "Rectangle.h"
#include "Orientation.h"

/**
 * @brief Convex or concave polygon, field `vertices`. Can be built from a vertex list, Triangle, AABB or Rectangle.
 */
struct Polygon{
  // --- Data ---
  vector<Point> vertices;

  // --- Constructors ---
  /**
   * @brief Constructs a default Polygon.
   */
  Polygon() {}
  /**
   * @brief Constructs a Polygon from a `vector`.
   *
   * @param _vertices Polygon vertices, in order.
   */
  Polygon(vector<Point> _vertices) : vertices(_vertices){
    if(vertices.size() < 3)
      LogError("Polygon.h", "Polygon(vector<Point>)", "A polygon needs at least 3 vertices.", {MakeVar("_vertices.size()", _vertices.size())});
  }
  /**
   * @brief Constructs a Polygon from a `Triangle`.
   *
   * @param Shape The shape.
   */
  Polygon(const Triangle& Shape) : vertices({Shape.a, Shape.b, Shape.c}) {}
  /**
   * @brief Constructs a Polygon from a `AABB`.
   *
   * @param Shape The shape.
   */
  Polygon(const AABB& Shape) : vertices(Shape.corners().begin(), Shape.corners().end()) {}
  /**
   * @brief Constructs a Polygon from a `Rectangle`.
   *
   * @param Shape The shape.
   */
  Polygon(const Rectangle& Shape){
    array<Point, 4> C = Shape.corners();
    vertices.assign(C.begin(), C.end());
  }

  // --- Accessors ---
  /**
   * @brief Size (access the parts).
   *
   * @return A value of type `int`.
   */
  int size() const{
    return int(vertices.size());
  }
  /**
   * @brief Is valid (classify the polygon).
   *
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool isValid() const{
    return vertices.size() >= 3;
  }
  /**
   * @brief Vertex (access the parts).
   *
   * @param Index Zero based index.
   * @return A value of type `Point`.
   */
  Point vertex(int Index) const{
    if(Index < 0 || Index >= size()){
      LogError("Polygon.h", "Polygon::vertex(int)", "Index is out of range.", {DEBUG_VAR(Index), MakeVar("size()", size())});
      return Point();
    }
    return vertices[Index];
  }
  /**
   * @brief Edge (access the parts).
   *
   * @param Index Zero based index.
   * @return A value of type `Segment`.
   */
  Segment edge(int Index) const{
    if(Index < 0 || Index >= size()){
      LogError("Polygon.h", "Polygon::edge(int)", "Index is out of range.", {DEBUG_VAR(Index), MakeVar("size()", size())});
      return Segment();
    }
    return Segment(vertices[Index], vertices[(Index + 1) % size()]);
  }

  // --- Measures ---
  /**
   * @brief Returns the signed area.
   *
   * @return The signed area.
   */
  Double signedArea() const{
    Double Sum = 0;
    for(int i = 0; i < size(); i++)
      Sum += vertices[i].toVector().cross(vertices[(i + 1) % size()].toVector());
    return Sum / 2;
  }
  /**
   * @brief Returns the area.
   *
   * @return The area.
   */
  Double area() const{
    return Abs(signedArea());
  }
  /**
   * @brief Returns the perimeter.
   *
   * @return The perimeter.
   */
  Double perimeter() const{
    Double Sum = 0;
    for(int i = 0; i < size(); i++)
      Sum += edge(i).length();
    return Sum;
  }
  /**
   * @brief Returns the centroid.
   *
   * @return The centroid.
   */
  Point centroid() const{
    Double Doubled = signedArea() * 2;
    if(Abs(Doubled) <= GeometryEpsilon){
      LogError("Polygon.h", "Polygon::centroid()", "The polygon has zero area.", {MakeVar("size()", size()), DEBUG_VAR(Doubled)});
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
  /**
   * @brief Returns the bounding AABB.
   *
   * @return The bounding AABB.
   */
  AABB bounds() const{
    return AABB::fromPoints(vertices);
  }

  // --- Orientation ---
  /**
   * @brief Is counter clockwise (classify the polygon).
   *
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool isCounterClockwise() const{
    return signedArea() > 0;
  }
  /**
   * @brief Reverse (change the vertex order).
   */
  void reverse(){
    std::reverse(vertices.begin(), vertices.end());
  }
  /**
   * @brief Make counter clockwise (change the vertex order).
   */
  void makeCounterClockwise(){
    if(signedArea() < 0)
      reverse();
  }

  // --- Shape classification ---
  /**
   * @brief Is convex (classify the polygon).
   *
   * @return `true` if the condition holds, otherwise `false`.
   */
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
  /**
   * @brief Is simple (classify the polygon).
   *
   * @return `true` if the condition holds, otherwise `false`.
   */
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
  /**
   * @brief Tests if P is on the outline.
   *
   * @param P The point to test.
   * @param Tol Tolerance used for the comparison.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool onBoundary(const Point& P, Double Tol = GeometryEpsilon) const{
    for(int i = 0; i < size(); i++)
      if(edge(i).contains(P, Tol))
        return true;
    return false;
  }
  // Boundary counts as inside.
  /**
   * @brief Tests if P is inside or on the boundary.
   *
   * @param P The point to test.
   * @return `true` if the condition holds, otherwise `false`.
   */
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
  /**
   * @brief Returns the closest boundary point.
   *
   * @param P The point to test.
   * @return The closest boundary point.
   */
  Point closestBoundaryPoint(const Point& P) const{
    if(size() == 0){
      LogCritical("Polygon.h", "Polygon::closestBoundaryPoint(Point)", "The polygon is empty.", {MakeVar("P.x", P.x), MakeVar("P.y", P.y)});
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
  /**
   * @brief Returns the closest point.
   *
   * @param P The point to test.
   * @return The closest point.
   */
  Point closestPoint(const Point& P) const{
    return contains(P) ? P : closestBoundaryPoint(P);
  }
  /**
   * @brief Returns the distance to the filled polygon.
   *
   * @param P The point to test.
   * @return The distance to the filled polygon.
   */
  Double distance(const Point& P) const{
    return closestPoint(P).distance(P);
  }

  // --- Transformation ---
  /**
   * @brief Computes `this + Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Polygon operator+ (const Vector2& Offset) const{
    Polygon Out = *this;
    Out += Offset;
    return Out;
  }
  /**
   * @brief Computes `this - Offset`.
   *
   * @param Offset Translation offset.
   * @return The result of the operation.
   */
  Polygon operator- (const Vector2& Offset) const{
    return *this + (-Offset);
  }
  /**
   * @brief Computes `this += Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Polygon& operator+= (const Vector2& Offset){
    for(Point& P : vertices)
      P += Offset;
    return *this;
  }
  /**
   * @brief Computes `this -= Offset` in place.
   *
   * @param Offset Translation offset.
   * @return Reference to this object.
   */
  Polygon& operator-= (const Vector2& Offset){
    return *this += (-Offset);
  }
  /**
   * @brief Rotate (transform in place).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Radians Angle (radians, or a `Degree`).
   */
  void rotate(const Point& Pivot, Double Radians){
    for(Point& P : vertices)
      P.rotate(Pivot, Radians);
  }
  /**
   * @brief Rotate (transform in place).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Angle Angle (radians, or a `Degree`).
   */
  void rotate(const Point& Pivot, const Degree& Angle){
    rotate(Pivot, Angle.radians);
  }
  /**
   * @brief Scale (transform in place).
   *
   * @param Pivot Point to rotate or scale around.
   * @param Factor Factor (`Double`).
   */
  void scale(const Point& Pivot, Double Factor){
    for(Point& P : vertices)
      P = Pivot + (P - Pivot) * Factor;
  }

  // --- Triangulation helper (fan, valid only for convex polygons) ---
  /**
   * @brief Returns a triangle fan (convex polygons only).
   *
   * @return A triangle fan (convex polygons only).
   */
  vector<Triangle> fan() const{
    vector<Triangle> Out;
    if(!isConvex()){
      LogError("Polygon.h", "Polygon::fan()", "Fan triangulation needs a convex polygon.", {MakeVar("size()", size())});
      return Out;
    }
    for(int i = 1; i + 1 < size(); i++)
      Out.push_back(Triangle(vertices[0], vertices[i], vertices[i + 1]));
    return Out;
  }

  // --- Comparison operators ---
  /**
   * @brief Tests `this == Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator== (const Polygon& Other) const{
    if(size() != Other.size())
      return false;
    for(int i = 0; i < size(); i++)
      if(!vertices[i].approxEquals(Other.vertices[i]))
        return false;
    return true;
  }
  /**
   * @brief Tests `this != Other`.
   *
   * @param Other The other object.
   * @return `true` if the condition holds, otherwise `false`.
   */
  bool operator!= (const Polygon& Other) const{
    return !(*this == Other);
  }

  private:
    // --- Internal helpers ---
    /**
     * @brief Helper function (segments touch).
     *
     * @param First The `First` argument.
     * @param Second The `Second` argument.
     * @return `true` if the condition holds, otherwise `false`.
     */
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
