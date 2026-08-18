#pragma once

// ============================================================
// MovementIntent
// ------------------------------------------------------------
// LIBRARY PURPOSE: A compact description of what an actor wants to do.
// ============================================================


#include "../../lib/Vector2.h"

struct MovementIntent
{
    Vector2 Direction;
    float Speed = 0.0f;
    bool Jump = false;
    bool Fly = false;
    bool Slide = false;
    bool Dash = false;
    bool Charge = false;
};
