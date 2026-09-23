#pragma once

// ============================================================
// Time
// ------------------------------------------------------------
// LIBRARY PURPOSE: Frame timing and fixed-step timing support.
// ============================================================


class Time
{
public:
    // Starts this system and prepares its resources.
    // TODO: Implement this function.
    void initialize() {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update() {}
    // Handles delta for this object.
    // TODO: Implement this function.
    float delta() const {}
    // Handles total for this object.
    // TODO: Implement this function.
    float total() const {}
    // Handles fixedDelta for this object.
    // TODO: Implement this function.
    float fixedDelta() const {}
    // Handles consumeFixedStep for this object.
    // TODO: Implement this function.
    bool consumeFixedStep() {}

private:
    float DeltaTime = 0.0f;
    float TotalTime = 0.0f;
    float FixedStep = 1.0f / 60.0f;
    float Accumulator = 0.0f;
};
