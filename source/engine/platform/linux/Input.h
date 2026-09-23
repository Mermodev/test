#pragma once

// ============================================================
// Linux Input Backend
// ------------------------------------------------------------
// LIBRARY PURPOSE: Reads keyboard state directly through X11.
// ============================================================

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <cstring>

namespace LinuxInputState
{
    inline Display* DisplayHandle = nullptr;
    inline char Current[32] = {};
    inline char Previous[32] = {};
}

inline void InputEnsureDisplay()
{
    if(LinuxInputState::DisplayHandle == nullptr)
        LinuxInputState::DisplayHandle = XOpenDisplay(nullptr);
}

inline void Input::beginFrame()
{
    std::memcpy(LinuxInputState::Previous, LinuxInputState::Current, sizeof(LinuxInputState::Current));
}

inline void Input::processEvents()
{
    InputEnsureDisplay();
    if(LinuxInputState::DisplayHandle == nullptr)
        return;
    XQueryKeymap(LinuxInputState::DisplayHandle, LinuxInputState::Current);
}


inline bool LinuxIsDown(Key KeyCode, const char* State)
{
    KeySym Symbol = NoSymbol;
    switch(KeyCode)
    {
        case Key::A: Symbol = XK_a; break;
        case Key::D: Symbol = XK_d; break;
        case Key::Q: Symbol = XK_q; break;
        case Key::Space: Symbol = XK_space; break;
        case Key::Escape: Symbol = XK_Escape; break;
        case Key::Up: Symbol = XK_Up; break;
        case Key::Down: Symbol = XK_Down; break;
        case Key::Left: Symbol = XK_Left; break;
        case Key::Right: Symbol = XK_Right; break;
        default: return false;
    }

    ::KeyCode Native = XKeysymToKeycode(LinuxInputState::DisplayHandle, Symbol);
    return (State[Native / 8] & (1 << (Native % 8))) != 0;
}

inline bool Input::isDown(Key KeyCode) const
{
    return LinuxIsDown(KeyCode, LinuxInputState::Current);
}

inline bool Input::pressed(Key KeyCode) const
{
    return LinuxIsDown(KeyCode, LinuxInputState::Current) && !LinuxIsDown(KeyCode, LinuxInputState::Previous);
}

inline bool Input::released(Key KeyCode) const
{
    return !LinuxIsDown(KeyCode, LinuxInputState::Current) && LinuxIsDown(KeyCode, LinuxInputState::Previous);
}
