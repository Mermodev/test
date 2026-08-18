#pragma once

// ============================================================
// LevelLoader
// ------------------------------------------------------------
// LIBRARY PURPOSE: Loads and saves level data.
// ============================================================


#include <string>
#include "Level.h"

class LevelLoader
{
public:
    // Loads data from the given path.
    // TODO: Implement this function.
    bool load(const std::string& Path, Level& Level) {}
    // Writes the current data to the given path.
    // TODO: Implement this function.
    bool save(const std::string& Path, const Level& Level) {}
};
