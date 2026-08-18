#pragma once

// ============================================================
// Platform
// ------------------------------------------------------------
// LIBRARY PURPOSE: Small platform-specific helpers behind one interface.
// ============================================================


class Platform
{
public:
    // Starts this system and prepares its resources.
    // TODO: Implement this function.
    bool initialize() {}
    // Releases this system and its resources.
    // TODO: Implement this function.
    void shutdown() {}
    // Handles sleep for this object.
    // TODO: Implement this function.
    void sleep(unsigned int Milliseconds) {}
};
