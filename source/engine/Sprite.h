#pragma once

// ============================================================
// Sprite
// ------------------------------------------------------------
// LIBRARY PURPOSE: A drawable texture with an optional tint.
// ============================================================

#include "Texture.h"

struct Sprite
{
    const Texture* TextureData = nullptr;
    float Red = 1.0f;
    float Green = 1.0f;
    float Blue = 1.0f;
    float Alpha = 1.0f;
};
