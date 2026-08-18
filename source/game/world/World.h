#pragma once

// ============================================================
// World
// ------------------------------------------------------------
// LIBRARY PURPOSE: The live world state containing game objects.
// ============================================================


#include "Level.h"
#include "../enemy/EnemyManager.h"
#include "../environment/EnvironmentManager.h"

class World
{
public:
    // Loads data from the given path.
    // TODO: Implement this function.
    bool load(const Level& Level) {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
    // Removes the current stored state.
    // TODO: Implement this function.
    void clear() {}

    // Returns the world enemy manager.
    // TODO: Implement this function.
    EnemyManager& enemies() {}
    // Returns the world environment manager.
    // TODO: Implement this function.
    EnvironmentManager& environment() {}
};
