#pragma once

// ============================================================
// LevelLoader
// ------------------------------------------------------------
// LIBRARY PURPOSE: Reads the intentionally simple text level format.
//
// FORMAT:
//   PLAYER X Y
//   BLOCK X Y WIDTH HEIGHT R G B A
// ============================================================

#include <cstdio>
#include <string>
#include <cstring>
#include <cstdint>
#include "Level.h"

class LevelLoader
{
public:
    // Loads player spawn and blocks from a .dat level file.
    // TIME: O(L) for L lines in the level file.
    bool load(const std::string& Path, Level& LoadedLevel)
    {
        FILE* File = std::fopen(Path.c_str(), "r");
        if(File == nullptr)
            return false;

        LoadedLevel = {};
        char Line[512];
        while(std::fgets(Line, sizeof(Line), File) != nullptr)
        {
            if(Line[0] == '#' || Line[0] == '\n')
                continue;

            char Type[32] = {};
            if(std::sscanf(Line, "%31s", Type) != 1)
                continue;

            if(std::strcmp(Type, "PLAYER") == 0)
            {
                std::sscanf(Line, "%*s %f %f", &LoadedLevel.PlayerStart.X, &LoadedLevel.PlayerStart.Y);
            }
            else if(std::strcmp(Type, "BLOCK") == 0)
            {
                EnvironmentObject Object;
                int Width = 0, Height = 0, R = 0, G = 0, B = 0, A = 0;
                if(std::sscanf(Line, "%*s %f %f %d %d %d %d %d %d", &Object.Position.X, &Object.Position.Y, &Width, &Height, &R, &G, &B, &A) == 8)
                {
                    Object.Bounds = {{0.0f, 0.0f}, {static_cast<float>(Width), static_cast<float>(Height)}};
                    Object.Color = (static_cast<std::uint32_t>(R) << 24) | (static_cast<std::uint32_t>(G) << 16) | (static_cast<std::uint32_t>(B) << 8) | static_cast<std::uint32_t>(A);
                    LoadedLevel.Objects.push_back(Object);
                }
            }
        }

        std::fclose(File);
        return true;
    }
};
