#pragma once

// ============================================================
// Game
// ------------------------------------------------------------
// LIBRARY PURPOSE: Connects the player, level, physics and pause UI
//                  into the smallest runnable game loop.
// ============================================================

#include <string>
#include <vector>

#include "../engine/Input.h"
#include "../engine/Physics.h"
#include "../engine/Renderer.h"
#include "player/Player.h"
#include "world/Level.h"
#include "world/LevelLoader.h"
#include "ui/UI.h"

class Game
{
public:
    // Loads the level and player resources.
    bool initialize(const std::string& LevelPath, const std::string& StandingPath, const std::string& MovingPath)
    {
        if(!LevelSystem.load(LevelPath, MainLevel))
            return false;
        if(!MainPlayer.initialize(StandingPath, MovingPath))
            return false;
        MainPlayerPosition = MainLevel.PlayerStart;
        MainPlayer.setPosition(MainPlayerPosition);
        StaticRectangles.clear();
        for(const EnvironmentObject& Object : MainLevel.Objects)
            if(Object.Solid)
                StaticRectangles.push_back({Object.Bounds.Min + Object.Position, Object.Bounds.Max + Object.Position});
        return true;
    }

    // Updates the active game state.
    void update(float DeltaTime, Input& InputBuffer)
    {
        if(InputBuffer.pressed(Key::Escape) && !PauseUI.paused())
        {
            PauseUI.toggle();
            return;
        }

        if(PauseUI.paused())
        {
            if(PauseUI.update(InputBuffer))
                QuitRequested = true;
            return;
        }

        MainPlayer.update(DeltaTime, InputBuffer, PhysicsSystem, StaticRectangles);
    }

    // Draws the current game state.
    void render(Renderer& RendererSystem)
    {
        for(const EnvironmentObject& Object : MainLevel.Objects)
        {
            Rectangle WorldBounds = {
                Object.Bounds.Min + Object.Position,
                Object.Bounds.Max + Object.Position
            };
            RendererSystem.drawRectangle(WorldBounds, Object.Color);
        }
        MainPlayer.render(RendererSystem);
        PauseUI.render(RendererSystem);
    }

    // Returns whether the game should close.
    bool shouldQuit() const { return QuitRequested; }


private:
    Level MainLevel;
    LevelLoader LevelSystem;
    Player MainPlayer;
    Physics PhysicsSystem;
    UI PauseUI;
    std::vector<Rectangle> StaticRectangles = {
        {{0.0f, 160.0f}, {320.0f, 180.0f}},
        {{0.0f, 0.0f}, {10.0f, 180.0f}},
        {{310.0f, 0.0f}, {320.0f, 180.0f}}
    };
    Vector2 MainPlayerPosition;
    bool QuitRequested = false;
};
