#pragma once

// ============================================================
// Linux Window Backend
// ------------------------------------------------------------
// LIBRARY PURPOSE: Minimal X11 window backend used by the custom
//                  software renderer on Linux.
// ============================================================

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace LinuxWindowState
{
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
}

inline bool GameWindow::create(const WindowConfig& Config)
{
    using namespace LinuxWindowState;
    DisplayHandle = XOpenDisplay(nullptr);
    if(DisplayHandle == nullptr)
        return false;

    int Screen = DefaultScreen(DisplayHandle);
    VisualHandle = DefaultVisual(DisplayHandle, Screen);
    PixelDepth = DefaultDepth(DisplayHandle, Screen);
    Width = Config.Width;
    Height = Config.Height;
    VirtualWidth = Config.VirtualWidth;
    VirtualHeight = Config.VirtualHeight;

    WindowHandle = XCreateSimpleWindow(
        DisplayHandle,
        RootWindow(DisplayHandle, Screen),
        0, 0,
        Width, Height,
        0,
        BlackPixel(DisplayHandle, Screen),
        BlackPixel(DisplayHandle, Screen)
    );

    XStoreName(DisplayHandle, WindowHandle, Config.Title.c_str());
    XSelectInput(DisplayHandle, WindowHandle, ExposureMask | StructureNotifyMask | KeyPressMask | KeyReleaseMask);
    DeleteMessage = XInternAtom(DisplayHandle, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(DisplayHandle, WindowHandle, &DeleteMessage, 1);
    GraphicsContext = XCreateGC(DisplayHandle, WindowHandle, 0, nullptr);
    XMapWindow(DisplayHandle, WindowHandle);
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
}

inline void GameWindow::pollEvents()
{
    using namespace LinuxWindowState;
    while(XPending(DisplayHandle) > 0)
    {
        XEvent Event;
        XNextEvent(DisplayHandle, &Event);
        if(Event.type == ClientMessage && static_cast<Atom>(Event.xclient.data.l[0]) == DeleteMessage)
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
    auto Pack = [](std::uint8_t Value, unsigned long Mask) -> unsigned long
    {
        if(Mask == 0)
            return 0;
        unsigned long Shift = 0;
        while(((Mask >> Shift) & 1UL) == 0UL) ++Shift;
        unsigned long Max = Mask >> Shift;
        return (static_cast<unsigned long>(Value) * Max / 255UL) << Shift;
    };
    return static_cast<std::uint32_t>(
        Pack(R, VisualHandle->red_mask) |
        Pack(G, VisualHandle->green_mask) |
        Pack(B, VisualHandle->blue_mask)
    );
}

inline void GameWindow::present(const std::uint32_t* Pixels, int PixelWidth, int PixelHeight)
{
    using namespace LinuxWindowState;
    if(DisplayHandle == nullptr || Pixels == nullptr)
        return;

    int Scale = std::max(1, std::min(Width / PixelWidth, Height / PixelHeight));
    int DrawWidth = PixelWidth * Scale;
    int DrawHeight = PixelHeight * Scale;
    int OffsetX = (Width - DrawWidth) / 2;
    int OffsetY = (Height - DrawHeight) / 2;

    if(Image != nullptr)
        XDestroyImage(Image);

    char* Data = static_cast<char*>(std::malloc(static_cast<size_t>(Width) * Height * 4));
    if(Data == nullptr)
        return;
    std::memset(Data, 0, static_cast<size_t>(Width) * Height * 4);

    Image = XCreateImage(DisplayHandle, VisualHandle, PixelDepth, ZPixmap, 0, Data, Width, Height, 32, Width * 4);
    if(Image == nullptr)
    {
        std::free(Data);
        return;
    }

    for(int Y = 0; Y < DrawHeight; ++Y)
    {
        int SourceY = Y / Scale;
        for(int X = 0; X < DrawWidth; ++X)
        {
            int SourceX = X / Scale;
            std::uint32_t Pixel = Pixels[SourceY * PixelWidth + SourceX];
            std::uint8_t R = static_cast<std::uint8_t>((Pixel >> 24) & 0xFF);
            std::uint8_t G = static_cast<std::uint8_t>((Pixel >> 16) & 0xFF);
            std::uint8_t B = static_cast<std::uint8_t>((Pixel >> 8) & 0xFF);
            XPutPixel(Image, OffsetX + X, OffsetY + Y, LinuxPackPixel(R, G, B));
        }
    }

    XPutImage(DisplayHandle, WindowHandle, GraphicsContext, Image, 0, 0, 0, 0, Width, Height);
    XFlush(DisplayHandle);
}

inline bool GameWindow::shouldClose() const
{
    return LinuxWindowState::CloseRequested;
}

inline int GameWindow::width() const
{
    return LinuxWindowState::Width;
}

inline int GameWindow::height() const
{
    return LinuxWindowState::Height;
}
