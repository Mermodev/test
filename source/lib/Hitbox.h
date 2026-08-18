#pragma once

// ============================================================
// Hitbox
// ------------------------------------------------------------
// LIBRARY PURPOSE: Hitbox shapes, sets, and collision-facing queries.
// ============================================================


#include <vector>
#include "Polygon.h"
#include "Circle.h"
#include "Rectangle.h"
#include "Transform.h"
#include "Collision.h"

enum class HitboxType
{
    Collision,
    Hurtbox,
    Hitbox,
    Interaction,
    Ground,
    Hazard,
    Other
};

struct Hitbox
{
    HitboxType Type = HitboxType::Other;
    Transform LocalTransform;
    Polygon Shape;
    Rectangle Bounds;
    bool Enabled = true;

    // Returns the hitbox bounds in world space.
    // TODO: Implement this function.
    Rectangle worldBounds(const Transform& Origin) const {}
    // Returns the hitbox polygon in world space.
    // TODO: Implement this function.
    Polygon worldPolygon(const Transform& Origin) const {}
    // Checks whether two shapes intersect.
    // TODO: Implement this function.
    bool intersects(const Hitbox& Other, const Transform& ThisOrigin, const Transform& OtherOrigin) const {}
    // Returns collision details.
    // TODO: Implement this function.
    CollisionResult collide(const Hitbox& Other, const Transform& ThisOrigin, const Transform& OtherOrigin) const {}
    // Returns the shape area.
    // TODO: Implement this function.
    float area() const {}
};

struct HitboxSet
{
    std::vector<Hitbox> Hitboxes;

    // Refreshes cached hitbox bounds.
    // TODO: Implement this function.
    void updateBounds() {}
    // Checks whether two shapes intersect.
    // TODO: Implement this function.
    bool intersects(const HitboxSet& Other, const Transform& ThisOrigin, const Transform& OtherOrigin) const {}
    // Returns collision details.
    // TODO: Implement this function.
    std::vector<CollisionResult> collide(const HitboxSet& Other, const Transform& ThisOrigin, const Transform& OtherOrigin) const {}
};
