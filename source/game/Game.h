#pragma once

// ============================================================
// Game
// ------------------------------------------------------------
// LIBRARY PURPOSE: The game layer that sits on top of the engine.
// ============================================================


class Game
{
public:
    // Starts this system and prepares its resources.
    // TODO: Implement this function.
    bool initialize() {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
    // Draws the current state to the screen.
    // TODO: Implement this function.
    void render() {}
    // Releases this system and its resources.
    // TODO: Implement this function.
    void shutdown() {}

private:
    bool Running = false;
};
