#pragma once

// ============================================================
// Input
// ------------------------------------------------------------
// LIBRARY PURPOSE: Provides the small keyboard input layer needed
//                  by the prototype.
// ============================================================

enum class Key
{
    Unknown,
    A, D, Q, Space, Escape,
    Up, Down, Left, Right
};

class Input
{
public:
    // Starts a new input frame.
    void beginFrame();
    // Reads the current platform keyboard state.
    void processEvents();
    // Returns whether a key is held.
    bool isDown(Key KeyCode) const;
    // Returns whether a key was pressed this frame.
    bool pressed(Key KeyCode) const;
    // Returns whether a key was released this frame.
    bool released(Key KeyCode) const;
};

#if defined(PLATFORM_LINUX)
#include "platform/linux/Input.h"
#elif defined(PLATFORM_WINDOWS)
#include "platform/windows/Input.h"
#endif
