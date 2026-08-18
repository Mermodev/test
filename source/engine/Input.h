#pragma once

// ============================================================
// Input
// ------------------------------------------------------------
// LIBRARY PURPOSE: Keyboard, mouse, and player input state.
// ============================================================


enum class Key
{
    Unknown,
    Up, Down, Left, Right,
    Attack, Dash, Jump, Interact,
    Pause
};

class Input
{
public:
    // Starts a new frame.
    // TODO: Implement this function.
    void beginFrame() {}
    // Turns pending input events into current input state.
    // TODO: Implement this function.
    void processEvents() {}
    // Handles isDown for this object.
    // TODO: Implement this function.
    bool isDown(Key KeyCode) const {}
    // Handles pressed for this object.
    // TODO: Implement this function.
    bool pressed(Key KeyCode) const {}
    // Handles released for this object.
    // TODO: Implement this function.
    bool released(Key KeyCode) const {}
    // Handles mouseX for this object.
    // TODO: Implement this function.
    float mouseX() const {}
    // Handles mouseY for this object.
    // TODO: Implement this function.
    float mouseY() const {}
};
