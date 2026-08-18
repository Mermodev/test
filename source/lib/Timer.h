#pragma once

// ============================================================
// Timer
// ------------------------------------------------------------
// LIBRARY PURPOSE: A small timer for gameplay and engine timing.
// ============================================================


class Timer
{
public:
    // Returns the object to its initial state.
    // TODO: Implement this function.
    void reset() {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
    // Checks whether the timer has finished.
    // TODO: Implement this function.
    bool finished() const {}
    // Returns elapsed time.
    // TODO: Implement this function.
    float elapsed() const {}
    // Returns remaining time.
    // TODO: Implement this function.
    float remaining() const {}
    // Returns timer progress from zero to one.
    // TODO: Implement this function.
    float progress() const {}

private:
    float Duration = 0.0f;
    float Elapsed = 0.0f;
};
