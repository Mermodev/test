#pragma once

// ============================================================
// AssetManager
// ------------------------------------------------------------
// LIBRARY PURPOSE: Central ownership and caching of loaded assets.
// ============================================================


#include <string>
#include <unordered_map>
#include "Texture.h"
#include "Audio.h"

class AssetManager
{
public:
    // Loads a texture resource.
    // TODO: Implement this function.
    Texture& loadTexture(const std::string& Path) {}
    // Loads a sound resource.
    // TODO: Implement this function.
    Sound& loadSound(const std::string& Path) {}
    // Releases one cached asset.
    // TODO: Implement this function.
    void unload(const std::string& Path) {}
    // Removes the current stored state.
    // TODO: Implement this function.
    void clear() {}
};
