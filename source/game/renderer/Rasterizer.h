#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "Render.h"

inline std::uint32_t MakeColor(std::uint8_t R, std::uint8_t G, std::uint8_t B, std::uint8_t A = 255)
{
    return (static_cast<std::uint32_t>(R) << 24) |
           (static_cast<std::uint32_t>(G) << 16) |
           (static_cast<std::uint32_t>(B) << 8) |
           static_cast<std::uint32_t>(A);
}

inline std::uint32_t BlendColor(std::uint32_t Dst, std::uint32_t Src)
{
    const std::uint32_t Alpha = Src & 0xFFu;
    if (Alpha == 255u)
        return Src;
    if (Alpha == 0u)
        return Dst;

    const std::uint32_t Inverse = 255u - Alpha;
    auto Mix = [&](unsigned Shift) -> std::uint32_t {
        const std::uint32_t S = (Src >> Shift) & 0xFFu;
        const std::uint32_t D = (Dst >> Shift) & 0xFFu;
        return (S * Alpha + D * Inverse + 127u) / 255u;
    };
    return (Mix(24) << 24) | (Mix(16) << 16) | (Mix(8) << 8) | 0xFFu;
}

struct PixelRect
{
    int X = 0;
    int Y = 0;
    int Width = 0;
    int Height = 0;

    bool empty() const
    {
        return Width <= 0 || Height <= 0;
    }
};

inline PixelRect IntersectRect(const PixelRect& A, const PixelRect& B)
{
    if (A.empty() || B.empty())
        return PixelRect{};

    const std::int64_t Left = std::max<std::int64_t>(A.X, B.X);
    const std::int64_t Top = std::max<std::int64_t>(A.Y, B.Y);
    const std::int64_t Right = std::min<std::int64_t>(
        static_cast<std::int64_t>(A.X) + A.Width,
        static_cast<std::int64_t>(B.X) + B.Width);
    const std::int64_t Bottom = std::min<std::int64_t>(
        static_cast<std::int64_t>(A.Y) + A.Height,
        static_cast<std::int64_t>(B.Y) + B.Height);

    if (Right <= Left || Bottom <= Top)
        return PixelRect{};

    PixelRect Result;
    Result.X = static_cast<int>(Left);
    Result.Y = static_cast<int>(Top);
    Result.Width = static_cast<int>(Right - Left);
    Result.Height = static_cast<int>(Bottom - Top);
    return Result;
}

struct PixelSurface
{
    std::uint32_t* Pixels = nullptr;
    int Width = 0;
    int Height = 0;
    int Stride = 0;

    bool valid() const
    {
        return Pixels != nullptr && Width > 0 && Height > 0 && Stride >= Width;
    }
};

class Rasterizer
{
public:
    void bindSurface(const PixelSurface& NewSurface)
    {
        Surface = NewSurface;
        resetClip();
    }

    const PixelSurface& surface() const
    {
        return Surface;
    }

    bool ready() const
    {
        return Surface.valid();
    }

    void setClip(const PixelRect& Rect)
    {
        Clip = IntersectRect(Rect, surfaceRect());
    }

    void resetClip()
    {
        Clip = surfaceRect();
    }

    PixelRect clip() const
    {
        return Clip;
    }

    void clear(std::uint32_t Color)
    {
        if (!ready())
            return;

        if (Surface.Stride == Surface.Width)
        {
            std::fill_n(Surface.Pixels,
                        static_cast<std::size_t>(Surface.Width) * static_cast<std::size_t>(Surface.Height),
                        Color);
            return;
        }

        for (int Row = 0; Row < Surface.Height; ++Row)
            std::fill_n(rowPointer(Row), static_cast<std::size_t>(Surface.Width), Color);
    }

    void setPixel(int X, int Y, std::uint32_t Color)
    {
        if (!ready())
            return;
        if (X < Clip.X || Y < Clip.Y || X >= Clip.X + Clip.Width || Y >= Clip.Y + Clip.Height)
            return;

        std::uint32_t* Pixel = rowPointer(Y) + X;
        *Pixel = BlendColor(*Pixel, Color);
    }

    std::uint32_t getPixel(int X, int Y) const
    {
        if (!ready())
            return 0;
        if (X < 0 || Y < 0 || X >= Surface.Width || Y >= Surface.Height)
            return 0;

        return Surface.Pixels[static_cast<std::size_t>(Y) * static_cast<std::size_t>(Surface.Stride) +
                              static_cast<std::size_t>(X)];
    }

    void fillRect(int X, int Y, int Width, int Height, std::uint32_t Color)
    {
        if (!ready() || Width <= 0 || Height <= 0)
            return;

        const PixelRect Region{X, Y, Width, Height};
        const PixelRect Clipped = IntersectRect(Region, Clip);
        if (Clipped.empty())
            return;

        for (int Row = Clipped.Y; Row < Clipped.Y + Clipped.Height; ++Row)
            std::fill_n(rowPointer(Row) + Clipped.X,
                        static_cast<std::size_t>(Clipped.Width),
                        Color);
    }

    void drawRect(int X, int Y, int Width, int Height, std::uint32_t Color, int Thickness = 1)
    {
        if (Width <= 0 || Height <= 0)
            return;
        if (!withinLimit(X) || !withinLimit(Y) || !withinLimit(Width) || !withinLimit(Height))
            return;

        Thickness = std::max(1, std::min(Thickness, kCoordinateLimit));
        if (Thickness * 2 >= Width || Thickness * 2 >= Height)
        {
            fillRect(X, Y, Width, Height, Color);
            return;
        }

        const int InnerHeight = Height - 2 * Thickness;
        fillRect(X, Y, Width, Thickness, Color);
        fillRect(X, Y + Height - Thickness, Width, Thickness, Color);
        fillRect(X, Y + Thickness, Thickness, InnerHeight, Color);
        fillRect(X + Width - Thickness, Y + Thickness, Thickness, InnerHeight, Color);
    }

private:
    static constexpr int kCoordinateLimit = 1000000000;

    static bool withinLimit(int Value)
    {
        return Value >= -kCoordinateLimit && Value <= kCoordinateLimit;
    }

    PixelRect surfaceRect() const
    {
        if (!Surface.valid())
            return PixelRect{};
        return PixelRect{0, 0, Surface.Width, Surface.Height};
    }

    std::uint32_t* rowPointer(int Row) const
    {
        return Surface.Pixels + static_cast<std::size_t>(Row) * static_cast<std::size_t>(Surface.Stride);
    }

    PixelSurface Surface;
    PixelRect Clip;
};

class ProgramRenderer : public FrameHandler
{
public:
    void bindSurface(const PixelSurface& NewSurface)
    {
        Raster.bindSurface(NewSurface);
    }

    Rasterizer& rasterizer()
    {
        return Raster;
    }

    void handleFrame(const FramePlan& Plan) override
    {
        if (!Raster.ready())
            return;

        Raster.resetClip();
        Raster.clear(Plan.ClearColor);
        Raster.setClip(PixelRect{0, 0, Plan.ViewWidth, Plan.ViewHeight});

        for (const DrawCommand& Command : Plan.Commands)
            drawCommand(Command);

        Raster.resetClip();
    }

private:
    static std::uint32_t placeholderColor(std::uint32_t SpriteId)
    {
        const std::uint32_t Hash = SpriteId * 2654435761u;
        const std::uint8_t R = static_cast<std::uint8_t>(((Hash >> 24) & 0xFFu) | 0x40u);
        const std::uint8_t G = static_cast<std::uint8_t>(((Hash >> 16) & 0xFFu) | 0x40u);
        const std::uint8_t B = static_cast<std::uint8_t>(((Hash >> 8) & 0xFFu) | 0x40u);
        return MakeColor(R, G, B);
    }

    void drawCommand(const DrawCommand& Command)
    {
        Raster.fillRect(Command.ScreenX, Command.ScreenY, Command.Width, Command.Height,
                        placeholderColor(Command.SpriteId));
    }

    Rasterizer Raster;
};
