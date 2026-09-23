#pragma once

// ============================================================
// Windows Window Backend
// ------------------------------------------------------------
// LIBRARY PURPOSE: Minimal Win32 window backend for the custom
//                  software framebuffer renderer.
// ============================================================

#include <windows.h>
#include <algorithm>

namespace WindowsWindowState
{
    inline HWND WindowHandle = nullptr;
    inline HDC DeviceContext = nullptr;
    inline HBITMAP Bitmap = nullptr;
    inline HDC BitmapContext = nullptr;
    inline BITMAPINFO BitmapInfo = {};
    inline bool CloseRequested = false;
    inline int Width = 0;
    inline int Height = 0;
}

inline LRESULT CALLBACK MyGameWindowProcedure(HWND WindowHandle, UINT Message, WPARAM WParam, LPARAM LParam)
{
    if(Message == WM_CLOSE || Message == WM_DESTROY)
    {
        WindowsWindowState::CloseRequested = true;
        return 0;
    }
    return DefWindowProcA(WindowHandle, Message, WParam, LParam);
}

inline bool GameWindow::create(const WindowConfig& Config)
{
    using namespace WindowsWindowState;
    HINSTANCE Instance = GetModuleHandleA(nullptr);
    WNDCLASSA WindowClass = {};
    WindowClass.lpfnWndProc = MyGameWindowProcedure;
    WindowClass.hInstance = Instance;
    WindowClass.lpszClassName = "MyGameWindowClass";
    WindowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&WindowClass);

    WindowHandle = CreateWindowExA(
        0, WindowClass.lpszClassName, Config.Title.c_str(), WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, Config.Width, Config.Height,
        nullptr, nullptr, Instance, nullptr
    );
    if(WindowHandle == nullptr)
        return false;

    Width = Config.Width;
    Height = Config.Height;
    DeviceContext = GetDC(WindowHandle);
    ShowWindow(WindowHandle, SW_SHOW);
    return true;
}

inline void GameWindow::destroy()
{
    using namespace WindowsWindowState;
    if(BitmapContext != nullptr) DeleteDC(BitmapContext);
    if(Bitmap != nullptr) DeleteObject(Bitmap);
    if(DeviceContext != nullptr && WindowHandle != nullptr) ReleaseDC(WindowHandle, DeviceContext);
    if(WindowHandle != nullptr) DestroyWindow(WindowHandle);
    BitmapContext = nullptr;
    Bitmap = nullptr;
    DeviceContext = nullptr;
    WindowHandle = nullptr;
}

inline void GameWindow::pollEvents()
{
    MSG Message;
    while(PeekMessageA(&Message, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&Message);
        DispatchMessageA(&Message);
    }
}

inline void GameWindow::present(const std::uint32_t* Pixels, int PixelWidth, int PixelHeight)
{
    using namespace WindowsWindowState;
    if(WindowHandle == nullptr || Pixels == nullptr)
        return;

    if(BitmapContext != nullptr) DeleteDC(BitmapContext);
    if(Bitmap != nullptr) DeleteObject(Bitmap);

    BitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    BitmapInfo.bmiHeader.biWidth = PixelWidth;
    BitmapInfo.bmiHeader.biHeight = -PixelHeight;
    BitmapInfo.bmiHeader.biPlanes = 1;
    BitmapInfo.bmiHeader.biBitCount = 32;
    BitmapInfo.bmiHeader.biCompression = BI_RGB;

    BitmapContext = CreateCompatibleDC(DeviceContext);
    Bitmap = CreateCompatibleBitmap(DeviceContext, PixelWidth, PixelHeight);
    SelectObject(BitmapContext, Bitmap);
    SetDIBitsToDevice(BitmapContext, 0, 0, PixelWidth, PixelHeight, 0, 0, 0, PixelHeight, Pixels, &BitmapInfo, DIB_RGB_COLORS);

    int Scale = std::max(1, std::min(Width / PixelWidth, Height / PixelHeight));
    int DrawWidth = PixelWidth * Scale;
    int DrawHeight = PixelHeight * Scale;
    int OffsetX = (Width - DrawWidth) / 2;
    int OffsetY = (Height - DrawHeight) / 2;

    SetStretchBltMode(DeviceContext, COLORONCOLOR);
    StretchBlt(DeviceContext, OffsetX, OffsetY, DrawWidth, DrawHeight, BitmapContext, 0, 0, PixelWidth, PixelHeight, SRCCOPY);
}

inline bool GameWindow::shouldClose() const { return WindowsWindowState::CloseRequested; }
inline int GameWindow::width() const { return WindowsWindowState::Width; }
inline int GameWindow::height() const { return WindowsWindowState::Height; }
