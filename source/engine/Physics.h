#pragma once

// ============================================================
// Physics
// ------------------------------------------------------------
// LIBRARY PURPOSE: The custom physics simulation and collision resolution.
// ============================================================


#include "../lib/Vector2.h"
#include "../lib/Hitbox.h"

struct PhysicsBody
{
    Vector2 Velocity;
    Vector2 Acceleration;
    float Mass = 1.0f;
    float GravityScale = 1.0f;
    float Friction = 0.0f;
    bool Dynamic = true;
    bool Grounded = false;

    // Adds a force to a physics body.
    // TODO: Implement this function.
    void applyForce(const Vector2& Force) {}
    // Applies an immediate impulse to a physics body.
    // TODO: Implement this function.
    void applyImpulse(const Vector2& Impulse) {}
};

class Physics
{
public:
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(PhysicsBody& Body, float DeltaTime) {}
    // Resolves static collisions for a body.
    // TODO: Implement this function.
    void resolve(PhysicsBody& Body, const HitboxSet& StaticHitboxes) {}
    // Resolves a collision between two moving bodies.
    // TODO: Implement this function.
    void resolveDynamic(PhysicsBody& A, PhysicsBody& B) {}
};
