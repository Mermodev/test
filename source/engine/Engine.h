#pragma once

// ============================================================
// Engine
// ------------------------------------------------------------
// LIBRARY PURPOSE: The top-level engine lifecycle and main loop.
// ============================================================


class Engine
{
public:
    // Starts this system and prepares its resources.
    // TODO: Implement this function.
    bool initialize() {}
    // Runs the main loop.
    // TODO: Implement this function.
    void run() {}
    // Releases this system and its resources.
    // TODO: Implement this function.
    void shutdown() {}

private:
    bool Running = false;
};
