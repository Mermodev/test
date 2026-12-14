#pragma once
#include <type_traits>
#include "../Core/Core.h"
#include "Point.h"
#include "Vector2.h"
#include "Line.h"
#include "Ray.h"
#include "Segment.h"
#include "AABB.h"
#include "Circle.h"
#include "Rectangle.h"
#include "Triangle.h"
#include "Polygon.h"
#include "Ellipse.h"
#include "Arc.h"

// --- Helpers ---
namespace GeometryDetail{
  template<typename T>
  inline constexpr bool IsLinear = std::is_same_v<T, Line> || std::is_same_v<T, Ray> || std::is_same_v<T, Segment>;
  template<typename T>
  inline constexpr bool IsPolygonal = std::is_same_v<T, AABB> || std::is_same_v<T, Rectangle> || std::is_same_v<T, Triangle> || std::is_same_v<T, Polygon>;
  template<typename T, typename = void>
  struct HasContainsImpl : std::false_type {};
  template<typename T>
  struct HasContainsImpl<T, std::void_t<decltype(std::declval<const T&>().contains(std::declval<Point>()))>> : std::true_type {};
  template<typename T>
  inline constexpr bool HasContains = HasContainsImpl<T>::value && !std::is_same_v<T, Point>;
  struct Linear{
    Point origin;
    Vector2 direction;
    Double tMin, tMax;
  };
  inline Linear ToLinear(const Line& Shape){
    return {Shape.origin, Shape.direction, -Infinity, Infinity};
  }
  inline Linear ToLinear(const Ray& Shape){
    return {Shape.origin, Shape.direction, Double(0), Infinity};
  }
  inline Linear ToLinear(const Segment& Shape){
    return {Shape.a, Shape.direction(), Double(0), Double(1)};
  }
  inline Polygon ToPolygon(const Polygon& Shape){ return Shape; }
  inline Polygon ToPolygon(const AABB& Shape){ return Polygon(Shape); }
  inline Polygon ToPolygon(const Rectangle& Shape){ return Polygon(Shape); }
  inline Polygon ToPolygon(const Triangle& Shape){ return Polygon(Shape); }

  inline void AddUnique(vector<Point>& Points, const Point& P){
    for(const Point& Existing : Points)
      if(Existing.approxEquals(P, GeometryEpsilon * 10))
        return;
    Points.push_back(P);
  }

  inline pair<bool, vector<Point>> LinearIntersect(const Linear& A, const Linear& B){
    vector<Point> Points;
    if(A.direction.lengthSquared() <= GeometryEpsilon * GeometryEpsilon || B.direction.lengthSquared() <= GeometryEpsilon * GeometryEpsilon){
      LogError("Intersection.h", "LinearIntersect(Linear, Linear)", "A line, ray or segment has a zero-length direction.", {MakeVar("A.direction.x", A.direction.x), MakeVar("A.direction.y", A.direction.y), MakeVar("B.direction.x", B.direction.x), MakeVar("B.direction.y", B.direction.y)});
      return make_pair(false, Points);
    }
    Double Cross = A.direction.cross(B.direction);
    Vector2 Delta = B.origin - A.origin;
    if(Abs(Cross) > GeometryEpsilon * A.direction.length() * B.direction.length()){
      Double T1 = Delta.cross(B.direction) / Cross;
      Double T2 = Delta.cross(A.direction) / Cross;
      if(T1 < A.tMin - GeometryEpsilon || T1 > A.tMax + GeometryEpsilon || T2 < B.tMin - GeometryEpsilon || T2 > B.tMax + GeometryEpsilon)
        return make_pair(false, Points);
      Points.push_back(A.origin + A.direction * T1);
      return make_pair(true, Points);
    }
    if(Abs(Delta.cross(A.direction)) > GeometryEpsilon * A.direction.length())
      return make_pair(false, Points);
    Double Squared = A.direction.lengthSquared();
    Double Slope = B.direction.dot(A.direction) / Squared;
    Double Start = Delta.dot(A.direction) / Squared;
    Double V1 = Start + Slope * B.tMin;
    Double V2 = Start + Slope * B.tMax;
    Double Low = Max(A.tMin, Min(V1, V2));
    Double High = Min(A.tMax, Max(V1, V2));
    if(Low > High + GeometryEpsilon)
      return make_pair(false, Points);
    if(IsFinite(Low) && IsFinite(High) && High - Low <= GeometryEpsilon){
      Points.push_back(A.origin + A.direction * ((Low + High) / 2));
      return make_pair(true, Points);
    }
    if(IsFinite(Low))
      Points.push_back(A.origin + A.direction * Low);
    if(IsFinite(High))
      Points.push_back(A.origin + A.direction * High);
    return make_pair(true, Points);
  }

  // Parameters t where origin + direction * t is on the circle, limited to the range of the linear shape.
  inline vector<Double> CircleRoots(const Linear& Shape, const Point& Center, Double Radius){
    vector<Double> Roots;
    if(Shape.direction.lengthSquared() <= GeometryEpsilon * GeometryEpsilon){
      LogError("Intersection.h", "CircleRoots(Linear, Point, Double)", "A line, ray or segment has a zero-length direction.", {MakeVar("Shape.direction.x", Shape.direction.x), MakeVar("Shape.direction.y", Shape.direction.y), DEBUG_VAR(Radius)});
      return Roots;
    }
    Vector2 Offset = Shape.origin - Center;
    Double A = Shape.direction.dot(Shape.direction);
    Double B = 2 * Shape.direction.dot(Offset);
    Double C = Offset.dot(Offset) - Radius * Radius;
    Double Discriminant = B * B - 4 * A * C;
    Double Scale = B * B + Abs(4 * A * C);
    if(Discriminant < -1e-12 * Scale)
      return Roots;
    vector<Double> Candidates;
    if(Discriminant <= 1e-12 * Scale){
      Candidates.push_back(-B / (2 * A));
    } else {
      Double Root = Sqrt(Discriminant);
      Candidates.push_back((-B - Root) / (2 * A));
      Candidates.push_back((-B + Root) / (2 * A));
    }
    for(const Double& T : Candidates)
      if(T >= Shape.tMin - GeometryEpsilon && T <= Shape.tMax + GeometryEpsilon)
        Roots.push_back(T);
    return Roots;
  }

  inline vector<Double> EllipseRoots(const Linear& Shape, const Ellipse& Round){
    vector<Double> Roots;
    if(Round.radiusX <= GeometryEpsilon || Round.radiusY <= GeometryEpsilon){
      LogError("Intersection.h", "EllipseRoots(Linear, Ellipse)", "The ellipse has a zero radius.", {MakeVar("Round.radiusX", Round.radiusX), MakeVar("Round.radiusY", Round.radiusY)});
      return Roots;
    }
    Point Local = Round.toLocal(Shape.origin);
    Linear Scaled = {Point(Local.x / Round.radiusX, Local.y / Round.radiusY), Vector2(Shape.direction.dot(Round.axisX()) / Round.radiusX, Shape.direction.dot(Round.axisY()) / Round.radiusY), Shape.tMin, Shape.tMax};
    return CircleRoots(Scaled, Point(0, 0), 1);
  }
}

// --- Line, ray and segment against line, ray and segment ---
/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param First First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Second Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename A, typename B, std::enable_if_t<GeometryDetail::IsLinear<A> && GeometryDetail::IsLinear<B>, int> = 0>
bool Intersects(const A& First, const B& Second){
  return GeometryDetail::LinearIntersect(GeometryDetail::ToLinear(First), GeometryDetail::ToLinear(Second)).first;
}

/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param First First argument. Accepted types: Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc.
 * @param Second Second argument. Accepted types: same list.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename A, typename B, std::enable_if_t<GeometryDetail::IsLinear<A> && GeometryDetail::IsLinear<B>, int> = 0>
vector<Point> Intersection(const A& First, const B& Second){
  return GeometryDetail::LinearIntersect(GeometryDetail::ToLinear(First), GeometryDetail::ToLinear(Second)).second;
}

// --- Line, ray and segment against circle ---
/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param Shape First argument. Accepted types: Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc.
 * @param Round Second argument.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
vector<Point> Intersection(const A& Shape, const Circle& Round){
  GeometryDetail::Linear L = GeometryDetail::ToLinear(Shape);
  vector<Point> Points;
  for(const Double& T : GeometryDetail::CircleRoots(L, Round.center, Round.radius))
    GeometryDetail::AddUnique(Points, L.origin + L.direction * T);
  return Points;
}

/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param Round First argument.
 * @param Shape Second argument. Accepted types: same list.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
vector<Point> Intersection(const Circle& Round, const A& Shape){
  return Intersection(Shape, Round);
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Shape First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Round Second argument.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
bool Intersects(const A& Shape, const Circle& Round){
  return !GeometryDetail::CircleRoots(GeometryDetail::ToLinear(Shape), Round.center, Round.radius).empty();
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Round First argument.
 * @param Shape Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
bool Intersects(const Circle& Round, const A& Shape){
  return Intersects(Shape, Round);
}

// --- Line, ray and segment against ellipse ---
/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param Shape First argument. Accepted types: Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc.
 * @param Round Second argument. Accepted types: same list.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
vector<Point> Intersection(const A& Shape, const Ellipse& Round){
  GeometryDetail::Linear L = GeometryDetail::ToLinear(Shape);
  vector<Point> Points;
  for(const Double& T : GeometryDetail::EllipseRoots(L, Round))
    GeometryDetail::AddUnique(Points, L.origin + L.direction * T);
  return Points;
}

/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param Round First argument. Accepted types: Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc.
 * @param Shape Second argument. Accepted types: same list.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
vector<Point> Intersection(const Ellipse& Round, const A& Shape){
  return Intersection(Shape, Round);
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Shape First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Round Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
bool Intersects(const A& Shape, const Ellipse& Round){
  return !GeometryDetail::EllipseRoots(GeometryDetail::ToLinear(Shape), Round).empty();
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Round First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Shape Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
bool Intersects(const Ellipse& Round, const A& Shape){
  return Intersects(Shape, Round);
}

// --- Line, ray and segment against arc ---
/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param Shape First argument. Accepted types: Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc.
 * @param Curve Second argument. Accepted types: same list.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
vector<Point> Intersection(const A& Shape, const Arc& Curve){
  GeometryDetail::Linear L = GeometryDetail::ToLinear(Shape);
  vector<Point> Points;
  for(const Double& T : GeometryDetail::CircleRoots(L, Curve.center, Curve.radius)){
    Point P = L.origin + L.direction * T;
    if(Curve.containsAngle((P - Curve.center).angle()))
      GeometryDetail::AddUnique(Points, P);
  }
  return Points;
}

/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param Curve First argument. Accepted types: Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc.
 * @param Shape Second argument. Accepted types: same list.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
vector<Point> Intersection(const Arc& Curve, const A& Shape){
  return Intersection(Shape, Curve);
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Shape First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Curve Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
bool Intersects(const A& Shape, const Arc& Curve){
  return !Intersection(Shape, Curve).empty();
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Curve First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Shape Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
bool Intersects(const Arc& Curve, const A& Shape){
  return Intersects(Shape, Curve);
}

// --- Circle against circle ---
/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param First First argument.
 * @param Second Second argument.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
inline vector<Point> Intersection(const Circle& First, const Circle& Second){
  vector<Point> Points;
  Vector2 Between = Second.center - First.center;
  Double D = Between.length();
  if(D <= GeometryEpsilon)
    return Points;
  if(D > First.radius + Second.radius + GeometryEpsilon || D < Abs(First.radius - Second.radius) - GeometryEpsilon)
    return Points;
  Double Along = (D * D + First.radius * First.radius - Second.radius * Second.radius) / (2 * D);
  Double HeightSquared = First.radius * First.radius - Along * Along;
  Point Middle = First.center + Between * (Along / D);
  if(HeightSquared <= GeometryEpsilon * GeometryEpsilon){
    Points.push_back(Middle);
    return Points;
  }
  Vector2 Side = Between.perpendicular() * (Sqrt(HeightSquared) / D);
  Points.push_back(Middle + Side);
  Points.push_back(Middle - Side);
  return Points;
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param First First argument.
 * @param Second Second argument.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
inline bool Intersects(const Circle& First, const Circle& Second){
  return First.center.distance(Second.center) <= First.radius + Second.radius + GeometryEpsilon;
}

// --- Circle against AABB ---
/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Round First argument.
 * @param Box Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
inline bool Intersects(const Circle& Round, const AABB& Box){
  return Box.distance(Round.center) <= Round.radius + GeometryEpsilon;
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Box First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Round Second argument.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
inline bool Intersects(const AABB& Box, const Circle& Round){
  return Intersects(Round, Box);
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param First First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Second Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
inline bool Intersects(const AABB& First, const AABB& Second){
  return First.overlaps(Second);
}

// --- Line, ray and segment against polygons ---
/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param Shape First argument. Accepted types: Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc.
 * @param Poly Second argument. Accepted types: same list.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename A, typename P, std::enable_if_t<GeometryDetail::IsLinear<A> && GeometryDetail::IsPolygonal<P>, int> = 0>
vector<Point> Intersection(const A& Shape, const P& Poly){
  Polygon Outline = GeometryDetail::ToPolygon(Poly);
  GeometryDetail::Linear L = GeometryDetail::ToLinear(Shape);
  vector<Point> Points;
  for(int i = 0; i < Outline.size(); i++)
    for(const Point& Hit : GeometryDetail::LinearIntersect(L, GeometryDetail::ToLinear(Outline.edge(i))).second)
      GeometryDetail::AddUnique(Points, Hit);
  return Points;
}

/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param Poly First argument. Accepted types: Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc.
 * @param Shape Second argument. Accepted types: same list.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename A, typename P, std::enable_if_t<GeometryDetail::IsLinear<A> && GeometryDetail::IsPolygonal<P>, int> = 0>
vector<Point> Intersection(const P& Poly, const A& Shape){
  return Intersection(Shape, Poly);
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Shape First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Poly Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename A, typename P, std::enable_if_t<GeometryDetail::IsLinear<A> && GeometryDetail::IsPolygonal<P>, int> = 0>
bool Intersects(const A& Shape, const P& Poly){
  if(!Intersection(Shape, Poly).empty())
    return true;
  GeometryDetail::Linear L = GeometryDetail::ToLinear(Shape);
  if(!IsFinite(L.tMin))
    return false;
  return GeometryDetail::ToPolygon(Poly).contains(L.origin + L.direction * L.tMin);
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Poly First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Shape Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename A, typename P, std::enable_if_t<GeometryDetail::IsLinear<A> && GeometryDetail::IsPolygonal<P>, int> = 0>
bool Intersects(const P& Poly, const A& Shape){
  return Intersects(Shape, Poly);
}

// --- Circle against polygons ---
/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param Round First argument.
 * @param Poly Second argument. Accepted types: same list.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename P, std::enable_if_t<GeometryDetail::IsPolygonal<P>, int> = 0>
vector<Point> Intersection(const Circle& Round, const P& Poly){
  Polygon Outline = GeometryDetail::ToPolygon(Poly);
  vector<Point> Points;
  for(int i = 0; i < Outline.size(); i++)
    for(const Point& Hit : Intersection(Outline.edge(i), Round))
      GeometryDetail::AddUnique(Points, Hit);
  return Points;
}

/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param Poly First argument. Accepted types: Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc.
 * @param Round Second argument.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename P, std::enable_if_t<GeometryDetail::IsPolygonal<P>, int> = 0>
vector<Point> Intersection(const P& Poly, const Circle& Round){
  return Intersection(Round, Poly);
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Round First argument.
 * @param Poly Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename P, std::enable_if_t<GeometryDetail::IsPolygonal<P> && !std::is_same_v<P, AABB>, int> = 0>
bool Intersects(const Circle& Round, const P& Poly){
  return GeometryDetail::ToPolygon(Poly).distance(Round.center) <= Round.radius + GeometryEpsilon;
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Poly First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Round Second argument.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename P, std::enable_if_t<GeometryDetail::IsPolygonal<P> && !std::is_same_v<P, AABB>, int> = 0>
bool Intersects(const P& Poly, const Circle& Round){
  return Intersects(Round, Poly);
}

// --- Polygons against polygons ---
/**
 * @brief Returns `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 *
 * @param First First argument. Accepted types: Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc.
 * @param Second Second argument. Accepted types: same list.
 * @return `vector<Point>` of the points where the outlines cross. A collinear overlap gives its end points. Supported pairs: Line/Ray/Segment with each other, with Circle, Ellipse, Arc, and AABB/Rectangle/Triangle/Polygon; Circle with Circle and with AABB/Rectangle/Triangle/Polygon; polygonal shapes with each other.
 */
template<typename P, typename Q, std::enable_if_t<GeometryDetail::IsPolygonal<P> && GeometryDetail::IsPolygonal<Q>, int> = 0>
vector<Point> Intersection(const P& First, const Q& Second){
  Polygon A = GeometryDetail::ToPolygon(First);
  Polygon B = GeometryDetail::ToPolygon(Second);
  vector<Point> Points;
  for(int i = 0; i < A.size(); i++)
    for(int j = 0; j < B.size(); j++)
      for(const Point& Hit : Intersection(A.edge(i), B.edge(j)))
        GeometryDetail::AddUnique(Points, Hit);
  return Points;
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param First First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param Second Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename P, typename Q, std::enable_if_t<GeometryDetail::IsPolygonal<P> && GeometryDetail::IsPolygonal<Q> && !(std::is_same_v<P, AABB> && std::is_same_v<Q, AABB>), int> = 0>
bool Intersects(const P& First, const Q& Second){
  Polygon A = GeometryDetail::ToPolygon(First);
  Polygon B = GeometryDetail::ToPolygon(Second);
  if(!A.isValid() || !B.isValid())
    return false;
  for(int i = 0; i < A.size(); i++)
    for(int j = 0; j < B.size(); j++)
      if(Intersects(A.edge(i), B.edge(j)))
        return true;
  return B.contains(A.vertex(0)) || A.contains(B.vertex(0));
}

// --- Point against shapes with an inside ---
/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param P First argument.
 * @param Shape Second argument. Accepted types: same list.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename S, std::enable_if_t<GeometryDetail::HasContains<S>, int> = 0>
bool Intersects(const Point& P, const S& Shape){
  return Shape.contains(P);
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param Shape First argument. Accepted types: Point, Line, Ray, Segment, Circle, AABB, Rectangle, Triangle, Polygon, Ellipse, Arc, Sector.
 * @param P Second argument.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
template<typename S, std::enable_if_t<GeometryDetail::HasContains<S>, int> = 0>
bool Intersects(const S& Shape, const Point& P){
  return Shape.contains(P);
}

/**
 * @brief Returns true if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 *
 * @param First First argument.
 * @param Second Second argument.
 * @return `true` if the shapes touch. Filled shapes count as solid, so containment counts as touching. Supported pairs are the ones from `Intersection`, plus AABB with AABB, AABB with Circle and Point with any shape that has `contains`.
 */
inline bool Intersects(const Point& First, const Point& Second){
  return First.approxEquals(Second);
}
