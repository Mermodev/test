#pragma once
#include "Intersection.h"

// Distance(A, B) is the shortest distance between two shapes, filled shapes are solid so it is 0 when they overlap.

// --- Point against anything with a distance method ---
inline Double Distance(const Point& A, const Point& B){
  return A.distance(B);
}

template<typename S, std::enable_if_t<!std::is_same_v<S, Point> && std::is_same_v<decltype(std::declval<const S&>().distance(std::declval<Point>())), Double>, int> = 0>
Double Distance(const Point& P, const S& Shape){
  return Shape.distance(P);
}

template<typename S, std::enable_if_t<!std::is_same_v<S, Point> && std::is_same_v<decltype(std::declval<const S&>().distance(std::declval<Point>())), Double>, int> = 0>
Double Distance(const S& Shape, const Point& P){
  return Shape.distance(P);
}

// --- Line, ray and segment against line, ray and segment ---
template<typename A, typename B, std::enable_if_t<GeometryDetail::IsLinear<A> && GeometryDetail::IsLinear<B>, int> = 0>
Double Distance(const A& First, const B& Second){
  if(Intersects(First, Second))
    return 0;
  GeometryDetail::Linear X = GeometryDetail::ToLinear(First);
  GeometryDetail::Linear Y = GeometryDetail::ToLinear(Second);
  Double Best = Infinity;
  if(IsFinite(X.tMin)) Best = Min(Best, Second.distance(X.origin + X.direction * X.tMin));
  if(IsFinite(X.tMax)) Best = Min(Best, Second.distance(X.origin + X.direction * X.tMax));
  if(IsFinite(Y.tMin)) Best = Min(Best, First.distance(Y.origin + Y.direction * Y.tMin));
  if(IsFinite(Y.tMax)) Best = Min(Best, First.distance(Y.origin + Y.direction * Y.tMax));
  if(IsInfinite(Best))
    return First.distance(Y.origin);
  return Best;
}

// --- Circle against circle, line, ray and segment ---
inline Double Distance(const Circle& First, const Circle& Second){
  return Max(Double(0), First.center.distance(Second.center) - First.radius - Second.radius);
}

template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
Double Distance(const Circle& Round, const A& Shape){
  return Max(Double(0), Shape.distance(Round.center) - Round.radius);
}

template<typename A, std::enable_if_t<GeometryDetail::IsLinear<A>, int> = 0>
Double Distance(const A& Shape, const Circle& Round){
  return Distance(Round, Shape);
}

// --- AABB against AABB ---
inline Double Distance(const AABB& First, const AABB& Second){
  Double Dx = Max(Double(0), Max(First.min.x - Second.max.x, Second.min.x - First.max.x));
  Double Dy = Max(Double(0), Max(First.min.y - Second.max.y, Second.min.y - First.max.y));
  return Hypot(Dx, Dy);
}

// --- Polygons against polygons, circles, lines, rays and segments ---
template<typename P, typename Q, std::enable_if_t<GeometryDetail::IsPolygonal<P> && GeometryDetail::IsPolygonal<Q> && !(std::is_same_v<P, AABB> && std::is_same_v<Q, AABB>), int> = 0>
Double Distance(const P& First, const Q& Second){
  if(Intersects(First, Second))
    return 0;
  Polygon A = GeometryDetail::ToPolygon(First);
  Polygon B = GeometryDetail::ToPolygon(Second);
  Double Best = Infinity;
  for(const Point& V : A.vertices)
    Best = Min(Best, B.distance(V));
  for(const Point& V : B.vertices)
    Best = Min(Best, A.distance(V));
  return Best;
}

template<typename P, std::enable_if_t<GeometryDetail::IsPolygonal<P>, int> = 0>
Double Distance(const Circle& Round, const P& Poly){
  return Max(Double(0), GeometryDetail::ToPolygon(Poly).distance(Round.center) - Round.radius);
}

template<typename P, std::enable_if_t<GeometryDetail::IsPolygonal<P>, int> = 0>
Double Distance(const P& Poly, const Circle& Round){
  return Distance(Round, Poly);
}

template<typename A, typename P, std::enable_if_t<GeometryDetail::IsLinear<A> && GeometryDetail::IsPolygonal<P>, int> = 0>
Double Distance(const A& Shape, const P& Poly){
  if(Intersects(Shape, Poly))
    return 0;
  Polygon Outline = GeometryDetail::ToPolygon(Poly);
  Double Best = Infinity;
  for(int i = 0; i < Outline.size(); i++)
    Best = Min(Best, Distance(Shape, Outline.edge(i)));
  return Best;
}

template<typename A, typename P, std::enable_if_t<GeometryDetail::IsLinear<A> && GeometryDetail::IsPolygonal<P>, int> = 0>
Double Distance(const P& Poly, const A& Shape){
  return Distance(Shape, Poly);
}
