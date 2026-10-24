// strzałki do ruszania punktu b 
// a / d punkt a lewo / prawo 
// spacja b lata dookoła a 
// esc wyjście
// pozycje wyświetlane w terminalu
//  g++ -std=c++17 -Wall -Wextra -Isource -Itests tests/LineDemo.cpp -o line_demo -lX11
// ^ budować z root folderu!!!
// notka: input.h czyta globalny state klawiatury więc inne aplikacje też będą się ruszać!

#include<algorithm>
#include<chrono>
#include<cmath>
#include<cstdio>
#include<cstdlib>
#include<cstring>
#include<thread>

#include"LineScene.h"
#include"engine/Framebuffer.h"
#include"engine/Input.h"
#include"engine/Window.h"
#include"game/renderer/Rasterizer.h"

#if defined(__linux__)
static void DrawXReferenceLine(const GameWindow& AppWindow, const FrameBuffer& Frame, const LinePoint& A, const LinePoint& B)
{
    using namespace LinuxWindowState;
    if(DisplayHandle == nullptr || WindowHandle == 0 || GraphicsContext == nullptr)
        return;

    const int Scale = std::max(1, std::min(AppWindow.width() / Frame.width(), AppWindow.height() / Frame.height()));
    const int OffsetX = (AppWindow.width() - Frame.width() * Scale) / 2;
    const int OffsetY = (AppWindow.height() - Frame.height() * Scale) / 2;

    auto ToWindow = [Scale](int Value, int Offset) -> int
    {
        const long Result = static_cast<long>(Offset) + static_cast<long>(Value) * Scale + Scale / 2;
        return static_cast<int>(std::max(-30000L, std::min(30000L, Result)));
    };

    XSetForeground(DisplayHandle, GraphicsContext, LinuxPackPixel(0,255,255));
    XDrawLine(DisplayHandle, WindowHandle, GraphicsContext, ToWindow(A.X, OffsetX), ToWindow(A.Y, OffsetY), ToWindow(B.X, OffsetX), ToWindow(B.Y, OffsetY));
    XFlush(DisplayHandle);
}
#endif

int main(int ArgC, char** ArgV)
{
    int MaxFrames = -1;
    // ^ DO NOT PUSH WITH ANY OTHER VALUE PLEASE CHANGE IT LOCALLY 🙏

    bool XDraw = false;
    for(int Index = 1; Index < ArgC; ++Index)
    {
        if(std::strcmp(ArgV[Index], "--frames") == 0 && Index + 1 < ArgC)
            MaxFrames = std::atoi(ArgV[Index + 1]);
        else if(std::strcmp(ArgV[Index], "--xdraw") == 0)
            XDraw = true;
    }

    FrameBuffer Frame; //defaultowo 320 x 180
    if(!Frame.valid())
    {
        std::fputs("Could not allocate the frame buffer.\n", stderr);
        return 1;
    }

    WindowConfig Config;
    Config.Title = "Test linii";
    Config.Width = Frame.width() * 4;
    Config.Height = Frame.height() * 4;
    Config.VirtualWidth = Frame.width();
    Config.VirtualHeight = Frame.height();

    GameWindow AppWindow;
    if(!AppWindow.create(Config))
    {
        std::fputs("Could not open the window (is a display available?).\n", stderr);
        return 1;
    }

    Input Keys;
    Rasterizer Raster;
    Raster.bindSurface(PixelSurface{Frame.pixels(), Frame.width(), Frame.height(), Frame.width()});

    LinePoint A;
    A.X = Frame.width() / 2;
    A.Y = Frame.height() / 2;
    LinePoint B;
    B.X = Frame.width() * 3 / 4;
    B.Y = Frame.height() / 4;

    bool Sweep = false;
    double Angle = 0.0;
    int FrameCount = 0;

    std::printf("A=(%d,%d) B=(%d,%d)\n", A.X, A.Y, B.X, B.Y);

    while(!AppWindow.shouldClose())
    {
        Keys.beginFrame();
        AppWindow.pollEvents();
        Keys.processEvents();

        if(Keys.isDown(Key::Escape) || Keys.isDown(Key::Q))
            break;
        if(Keys.pressed(Key::Space))
            Sweep = !Sweep;

        const LinePoint OldA = A;
        const LinePoint OldB = B;

        if(Keys.isDown(Key::A))
            A.X -= 1;
        if(Keys.isDown(Key::D))
            A.X += 1;

        if(Sweep){
            Angle += 0.01;
            B.X = A.X + static_cast<int>(std::lround(130.0 * std::cos(Angle)));
            B.Y = A.Y + static_cast<int>(std::lround(130.0 * std::sin(Angle)));
        }
        else{
            if(Keys.isDown(Key::Left))
                B.X -= 1;
            if(Keys.isDown(Key::Right))
                B.X += 1;
            if(Keys.isDown(Key::Up))
                B.Y -= 1;
            if(Keys.isDown(Key::Down))
                B.Y += 1;
        }

        if(!Sweep && (A.X != OldA.X || A.Y != OldA.Y || B.X != OldB.X || B.Y != OldB.Y))
            std::printf("A=(%d,%d) B=(%d,%d) delta=(%d,%d)\n", A.X, A.Y, B.X, B.Y, B.X - A.X, B.Y - A.Y);

        DrawLineScene(Raster, A, B);
        Frame.presentTo(AppWindow);

        #if defined(__linux__)
        if(XDraw)
            DrawXReferenceLine(AppWindow, Frame, A, B);
        #endif

        ++FrameCount;
        if(MaxFrames >= 0 && FrameCount >= MaxFrames)
            break;

        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }

    AppWindow.destroy();
    return 0;

}
