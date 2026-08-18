#pragma once

// ============================================================
// Animation
// ------------------------------------------------------------
// LIBRARY PURPOSE: Frame-based sprite animation state.
// ============================================================


#include <vector>
#include "Sprite.h"

struct Animation
{
    Sprite Sprite;
    std::vector<Rectangle> Frames;
    float FrameTime = 0.1f;
    float Time = 0.0f;
    int CurrentFrame = 0;
    bool Loop = true;

    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
    // Returns the object to its initial state.
    // TODO: Implement this function.
    void reset() {}
    // Checks whether the timer has finished.
    // TODO: Implement this function.
    bool finished() const {}
};
