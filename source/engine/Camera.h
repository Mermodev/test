#pragma once

// ============================================================
// Camera
// ------------------------------------------------------------
// LIBRARY PURPOSE: Converts world positions into screen positions.
// ============================================================

#include "../lib/Vector2.h"

struct Camera
{
    Vector2 Position;

    // Converts a world position into screen space.
    Vector2 worldToScreen(const Vector2& WorldPosition) const
    {
        return WorldPosition - Position;
    }
};
