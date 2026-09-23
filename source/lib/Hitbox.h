#pragma once

// ============================================================
// Hitbox
// ------------------------------------------------------------
// LIBRARY PURPOSE: Collision shapes attached to game objects.
//                  The prototype uses rectangles first; the
//                  polygon system can be added without changing
//                  the game-facing hitbox concept.
// ============================================================

#include "Rectangle.h"

struct Hitbox
{
    Rectangle Local;
    bool Solid = true;

    // Returns this hitbox in world coordinates.
    Rectangle world(const Vector2& Origin) const
    {
        return {Local.Min + Origin, Local.Max + Origin};
    }
};
