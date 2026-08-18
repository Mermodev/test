#pragma once

// ============================================================
// EnemyFactory
// ------------------------------------------------------------
// LIBRARY PURPOSE: Builds enemy instances from their data files.
// ============================================================


#include <string>
#include "Enemy.h"

class EnemyFactory
{
public:
    // Creates the requested object or resource.
    // TODO: Implement this function.
    Enemy create(const std::string& TypePath) {}
};
