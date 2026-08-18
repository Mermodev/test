#pragma once

// ============================================================
// Level
// ------------------------------------------------------------
// LIBRARY PURPOSE: A loaded level description.
// ============================================================


#include <string>
#include <vector>
#include "../environment/EnvironmentObject.h"
#include "../enemy/Enemy.h"

struct Level
{
    std::string Id;
    Vector2 PlayerSpawn;
    std::vector<EnvironmentObject> EnvironmentObjects;
    std::vector<Enemy> Enemies;

    // Removes the current stored state.
    // TODO: Implement this function.
    void clear() {}
};
