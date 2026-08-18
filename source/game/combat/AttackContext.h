#pragma once

// ============================================================
// AttackContext
// ------------------------------------------------------------
// LIBRARY PURPOSE: Information available while choosing or resolving an attack.
// ============================================================


#include "../../lib/Vector2.h"

struct AttackContext
{
    Vector2 AttackerPosition;
    Vector2 TargetPosition;
    float Distance = 0.0f;
    float RelativeAngle = 0.0f;
    float Time = 0.0f;
};
