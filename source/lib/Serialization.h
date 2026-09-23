#pragma once

// ============================================================
// Serialization
// ------------------------------------------------------------
// LIBRARY PURPOSE: Loading and saving game data.
// ============================================================


#include <string>

class Json
{
public:
    // Loads data from the given path.
    // TODO: Implement this function.
    bool load(const std::string& Path) {}
    // Writes the current data to the given path.
    // TODO: Implement this function.
    bool save(const std::string& Path) const {}
    // Checks whether a key exists.
    // TODO: Implement this function.
    bool has(const std::string& Key) const {}

    // Add typed getters/setters during implementation.
};
