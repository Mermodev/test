#pragma once

// ============================================================
// EnemyManager
// ------------------------------------------------------------
// LIBRARY PURPOSE: Creates, updates, and owns active enemies.
// ============================================================


#include <vector>
#include "Enemy.h"

class EnemyManager
{
public:
    // Creates and stores a runtime object.
    // TODO: Implement this function.
    Enemy& spawn(const Enemy& Definition, const Vector2& Position) {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
    // Removes the current stored state.
    // TODO: Implement this function.
    void clear() {}
    // Returns all currently stored objects.
    // TODO: Implement this function.
    std::vector<Enemy>& all() {}
};
