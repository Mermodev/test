#pragma once

// ============================================================
// Rectangle
// ------------------------------------------------------------
// LIBRARY PURPOSE: Axis-aligned rectangles for the prototype's
//                  fast broad-phase and platform collision tests.
// ============================================================

#include "Vector2.h"

struct Rectangle
{
    Vector2 Min;
    Vector2 Max;

    // Checks whether two rectangles overlap.
    bool intersects(const Rectangle& Other) const
    {
        return Min.X < Other.Max.X && Max.X > Other.Min.X && Min.Y < Other.Max.Y && Max.Y > Other.Min.Y;
    }
};
