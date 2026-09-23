#pragma once

// ============================================================
// Physics
// ------------------------------------------------------------
// LIBRARY PURPOSE: Small custom 2D physics layer for the prototype.
//                  It handles gravity, velocity and fast AABB platform
//                  collision. More advanced polygon collision belongs here later.
// ============================================================

#include "../lib/Hitbox.h"
#include <vector>

struct PhysicsBody
{
    Vector2 Velocity;
    Vector2 Acceleration;
    float GravityScale = 1.0f;
    float Friction = 0.0f;
    bool Dynamic = true;
    bool Grounded = false;

};

class Physics
{
public:
    // Advances velocity and gravity.
    void update(PhysicsBody& Body, float DeltaTime)
    {
        if(!Body.Dynamic)
            return;
        Body.Velocity += Body.Acceleration * DeltaTime;
        Body.Velocity.Y += Gravity * Body.GravityScale * DeltaTime;
        Body.Acceleration = {};
    }

    // Resolves an AABB body against static rectangles and returns the new position.
    // TIME: O(N) for N static rectangles.
    Vector2 resolve(Vector2 Position, PhysicsBody& Body, const Hitbox& BodyHitbox, const std::vector<Rectangle>& StaticRectangles, float DeltaTime)
    {
        Body.Grounded = false;

        Position.X += Body.Velocity.X * DeltaTime;
        Rectangle Box = BodyHitbox.world(Position);
        for(const Rectangle& Solid : StaticRectangles)
        {
            if(!Box.intersects(Solid))
                continue;
            if(Body.Velocity.X > 0.0f)
                Position.X = Solid.Min.X - BodyHitbox.Local.Max.X;
            else if(Body.Velocity.X < 0.0f)
                Position.X = Solid.Max.X - BodyHitbox.Local.Min.X;
            Body.Velocity.X = 0.0f;
            Box = BodyHitbox.world(Position);
        }

        Position.Y += Body.Velocity.Y * DeltaTime;
        Box = BodyHitbox.world(Position);
        for(const Rectangle& Solid : StaticRectangles)
        {
            if(!Box.intersects(Solid))
                continue;
            if(Body.Velocity.Y > 0.0f)
            {
                Position.Y = Solid.Min.Y - BodyHitbox.Local.Max.Y;
                Body.Grounded = true;
            }
            else if(Body.Velocity.Y < 0.0f)
                Position.Y = Solid.Max.Y - BodyHitbox.Local.Min.Y;
            Body.Velocity.Y = 0.0f;
            Box = BodyHitbox.world(Position);
        }

        return Position;
    }

private:
    float Gravity = 900.0f;
};
