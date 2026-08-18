#pragma once

// ============================================================
// Texture
// ------------------------------------------------------------
// LIBRARY PURPOSE: Texture data and texture loading.
// ============================================================


#include <string>
#include <cstdint>

struct Texture
{
    int Width = 0;
    int Height = 0;
    std::uint32_t Handle = 0;

    // Handles valid for this object.
    // TODO: Implement this function.
    bool valid() const {}
};

struct TextureData
{
    int Width = 0;
    int Height = 0;
    int Channels = 0;
    unsigned char* Pixels = nullptr;
};

namespace TextureLoader
{
    // Loads data from the given path.
    // TODO: Implement this function.
    TextureData load(const std::string& Path) {}
    // Releases the supplied resource data.
    // TODO: Implement this function.
    void free(TextureData& Data) {}
}
