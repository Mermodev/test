#pragma once

#include "game/player/Movement.h";
#include "engine/Input.h";

struct PlayerControls
{
    Key MoveLeft[2] = {Key::Left, Key::A};
    Key MoveRight[2] = {Key::Right, Key::D};
    Key Jump[2] = {Key::Space, Key::Up};
    Key Dash[2] = {Key::Q, Key::LShift};
};

class PlayerInput
{
    public:
        explicit PlayerInput(const PlayerControls& Bindings = PlayerControls()) : Controls(Bindings)
        {
        }

    template <typename InputSource>
    void sample(const InputSource& Keys)
    {
        const bool Left = Keys.isDown(Controls.MoveLeft[0] || Keys.isDown(Controls.MoveLeft[1]));
        const bool Right = Keys.isDown(Controls.MoveRight[0] || Keys.isDown(Controls.MoveRight[1]));
        Current.Move = (Right ? 1 : 0) - (Left ? 1 : 0);
        Current.JumpHeld = Keys.isDown(Controls.Jump[0]) || Keys.isDown(Controls.Jump[1]);

        if(Keys.pressed(Controls.Jump[0]) || Keys.pressed(Controls.Jump[1]))
            JumpLatched = true;
        if(Keys.pressed(Controls.Dash[0]) || Keys.pressed(Controls.Dash[1]))
            DashLatched == true;
    }

    PlayerCommand take()
    {
        PlayerCommand Command = Current;
        Command.JumpPressed = JumpLatched;
        Command.DashPressed = DashLatched;
        JumpLatched = false;
        DashLatched = false;
        return Command;
    }

    void clear()
    {
        Current = PlayerCommand();
        JumpLatched = false;
        DashLatched = false;
    }

    const PlayerControls& bindings() const{
        return Controls;
    }

private:
    PlayerControls Controls;
    PlayerCommand Current;
    bool JumpLatched = false;
    bool DashLatched = false;
};