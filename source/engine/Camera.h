#pragma once

// ============================================================
// Camera
// ------------------------------------------------------------
// LIBRARY PURPOSE: The 2D camera used to convert world positions to the screen.
// ============================================================


#include "../lib/Vector2.h"

class Camera
{
public:
    // Changes the current position.
    // TODO: Implement this function.
    void setPosition(const Vector2& Position) {}
    // Changes the camera zoom.
    // TODO: Implement this function.
    void setZoom(float Zoom) {}
    // Handles worldToScreen for this object.
    // TODO: Implement this function.
    Vector2 worldToScreen(const Vector2& WorldPosition) const {}
    // Handles screenToWorld for this object.
    // TODO: Implement this function.
    Vector2 screenToWorld(const Vector2& ScreenPosition) const {}
    // Handles position for this object.
    // TODO: Implement this function.
    Vector2 position() const {}
    // Handles zoom for this object.
    // TODO: Implement this function.
    float zoom() const {}

private:
    Vector2 Position;
    float Zoom = 1.0f;
};
