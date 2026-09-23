#pragma once

// ============================================================
// UI
// ------------------------------------------------------------
// LIBRARY PURPOSE: Holds the prototype pause state and the two
//                  keyboard actions available while paused.
// ============================================================

#include "../../engine/Input.h"
#include "../../engine/Renderer.h"

class UI
{
public:
    // Toggles the pause screen.
    void toggle() { Paused = !Paused; }
    // Returns whether the pause screen is active.
    bool paused() const { return Paused; }
    // Checks the pause-screen controls.
    bool update(const Input& InputBuffer)
    {
        if(!Paused)
            return false;
        if(InputBuffer.pressed(Key::Escape))
        {
            Paused = false;
            return false;
        }
        if(InputBuffer.pressed(Key::Q))
            return true;
        return false;
    }
    // Draws the pause symbol.
    void render(Renderer& RendererSystem) const
    {
        if(Paused)
            RendererSystem.drawPauseSymbol();
    }

private:
    bool Paused = false;
};
