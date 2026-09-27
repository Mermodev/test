#pragma once

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

struct WindowConfig
{
    int Width = 800;
    int Height = 600;
    int VirtualWidth = 800;
    int VirtualHeight = 600;
    std::string Title = "Game";
};

class GameWindow
{
public:
    static bool create(const WindowConfig& config);
    static void destroy();
    static void pollEvents();
    static void present(const std::uint32_t* pixels, int pixelWidth, int pixelHeight);
    static bool shouldClose();
    static int width();
    static int height();
};

namespace LinuxWindowState {
    inline Display* DisplayHandle = nullptr;
    inline ::Window WindowHandle = 0;
    inline GC GraphicsContext = nullptr;
    inline XImage* Image = nullptr;
    inline Atom DeleteMessage = 0;
    inline bool CloseRequested = false;
    inline int Width = 0;
    inline int Height = 0;
    inline int VirtualWidth = 0;
    inline int VirtualHeight = 0;
    inline Visual* VisualHandle = nullptr;
    inline int PixelDepth = 0;
    inline int LastWidth = 0;
    inline int LastHeight = 0;
    inline unsigned long RedShift = 0;
    inline unsigned long RedMax = 0;
    inline unsigned long GreenShift = 0;
    inline unsigned long GreenMax = 0;
    inline unsigned long BlueShift = 0;
    inline unsigned long BlueMax = 0;
}

inline void LinuxComputeChannelMask(unsigned long Mask, unsigned long& Shift, unsigned long& Max)
{
    Shift = 0;
    Max = 0;
    if(Mask == 0)
        return;
    while(((Mask >> Shift) & 1UL) == 0UL)
        ++Shift;
    Max = Mask >> Shift;
}

inline bool GameWindow::create(const WindowConfig& config)
{
    using namespace LinuxWindowState;

    if(DisplayHandle != nullptr)
        destroy();

    DisplayHandle = XOpenDisplay(nullptr);
    if(DisplayHandle == nullptr)
        return false;

    int Screen = DefaultScreen(DisplayHandle);
    VisualHandle = DefaultVisual(DisplayHandle, Screen);
    PixelDepth = DefaultDepth(DisplayHandle, Screen);
    LinuxComputeChannelMask(VisualHandle->red_mask, RedShift, RedMax);
    LinuxComputeChannelMask(VisualHandle->green_mask, GreenShift, GreenMax);
    LinuxComputeChannelMask(VisualHandle->blue_mask, BlueShift, BlueMax);

    Width = config.Width;
    Height = config.Height;
    VirtualWidth = config.VirtualWidth;
    VirtualHeight = config.VirtualHeight;

    WindowHandle = XCreateSimpleWindow(
        DisplayHandle,
        RootWindow(DisplayHandle, Screen),
        0,
        0,
        static_cast<unsigned int>(Width),
        static_cast<unsigned int>(Height),
        0,
        BlackPixel(DisplayHandle, Screen),
        WhitePixel(DisplayHandle, Screen)
    );

    if(WindowHandle == 0)
    {
        XCloseDisplay(DisplayHandle);
        DisplayHandle = nullptr;
        return false;
    }

    XStoreName(DisplayHandle, WindowHandle, config.Title.c_str());
    XSelectInput(DisplayHandle, WindowHandle, ExposureMask | StructureNotifyMask);
    DeleteMessage = XInternAtom(DisplayHandle, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(DisplayHandle, WindowHandle, &DeleteMessage, 1);
    XMapWindow(DisplayHandle, WindowHandle);
    GraphicsContext = XCreateGC(DisplayHandle, WindowHandle, 0, nullptr);
    CloseRequested = false;
    XFlush(DisplayHandle);
    return true;
}

inline void GameWindow::destroy()
{
    using namespace LinuxWindowState;

    if(Image != nullptr)
    {
        XDestroyImage(Image);
        Image = nullptr;
    }

    if(GraphicsContext != nullptr)
    {
        XFreeGC(DisplayHandle, GraphicsContext);
        GraphicsContext = nullptr;
    }

    if(WindowHandle != 0)
    {
        XDestroyWindow(DisplayHandle, WindowHandle);
        WindowHandle = 0;
    }

    if(DisplayHandle != nullptr)
    {
        XCloseDisplay(DisplayHandle);
        DisplayHandle = nullptr;
    }

    LastWidth = 0;
    LastHeight = 0;
    CloseRequested = false;
}

inline void GameWindow::pollEvents()
{
    using namespace LinuxWindowState;

    while(XPending(DisplayHandle) > 0)
    {
        XEvent Event;
        XNextEvent(DisplayHandle, &Event);

        if(Event.type == ClientMessage && Event.xclient.data.l[0] == static_cast<long>(DeleteMessage))
            CloseRequested = true;

        if(Event.type == ConfigureNotify)
        {
            Width = Event.xconfigure.width;
            Height = Event.xconfigure.height;
        }
    }
}

inline std::uint32_t LinuxPackPixel(std::uint8_t R, std::uint8_t G, std::uint8_t B)
{
    using namespace LinuxWindowState;

    auto Pack = [](std::uint8_t Value, unsigned long Shift, unsigned long Max) -> unsigned long
    {
        return (static_cast<unsigned long>(Value) * Max / 255UL) << Shift;
    };

    return static_cast<std::uint32_t>(
        Pack(R, RedShift, RedMax) |
        Pack(G, GreenShift, GreenMax) |
        Pack(B, BlueShift, BlueMax)
    );
}

inline void GameWindow::present(const std::uint32_t* pixels, int pixelWidth, int pixelHeight)
{
    using namespace LinuxWindowState;

    if(DisplayHandle == nullptr || pixels == nullptr || pixelWidth <= 0 || pixelHeight <= 0)
        return;
    if(Width <= 0 || Height <= 0)
        return;

    if(Image == nullptr || Width != LastWidth || Height != LastHeight)
    {
        if(Image != nullptr)
            XDestroyImage(Image);

        char* Data = static_cast<char*>(std::malloc(static_cast<size_t>(Width) * static_cast<size_t>(Height) * 4U));
        if(Data == nullptr)
            return;

        Image = XCreateImage(
            DisplayHandle,
            VisualHandle,
            PixelDepth,
            ZPixmap,
            0,
            Data,
            Width,
            Height,
            32,
            Width * 4
        );

        if(Image == nullptr)
        {
            std::free(Data);
            return;
        }

        LastWidth = Width;
        LastHeight = Height;
    }

    std::memset(Image->data, 0, static_cast<size_t>(Width) * static_cast<size_t>(Height) * 4UL);

    const int Scale = std::max(1, std::min(Width / pixelWidth, Height / pixelHeight));
    const int DrawWidth = pixelWidth * Scale;
    const int DrawHeight = pixelHeight * Scale;
    const int OffsetX = (Width - DrawWidth) / 2;
    const int OffsetY = (Height - DrawHeight) / 2;

    const int StartX = std::max(0, -OffsetX);
    const int StartY = std::max(0, -OffsetY);
    const int EndX = std::min(DrawWidth, Width - OffsetX);
    const int EndY = std::min(DrawHeight, Height - OffsetY);

    for(int Y = StartY; Y < EndY; ++Y)
    {
        const int SourceY = Y / Scale;
        for(int X = StartX; X < EndX; ++X)
        {
            const int SourceX = X / Scale;
            const std::uint32_t Pixel = pixels[SourceY * pixelWidth + SourceX];
            const std::uint8_t R = static_cast<std::uint8_t>((Pixel >> 24) & 0xFFU);
            const std::uint8_t G = static_cast<std::uint8_t>((Pixel >> 16) & 0xFFU);
            const std::uint8_t B = static_cast<std::uint8_t>((Pixel >> 8) & 0xFFU);
            XPutPixel(Image, OffsetX + X, OffsetY + Y, LinuxPackPixel(R, G, B));
        }
    }

    XPutImage(DisplayHandle, WindowHandle, GraphicsContext, Image, 0, 0, 0, 0, Width, Height);
    XFlush(DisplayHandle);
}

inline bool GameWindow::shouldClose()
{
    return LinuxWindowState::CloseRequested;
}

inline int GameWindow::width()
{
    return LinuxWindowState::Width;
}

inline int GameWindow::height()
{
    return LinuxWindowState::Height;
}
