#pragma once

// ============================================================
// Texture
// ------------------------------------------------------------
// LIBRARY PURPOSE: Stores pixel-art texture data loaded from the
//                  project's simple text .dat texture format.
// ============================================================

#include <cstdint>
#include <string>
#include <vector>
#include <cstdio>

struct Pixel
{
    int X = 0;
    int Y = 0;
    std::uint8_t R = 255;
    std::uint8_t G = 255;
    std::uint8_t B = 255;
    std::uint8_t A = 255;
};

class Texture
{
public:
    // Loads pixels from a text .dat file.
    bool load(const std::string& Path)
    {
        FILE* File = std::fopen(Path.c_str(), "r");
        if(File == nullptr)
            return false;

        Pixels.clear();
        Width = 0;
        Height = 0;

        char Line[256];
        while(std::fgets(Line, sizeof(Line), File) != nullptr)
        {
            if(Line[0] == '#' || Line[0] == '\n')
                continue;

            Pixel NewPixel;
            int R = 0, G = 0, B = 0, A = 0;
            if(std::sscanf(Line, "%d %d %d %d %d %d", &NewPixel.X, &NewPixel.Y, &R, &G, &B, &A) != 6)
                continue;

            NewPixel.R = static_cast<std::uint8_t>(R);
            NewPixel.G = static_cast<std::uint8_t>(G);
            NewPixel.B = static_cast<std::uint8_t>(B);
            NewPixel.A = static_cast<std::uint8_t>(A);
            Pixels.push_back(NewPixel);
            if(NewPixel.X + 1 > Width) Width = NewPixel.X + 1;
            if(NewPixel.Y + 1 > Height) Height = NewPixel.Y + 1;
        }

        std::fclose(File);
        return !Pixels.empty();
    }

    // Returns all stored pixels.
    const std::vector<Pixel>& pixels() const { return Pixels; }
    // Returns the texture width.
    int width() const { return Width; }
    // Returns the texture height.
    int height() const { return Height; }

private:
    std::vector<Pixel> Pixels;
    int Width = 0;
    int Height = 0;
};
