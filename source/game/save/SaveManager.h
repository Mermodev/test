#pragma once

// ============================================================
// SaveManager
// ------------------------------------------------------------
// LIBRARY PURPOSE: Saves, loads, and resets persistent game data.
// ============================================================


#include <string>
#include "SaveData.h"

class SaveManager
{
public:
    // Writes the current data to the given path.
    // TODO: Implement this function.
    bool save(const std::string& Path, const SaveData& Data) {}
    // Loads data from the given path.
    // TODO: Implement this function.
    bool load(const std::string& Path, SaveData& Data) {}
    // Handles resetEnemyLearning for this object.
    // TODO: Implement this function.
    bool resetEnemyLearning(SaveData& Data) {}
};
