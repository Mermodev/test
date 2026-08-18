#pragma once

// ============================================================
// Dodge
// ------------------------------------------------------------
// LIBRARY PURPOSE: Dodge timing and invulnerability windows.
// ============================================================


struct Dodge
{
    float Duration = 0.0f;
    float IFrameStart = 0.0f;
    float IFrameEnd = 0.0f;

    // Checks whether the dodge has invulnerability.
    // TODO: Implement this function.
    bool hasIFrames(float Progress) const {}
};
