#pragma once

// ============================================================
// EnvironmentObject
// ------------------------------------------------------------
// LIBRARY PURPOSE: A placed platform or other world object with a
//                  position, sprite and list of collision layers.
// ============================================================

#include <cstdint>
#include "../../lib/Rectangle.h"

struct EnvironmentObject
{
    Vector2 Position;
    Rectangle Bounds;
    std::uint32_t Color = 0xFFFFFFFF;
    bool Solid = true;
};
