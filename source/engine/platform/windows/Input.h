#pragma once

// ============================================================
// Windows Input Backend
// ------------------------------------------------------------
// LIBRARY PURPOSE: Reads the prototype's keyboard controls through Win32.
// ============================================================

#include <windows.h>

namespace WindowsInputState
{
    inline unsigned short Current[256] = {};
    inline unsigned short Previous[256] = {};
}

inline int WindowsKey(Key KeyCode)
{
    switch(KeyCode)
    {
        case Key::A: return 'A';
        case Key::D: return 'D';
        case Key::Q: return 'Q';
        case Key::Space: return VK_SPACE;
        case Key::Escape: return VK_ESCAPE;
        case Key::Up: return VK_UP;
        case Key::Down: return VK_DOWN;
        case Key::Left: return VK_LEFT;
        case Key::Right: return VK_RIGHT;
        default: return 0;
    }
}

inline void Input::beginFrame()
{
    for(int I = 0; I < 256; ++I)
        WindowsInputState::Previous[I] = WindowsInputState::Current[I];
}

inline void Input::processEvents()
{
    for(int I = 0; I < 256; ++I)
        WindowsInputState::Current[I] = static_cast<unsigned short>((GetAsyncKeyState(I) & 0x8000) != 0);
}

inline bool Input::isDown(Key KeyCode) const
{
    int Code = WindowsKey(KeyCode);
    return Code != 0 && WindowsInputState::Current[Code] != 0;
}

inline bool Input::pressed(Key KeyCode) const
{
    int Code = WindowsKey(KeyCode);
    return Code != 0 && WindowsInputState::Current[Code] != 0 && WindowsInputState::Previous[Code] == 0;
}

inline bool Input::released(Key KeyCode) const
{
    int Code = WindowsKey(KeyCode);
    return Code != 0 && WindowsInputState::Current[Code] == 0 && WindowsInputState::Previous[Code] != 0;
}
