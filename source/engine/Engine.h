#pragma once

// ============================================================
// Engine
// ------------------------------------------------------------
// LIBRARY PURPOSE: Owns the native window, input, renderer and game loop.
// ============================================================

#include <chrono>
#include <string>
#include "Window.h"
#include "Input.h"
#include "Renderer.h"
#include "../game/Game.h"

class Engine
{
public:
    // Creates the window and starts the game systems.
    bool initialize(std::pair<short, short> PixelResolution, const std::string& Title)
    {
        WindowConfig WindowSettings;
        WindowSettings.Title = Title;
        WindowSettings.Width = PixelResolution.first * 3;
        WindowSettings.Height = PixelResolution.second * 3;
        WindowSettings.VirtualWidth = PixelResolution.first;
        WindowSettings.VirtualHeight = PixelResolution.second;

        if(!MainWindow.create(WindowSettings))
            return false;

        RendererConfig RendererSettings;
        RendererSettings.VirtualWidth = PixelResolution.first;
        RendererSettings.VirtualHeight = PixelResolution.second;
        if(!MainRenderer.initialize(RendererSettings))
            return false;

        if(!MainGame.initialize("assets/levels/test/level.dat", "assets/player/standing.dat", "assets/player/moving.dat"))
            return false;

        Running = true;
        return true;
    }

    // Runs the fixed-step game loop.
    void run()
    {
        const double FrameTime = 1.0 / 180.0;
        double Accumulator = 0.0;
        auto PreviousTime = std::chrono::steady_clock::now();

        while(Running)
        {
            auto CurrTime = std::chrono::steady_clock::now();
            double DeltaTime = std::chrono::duration<double>(CurrTime - PreviousTime).count();
            PreviousTime = CurrTime;
            if(DeltaTime > 0.25)
                DeltaTime = 0.25;

            MainWindow.pollEvents();
            MainInput.beginFrame();
            MainInput.processEvents();

            if(MainWindow.shouldClose())
                Running = false;

            Accumulator += DeltaTime;
            while(Accumulator >= FrameTime)
            {
                MainGame.update(static_cast<float>(FrameTime), MainInput);
                Accumulator -= FrameTime;
            }

            MainRenderer.beginFrame();
            MainGame.render(MainRenderer);
            MainWindow.present(MainRenderer.pixels(), MainRenderer.width(), MainRenderer.height());

            if(MainGame.shouldQuit())
                Running = false;
        }

        shutdown();
    }

private:
    // Releases all engine systems.
    void shutdown()
    {
        MainRenderer.shutdown();
        MainWindow.destroy();
    }

    GameWindow MainWindow;
    Input MainInput;
    Renderer MainRenderer;
    Game MainGame;
    bool Running = false;
};
