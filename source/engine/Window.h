#pragma once
#include <cstdint>
#include <string>

struct WindowConfig
{
    std::string Title = "Call of the Void";
    int Width = 1920;
    int Height = 1080;
    int VirtualWidth = 320;
    int VirtualHeight = 180;
};

class GameWindow
{
    public:
        GameWindow() = default;
        GameWindow(const GameWindow&) = delete;
        GameWindow& operator=(const GameWindow&) = delete;
        
        bool create(const WindowConfig& Config);

        void destroy();

        void pollEvents();

        bool shouldClose() const;

        int width() const;
        
        int height() const;

        void present(const std::uint32_t* Pixels, int PixelWidth, int PixelHeight);
};

#if defined(__linux__)
    #include "platform/linux/Window.h"
#elif defined(_WIN32)
    #include "platform/windows/Window.h"
#elif defined(__APPLE__)
    #include "platform/macos/Window.h"
#else
    #error "Window.h no window backend for right now, sorry!"
#endif
