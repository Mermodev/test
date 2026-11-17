#pragma once

#include "engine/Window.h"

#include <X11/keysym.h>
#include <array>
#include <cstddef>

enum class Key
{
    Escape,
    Q,
    Space,
    A,
    D,
    Left,
    Right,
    Up,
    Down,
    LShift,
    Count
};

class Input
{
public:
    void beginFrame()
    {
        Previous = Current;
    }

    void processEvents()
    {
        using namespace LinuxWindowState;

        if(DisplayHandle == nullptr)
        {
            Current.fill(false);
            return;
        }

        char KeyMap[32]{};
        XQueryKeymap(DisplayHandle, KeyMap);
        for(std::size_t Index = 0; Index < Current.size(); ++Index)
        {
            const KeyCode Code = XKeysymToKeycode(DisplayHandle, keySym(static_cast<Key>(Index)));
            Current[Index] = Code != 0 &&
                (static_cast<unsigned char>(KeyMap[Code >> 3]) & (1U << (Code & 7U))) != 0;
        }
    }

    bool isDown(Key KeyValue) const
    {
        const std::size_t Index = static_cast<std::size_t>(KeyValue);
        return Index < Current.size() && Current[Index];
    }

    bool pressed(Key KeyValue) const
    {
        const std::size_t Index = static_cast<std::size_t>(KeyValue);
        return Index < Current.size() && Current[Index] && !Previous[Index];
    }

private:
    static ::KeySym keySym(Key KeyValue)
    {
        switch(KeyValue)
        {
            case Key::Escape: return XK_Escape;
            case Key::Q: return XK_q;
            case Key::Space: return XK_space;
            case Key::A: return XK_a;
            case Key::D: return XK_d;
            case Key::Left: return XK_Left;
            case Key::Right: return XK_Right;
            case Key::Up: return XK_Up;
            case Key::Down: return XK_Down;
            case Key::LShift: return XK_Shift_L;
            case Key::Count: break;
        }
        return NoSymbol;
    }

    std::array<bool, static_cast<std::size_t>(Key::Count)> Current{};
    std::array<bool, static_cast<std::size_t>(Key::Count)> Previous{};
};