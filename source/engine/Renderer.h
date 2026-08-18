#pragma once

// ============================================================
// Renderer
// ------------------------------------------------------------
// LIBRARY PURPOSE: The renderer that turns game data into pixels on screen.
// ============================================================


#include <cstdint>
#include "Texture.h"
#include "Sprite.h"
#include "Camera.h"
#include "../lib/Vector2.h"
#include "../lib/Rectangle.h"
#include "../lib/Polygon.h"

struct RendererConfig
{
    int VirtualWidth = 320;
    int VirtualHeight = 180;
    bool IntegerScaling = true;
    bool PixelSnap = true;
};

class Renderer
{
public:
    // Starts this system and prepares its resources.
    // TODO: Implement this function.
    bool initialize(const RendererConfig& Config) {}
    // Releases this system and its resources.
    // TODO: Implement this function.
    void shutdown() {}

    // Starts a new frame.
    // TODO: Implement this function.
    void beginFrame() {}
    // Finishes the current frame.
    // TODO: Implement this function.
    void endFrame() {}

    // Removes the current stored state.
    // TODO: Implement this function.
    void clear() {}
    // Draws a texture at the given position.
    // TODO: Implement this function.
    void drawTexture(const Texture& Texture, const Vector2& Position) {}
    // Draws the selected sprite frame.
    // TODO: Implement this function.
    void drawSprite(const Sprite& Sprite, const Vector2& Position, float Rotation = 0.0f) {}
    // Draws a rectangle.
    // TODO: Implement this function.
    void drawRectangle(const Rectangle& Rectangle) {}
    // Draws a polygon.
    // TODO: Implement this function.
    void drawPolygon(const Polygon& Polygon) {}
    // Draws a line between two points.
    // TODO: Implement this function.
    void drawLine(const Vector2& A, const Vector2& B) {}
    // Draws text at the given position.
    // TODO: Implement this function.
    void drawText(const std::string& Text, const Vector2& Position) {}

    // Sets the camera used for rendering.
    // TODO: Implement this function.
    void setCamera(const Camera& Camera) {}
    // Sets the logical pixel resolution.
    // TODO: Implement this function.
    void setVirtualResolution(int Width, int Height) {}
};
