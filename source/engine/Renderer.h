#pragma once

// ============================================================
// Renderer
// ------------------------------------------------------------
// LIBRARY PURPOSE: Software pixel renderer. The game draws into a
//                  small virtual framebuffer and the Window scales it
//                  to the real screen with nearest-neighbour sampling.
// ============================================================

#include <algorithm>
#include <cstdint>
#include <cmath>
#include <vector>
#include "Texture.h"
#include "Sprite.h"
#include "../lib/Rectangle.h"

struct RendererConfig
{
    int VirtualWidth = 320;
    int VirtualHeight = 180;
};

class Renderer
{
public:
    // Allocates the virtual framebuffer.
    bool initialize(const RendererConfig& Config)
    {
        VirtualWidth = Config.VirtualWidth;
        VirtualHeight = Config.VirtualHeight;
        Pixels.assign(static_cast<size_t>(VirtualWidth) * VirtualHeight, 0x00000000);
        return true;
    }
    // Releases the framebuffer.
    void shutdown() { Pixels.clear(); }
    // Starts a frame and clears previous pixels.
    void beginFrame() { clear(); }    // Clears the framebuffer to black.
    void clear(std::uint32_t Color = 0x00000000)
    {
        std::fill(Pixels.begin(), Pixels.end(), Color);
    }
    // Draws a sprite and applies its color tint.
    void drawSprite(const Sprite& SpriteData, const Vector2& Position)
    {
        if(SpriteData.TextureData == nullptr)
            return;
        drawTextureTinted(*SpriteData.TextureData, Position, SpriteData.Red, SpriteData.Green, SpriteData.Blue, SpriteData.Alpha);
    }
    // Draws a solid rectangle.
    void drawRectangle(const Rectangle& Rect, std::uint32_t Color)
    {
        int MinX = std::max(0, static_cast<int>(std::floor(Rect.Min.X)));
        int MinY = std::max(0, static_cast<int>(std::floor(Rect.Min.Y)));
        int MaxX = std::min(VirtualWidth, static_cast<int>(std::ceil(Rect.Max.X)));
        int MaxY = std::min(VirtualHeight, static_cast<int>(std::ceil(Rect.Max.Y)));
        for(int Y = MinY; Y < MaxY; ++Y)
            for(int X = MinX; X < MaxX; ++X)
                Pixels[Y * VirtualWidth + X] = Color;
    }
    // Draws the simple pause symbol used by the prototype.
    void drawPauseSymbol()
    {
        int X = VirtualWidth / 2;
        int Y = VirtualHeight / 2;
        drawRectangle({{X - 12.0f, Y - 20.0f}, {X - 4.0f, Y + 20.0f}}, 0xFFFFFFFF);
        drawRectangle({{X + 4.0f, Y - 20.0f}, {X + 12.0f, Y + 20.0f}}, 0xFFFFFFFF);
    }
    // Returns the framebuffer pixels.
    const std::uint32_t* pixels() const { return Pixels.data(); }
    // Returns the virtual width.
    int width() const { return VirtualWidth; }
    // Returns the virtual height.
    int height() const { return VirtualHeight; }

private:
    // Writes one pixel when it is inside the framebuffer.
    void setPixel(int X, int Y, std::uint32_t Color)
    {
        if(X < 0 || Y < 0 || X >= VirtualWidth || Y >= VirtualHeight)
            return;
        Pixels[Y * VirtualWidth + X] = Color;
    }

    // Draws every stored texture pixel with a tint.
    // TIME: O(P) for P stored texture pixels.
    void drawTextureTinted(const Texture& TextureData, const Vector2& Position, float Red, float Green, float Blue, float Alpha)
    {
        int BaseX = static_cast<int>(std::lround(Position.X));
        int BaseY = static_cast<int>(std::lround(Position.Y));
        for(const Pixel& Source : TextureData.pixels())
        {
            std::uint8_t R = static_cast<std::uint8_t>(std::clamp(Source.R * Red, 0.0f, 255.0f));
            std::uint8_t G = static_cast<std::uint8_t>(std::clamp(Source.G * Green, 0.0f, 255.0f));
            std::uint8_t B = static_cast<std::uint8_t>(std::clamp(Source.B * Blue, 0.0f, 255.0f));
            std::uint8_t A = static_cast<std::uint8_t>(std::clamp(Source.A * Alpha, 0.0f, 255.0f));
            if(A == 0)
                continue;
            setPixel(BaseX + Source.X, BaseY + Source.Y, (static_cast<std::uint32_t>(R) << 24) | (static_cast<std::uint32_t>(G) << 16) | (static_cast<std::uint32_t>(B) << 8) | A);
        }
    }

    std::vector<std::uint32_t> Pixels;
    int VirtualWidth = 320;
    int VirtualHeight = 180;
};
