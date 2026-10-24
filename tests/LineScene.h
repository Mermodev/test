#pragma once

#include "game/renderer/Rasterizer.h"

struct LinePoint
{
    int X = 0;
    int Y = 0;
};

namespace LineSceneColors
{
    inline std::uint32_t Background() {return MakeColor(16, 18, 24);}
    inline std::uint32_t GridMinor() {return MakeColor(30, 34, 44);}
    inline std::uint32_t GridMajor() {return MakeColor(48, 54, 70);}
    inline std::uint32_t Line() {return MakeColor(255, 220, 60);}
    inline std::uint32_t PointA() {return MakeColor(60, 220, 90);}
    inline std::uint32_t PointB() {return MakeColor(240, 70, 70);}
}

inline void DrawLineScene(Rasterizer& Raster, const LinePoint& A, const LinePoint& B)
{
    Raster.resetClip();
    Raster.clear(LineSceneColors::Background());

    const int Width = Raster.surface().Width;
    const int Height = Raster.surface().Height;

    for(int X = 0; X < Width; X += 10)
        Raster.drawLine(X, 0, X, Height - 1, (X % 50 == 0) ? LineSceneColors::GridMajor() : LineSceneColors::GridMinor());
    for(int Y = 0; Y < Height; Y += 10)
        Raster.drawLine(0, Y, Width - 1, Y, (Y % 50 == 0) ? LineSceneColors::GridMajor() : LineSceneColors::GridMinor());

    Raster.drawLine(A.X, A.Y, B.X, B.Y, LineSceneColors::Line());
    
    Raster.fillRect(A.X - 2, A.Y - 2, 5, 5, LineSceneColors::PointA());
    Raster.fillRect(B.X - 2, B.Y - 2, 5, 5, LineSceneColors::PointB());
}