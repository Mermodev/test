#pragma once

// ============================================================
// Level
// ------------------------------------------------------------
// LIBRARY PURPOSE: Holds the small set of objects needed to run a
//                  prototype level loaded from a .dat file.
// ============================================================

#include <vector>
#include "../environment/EnvironmentObject.h"

struct Level
{
    Vector2 PlayerStart;
    std::vector<EnvironmentObject> Objects;
};
