#pragma once

// ============================================================
// Window
// ------------------------------------------------------------
// LIBRARY PURPOSE: The platform window owned by the engine.
// ============================================================


#include <string>

struct WindowConfig
{
    std::string Title = "MyGame";
    int Width = 1280;
    int Height = 720;
    int VirtualWidth = 320;
    int VirtualHeight = 180;
    bool Resizable = true;
    bool VSync = true;
};

class Window
{
public:
    // Creates the requested object or resource.
    // TODO: Implement this function.
    bool create(const WindowConfig& Config) {}
    // Destroys the current object or resource.
    // TODO: Implement this function.
    void destroy() {}
    // Reads pending platform events.
    // TODO: Implement this function.
    void pollEvents() {}
    // Shows the completed frame on screen.
    // TODO: Implement this function.
    void present() {}
    // Handles shouldClose for this object.
    // TODO: Implement this function.
    bool shouldClose() const {}
    // Handles width for this object.
    // TODO: Implement this function.
    int width() const {}
    // Handles height for this object.
    // TODO: Implement this function.
    int height() const {}
};
