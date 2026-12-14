#pragma once
#include <vector>
#include "../lib/Math/Math.h"

// --- Teams ---
/**
 * @brief Who owns a strike.
 */
enum class Team{
  Player,
  Enemy
};

// --- Helpers ---
inline void HitboxProject(const Polygon& Shape, const Vector2& Axis, Double& Low, Double& High){
  Low = Shape.vertices[0].x * Axis.x + Shape.vertices[0].y * Axis.y;
  High = Low;
  for(size_t i = 1; i < Shape.vertices.size(); i++){
    Double Value = Shape.vertices[i].x * Axis.x + Shape.vertices[i].y * Axis.y;
    Low = Min(Low, Value);
    High = Max(High, Value);
  }
}

inline Vector2 HitboxEdgeNormal(const Polygon& Shape, int Index){
  Point A = Shape.vertices[Index];
  Point B = Shape.vertices[(Index + 1) % Shape.size()];
  Vector2 Edge(B.x - A.x, B.y - A.y);
  Vector2 Normal(Edge.y, -Edge.x);
  Double Length = Normal.length();
  if(Length < 1e-9)
    return Vector2(0, 0);
  return Normal / Length;
}

// Separating axis test of two convex counter clockwise pieces. Pieces that only touch do not overlap.
// Out receives the shortest translation that moves A out of B.
inline bool HitboxPiecesOverlap(const Polygon& A, const Polygon& B, Vector2* Out = nullptr){
  Double Best = 1e18;
  Vector2 BestAxis(0, 0);
  for(int Side = 0; Side < 2; Side++){
    const Polygon& Source = Side == 0 ? A : B;
    for(int i = 0; i < Source.size(); i++){
      Vector2 Axis = HitboxEdgeNormal(Source, i);
      if(Axis.x == 0 && Axis.y == 0)
        continue;
      Double LowA, HighA, LowB, HighB;
      HitboxProject(A, Axis, LowA, HighA);
      HitboxProject(B, Axis, LowB, HighB);
      Double Depth = Min(HighA, HighB) - Max(LowA, LowB);
      if(Depth <= 0)
        return false;
      if(Depth < Best){
        Best = Depth;
        Double CenterA = (LowA + HighA) / 2;
        Double CenterB = (LowB + HighB) / 2;
        BestAxis = CenterA < CenterB ? Axis * Double(-1) : Axis;
      }
    }
  }
  if(Out != nullptr)
    *Out = BestAxis * Best;
  return true;
}

// Range of translations t along Dir (unit) for which piece A moved by t * Dir overlaps piece B. Returns false when no t overlaps.
inline bool HitboxOverlapRange(const Polygon& A, const Polygon& B, const Vector2& Dir, Double& Low, Double& High){
  Low = -1e18;
  High = 1e18;
  for(int Side = 0; Side < 2; Side++){
    const Polygon& Source = Side == 0 ? A : B;
    for(int i = 0; i < Source.size(); i++){
      Vector2 Axis = HitboxEdgeNormal(Source, i);
      if(Axis.x == 0 && Axis.y == 0)
        continue;
      Double LowA, HighA, LowB, HighB;
      HitboxProject(A, Axis, LowA, HighA);
      HitboxProject(B, Axis, LowB, HighB);
      Double K = Axis.x * Dir.x + Axis.y * Dir.y;
      if(Abs(K) < 1e-9){
        if(!(LowB < HighA && LowA < HighB))
          return false;
        continue;
      }
      Double T1 = (LowB - HighA) / K;
      Double T2 = (HighB - LowA) / K;
      Low = Max(Low, Min(T1, T2));
      High = Min(High, Max(T1, T2));
    }
  }
  return Low < High;
}

// --- Hitbox ---
/**
 * @brief The shape of an object: one or more convex polygons. Used for bodies, attacks and level solids.
 * A concave polygon given to `add` is split into convex pieces with `Decompose`, so every stored piece is convex and counter clockwise.
 * Coordinates are local to the owner (its position is the origin, +x is where it faces); use `placed` to get the world shape.
 * Pieces that only touch do not overlap.
 */
struct Hitbox{
  // --- Data ---
  vector<Polygon> pieces;

  // --- Constructors ---
  /**
   * @brief Builds an empty hitbox, fill it with `add`.
   */
  Hitbox() {}

  /**
   * @brief Builds a hitbox from a box.
   *
   * @param Shape The box.
   */
  Hitbox(const AABB& Shape){
    array<Point, 4> Corners = Shape.corners();
    add(Polygon(vector<Point>(Corners.begin(), Corners.end())));
  }

  /**
   * @brief Builds a hitbox from one polygon, convex or concave.
   *
   * @param Shape The polygon.
   */
  Hitbox(const Polygon& Shape){
    add(Shape);
  }

  /**
   * @brief Builds a hitbox from several polygons, each convex or concave.
   *
   * @param Shapes The polygons.
   */
  Hitbox(const vector<Polygon>& Shapes){
    for(const Polygon& Shape : Shapes)
      add(Shape);
  }

  /**
   * @brief Builds a box hitbox from its center and size.
   *
   * @param CenterX Center x.
   * @param CenterY Center y.
   * @param Width Width.
   * @param Height Height.
   * @return The hitbox with one piece.
   */
  static Hitbox Rect(Double CenterX, Double CenterY, Double Width, Double Height){
    return Hitbox(AABB::fromCenter(Point(CenterX, CenterY), Vector2(Width / 2, Height / 2)));
  }

  // --- Building ---
  /**
   * @brief Adds a polygon. A concave polygon is decomposed into convex pieces, clockwise input is reversed.
   * Polygons with fewer than 3 vertices, with no area or that are not simple are rejected and logged.
   *
   * @param Shape The polygon to add.
   * @return Number of convex pieces that were added (0 when the polygon was rejected).
   */
  int add(Polygon Shape){
    if(Shape.size() < 3){
      LogError("Hitbox.h", "Hitbox::add(Polygon)", "A hitbox polygon needs at least 3 vertices, it was ignored.", {MakeVar("vertices", Shape.size())});
      return 0;
    }
    if(Shape.area() < 1e-6){
      LogWarning("Hitbox.h", "Hitbox::add(Polygon)", "The polygon has no area, it was ignored.", {MakeVar("vertices", Shape.size())});
      return 0;
    }
    if(!Shape.isSimple()){
      LogError("Hitbox.h", "Hitbox::add(Polygon)", "The polygon crosses itself, it was ignored.", {MakeVar("vertices", Shape.size())});
      return 0;
    }
    Shape.makeCounterClockwise();
    if(Shape.isConvex()){
      pieces.push_back(Shape);
      return 1;
    }
    vector<Polygon> Parts = Decompose(Shape);
    for(const Polygon& Part : Parts)
      pieces.push_back(Part);
    LogInfo("Hitbox.h", "Hitbox::add(Polygon)", "A concave polygon was split into convex pieces.", {MakeVar("vertices", Shape.size()), MakeVar("pieces", Parts.size())});
    return int(Parts.size());
  }

  // --- Queries ---
  /**
   * @brief Tells whether the hitbox has no pieces.
   *
   * @return `true` if there is nothing in it.
   */
  bool empty() const{
    return pieces.empty();
  }

  /**
   * @brief Returns the number of convex pieces.
   *
   * @return The piece count.
   */
  int size() const{
    return int(pieces.size());
  }

  /**
   * @brief Returns the box around all pieces.
   *
   * @return The bounding box, an empty box when there are no pieces.
   */
  AABB bounds() const{
    if(pieces.empty())
      return AABB();
    AABB Out = pieces[0].bounds();
    for(size_t i = 1; i < pieces.size(); i++)
      Out = Out.merged(pieces[i].bounds());
    return Out;
  }

  /**
   * @brief Returns the center of the bounding box.
   *
   * @return The center.
   */
  Point center() const{
    return bounds().center();
  }

  /**
   * @brief Returns the total area of the pieces.
   *
   * @return The area.
   */
  Double area() const{
    Double Sum = 0;
    for(const Polygon& Piece : pieces)
      Sum += Piece.area();
    return Sum;
  }

  // --- Transforms ---
  /**
   * @brief Returns the hitbox moved by an offset.
   *
   * @param Offset Offset to add to every vertex.
   * @return The moved hitbox.
   */
  Hitbox translated(Vector2 Offset) const{
    Hitbox Out;
    for(const Polygon& Piece : pieces){
      Polygon Moved = Piece;
      for(Point& P : Moved.vertices){
        P.x += Offset.x;
        P.y += Offset.y;
      }
      Out.pieces.push_back(Moved);
    }
    return Out;
  }

  /**
   * @brief Returns the hitbox mirrored left to right (x becomes -x), pieces stay counter clockwise.
   *
   * @return The mirrored hitbox.
   */
  Hitbox mirrored() const{
    Hitbox Out;
    for(const Polygon& Piece : pieces){
      Polygon Flipped = Piece;
      for(Point& P : Flipped.vertices)
        P.x = -P.x;
      Flipped.makeCounterClockwise();
      Out.pieces.push_back(Flipped);
    }
    return Out;
  }

  /**
   * @brief Returns the hitbox in world space: mirrored when the owner faces left, then moved to the owner's position.
   *
   * @param Position Position of the owner in the world, the origin of the local coordinates.
   * @param Facing 1 when the owner faces right, -1 when it faces left.
   * @return The world space hitbox.
   */
  Hitbox placed(Vector2 Position, int Facing) const{
    return Facing < 0 ? mirrored().translated(Position) : translated(Position);
  }

  // --- Tests ---
  /**
   * @brief Tells whether a point is inside any piece.
   *
   * @param P The point.
   * @return `true` if the point is inside.
   */
  bool contains(const Point& P) const{
    for(const Polygon& Piece : pieces)
      if(Piece.contains(P))
        return true;
    return false;
  }

  /**
   * @brief Returns the distance from a point to the hitbox, 0 when the point is inside.
   *
   * @param P The point.
   * @return The distance.
   */
  Double distance(const Point& P) const{
    Double Best = 1e18;
    for(const Polygon& Piece : pieces)
      Best = Min(Best, Piece.distance(P));
    return Best;
  }

  /**
   * @brief Tells whether two hitboxes share some area.
   *
   * @param Other The other hitbox.
   * @return `true` if any piece of this overlaps any piece of the other.
   */
  bool overlaps(const Hitbox& Other) const{
    if(!bounds().overlaps(Other.bounds()))
      return false;
    for(const Polygon& A : pieces)
      for(const Polygon& B : Other.pieces)
        if(HitboxPiecesOverlap(A, B))
          return true;
    return false;
  }

  /**
   * @brief Finds the shortest translation that moves this hitbox out of another one (the deepest pair of pieces decides).
   *
   * @param Other The other hitbox.
   * @param Out Receives the translation to add to this hitbox's position.
   * @return `true` if they overlap, `false` otherwise (then `Out` is zero).
   */
  bool penetration(const Hitbox& Other, Vector2& Out) const{
    Out = Vector2(0, 0);
    bool Hit = false;
    Double Best = 0;
    for(const Polygon& A : pieces)
      for(const Polygon& B : Other.pieces){
        Vector2 Push;
        if(HitboxPiecesOverlap(A, B, &Push) && Push.length() > Best){
          Best = Push.length();
          Out = Push;
          Hit = true;
        }
      }
    return Hit;
  }

  /**
   * @brief Finds how far this hitbox must move along a direction to stop overlapping another one. Used by physics so a body is pushed back
   * against its own movement instead of sideways.
   *
   * @param Other The other hitbox.
   * @param Dir Unit direction to move along.
   * @param Distance Receives the distance (0 or more) to move along `Dir`.
   * @return `true` if they overlap, `false` otherwise.
   */
  bool pushAlong(const Hitbox& Other, Vector2 Dir, Double& Distance) const{
    Distance = 0;
    bool Hit = false;
    for(int Round = 0; Round < 8; Round++){
      Double Next = Distance;
      bool Again = false;
      for(const Polygon& A : pieces)
        for(const Polygon& B : Other.pieces){
          Double Low, High;
          if(HitboxOverlapRange(A, B, Dir, Low, High) && Low < Distance && Distance < High && High > Next){
            Next = High;
            Again = true;
          }
        }
      if(!Again)
        break;
      Hit = true;
      Distance = Next;
    }
    return Hit;
  }
};

// --- Strike ---
/**
 * @brief A damaging hitbox in world space. `direction` is -1 or 1 and says which way the target is knocked back, `swing` is the same for
 * every frame of one attack so that an attack hits only once (see `HitTracker`). The sigma values are the stagger the attack builds on a defender
 * that blocks it, parries it, and on the attacker when it is parried; `parryMultiplier` scales the parry window (spec: attack multiplier).
 */
struct Strike{
  Hitbox area;
  Double damage = 0;
  Double knockback = 0;
  int direction = 1;
  Team team = Team::Player;
  int swing = 0;
  Double sigmaBlock = 0;
  Double sigmaParry = 0;
  Double sigmaRecoil = 0;
  Double parryMultiplier = 1;
};

/**
 * @brief Tells whether a strike touches a target body.
 *
 * @param Hit The strike.
 * @param Target The body hitbox of the target in world space.
 * @return `true` if they overlap.
 */
inline bool StrikeHits(const Strike& Hit, const Hitbox& Target){
  return Hit.area.overlaps(Target);
}

// --- Hit tracking ---
/**
 * @brief Remembers which swing already hit, so one attack damages a target at most once.
 */
struct HitTracker{
  int lastSwing = 0;

  /**
   * @brief Tells whether a swing has already hit.
   *
   * @param Swing Swing number of the strike.
   * @return `true` if this swing was already marked.
   */
  bool has(int Swing) const{
    return Swing == lastSwing;
  }

  /**
   * @brief Marks a swing as having hit.
   *
   * @param Swing Swing number of the strike.
   */
  void mark(int Swing){
    lastSwing = Swing;
  }

  /**
   * @brief Forgets every swing.
   */
  void reset(){
    lastSwing = 0;
  }
};
