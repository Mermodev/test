#pragma once

// ============================================================
// Window
// ------------------------------------------------------------
// LIBRARY PURPOSE: Owns the native operating-system window and
//                  presents the software framebuffer on screen.
// ============================================================

#include <cstdint>
#include <string>

struct WindowConfig
{
    std::string Title = "MyGame";
    int Width = 960;
    int Height = 540;
    int VirtualWidth = 320;
    int VirtualHeight = 180;
};

class GameWindow
{
public:
    // Creates the native window.
    bool create(const WindowConfig& Config);
    // Releases the native window.
    void destroy();
    // Reads native window events.
    void pollEvents();
    // Presents the virtual framebuffer using nearest-neighbour scaling.
    void present(const std::uint32_t* Pixels, int Width, int Height);
    // Returns whether the window requested closing.
    bool shouldClose() const;
    // Returns the current window width.
    int width() const;
    // Returns the current window height.
    int height() const;
};

#if defined(PLATFORM_LINUX)
#include "platform/linux/Window.h"
#elif defined(PLATFORM_WINDOWS)
#include "platform/windows/Window.h"
#endif
