#pragma once

// ============================================================
// Player
// ------------------------------------------------------------
// LIBRARY PURPOSE: The playable character, its movement, animation
//                  and simple rectangular hitbox.
// ============================================================

#include "../../engine/Animation.h"
#include "../../engine/Physics.h"
#include "../../engine/Renderer.h"
#include "../../engine/Input.h"
#include "../world/Level.h"
#include <cmath>
#include <string>

class Player
{
public:
    // Loads the player's two prototype textures and sets initial state.
    bool initialize(const std::string& StandingPath, const std::string& MovingPath)
    {
        if(!StandingTexture.load(StandingPath) || !MovingTexture.load(MovingPath))
            return false;
        PlayerAnimation.setTextures(&StandingTexture, &MovingTexture);
        HitboxData.Local = {{-7.0f, -14.0f}, {7.0f, 14.0f}};
        return true;
    }

    // Updates input, movement, animation and platform collision.
    void update(float DeltaTime, const Input& InputBuffer, Physics& PhysicsSystem, const std::vector<Rectangle>& Solids)
    {
        bool Moving = false;
        if(InputBuffer.isDown(Key::A))
        {
            Body.Velocity.X = -MoveSpeed;
            Moving = true;
        }
        else if(InputBuffer.isDown(Key::D))
        {
            Body.Velocity.X = MoveSpeed;
            Moving = true;
        }
        else
        {
            Body.Velocity.X *= 0.75f;
            if(std::abs(Body.Velocity.X) < 1.0f)
                Body.Velocity.X = 0.0f;
        }

        if(InputBuffer.pressed(Key::Space) && Body.Grounded)
            Body.Velocity.Y = -JumpSpeed;

        PhysicsSystem.update(Body, DeltaTime);
        Position = PhysicsSystem.resolve(Position, Body, HitboxData, Solids, DeltaTime);
        PlayerAnimation.setMoving(Moving);
        PlayerAnimation.update(DeltaTime);
    }

    // Draws the player at its world position.
    void render(Renderer& RendererSystem) const
    {
        Vector2 ScreenPosition = Position;
        Sprite PlayerSprite = PlayerAnimation.sprite();
        ScreenPosition.X -= static_cast<float>(PlayerSprite.TextureData->width() / 2);
        ScreenPosition.Y -= static_cast<float>(PlayerSprite.TextureData->height() / 2);
        RendererSystem.drawSprite(PlayerSprite, ScreenPosition);
    }

    // Sets the player's world position.
    void setPosition(const Vector2& NewPosition) { Position = NewPosition; }

private:
    Vector2 Position = {40.0f, 80.0f};
    PhysicsBody Body;
    Hitbox HitboxData;
    Texture StandingTexture;
    Texture MovingTexture;
    Animation PlayerAnimation;
    float MoveSpeed = 75.0f;
    float JumpSpeed = 300.0f;
};
