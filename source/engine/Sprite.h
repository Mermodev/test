#pragma once

// ============================================================
// Sprite
// ------------------------------------------------------------
// LIBRARY PURPOSE: Drawable texture regions and sprite frames.
// ============================================================


#include "Texture.h"
#include "../lib/Rectangle.h"
#include "../lib/Vector2.h"

struct Sprite
{
    Texture* Texture = nullptr;
    Rectangle Source;
    Vector2 Origin;
    float Scale = 1.0f;

    // Handles setFrame for this object.
    // TODO: Implement this function.
    void setFrame(int Frame, int FrameWidth, int FrameHeight, int Columns) {}
};
