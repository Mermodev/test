#pragma once

// ============================================================
// Movement
// ------------------------------------------------------------
// LIBRARY PURPOSE: Movement intents and their physics integration.
// ============================================================


#include "MovementIntent.h"
#include "../../engine/Physics.h"

struct MovementConfig
{
    float MaxSpeed = 0.0f;
    float Acceleration = 0.0f;
    float JumpForce = 0.0f;
    float DashSpeed = 0.0f;
    float ChargeSpeed = 0.0f;
    float SlideSpeed = 0.0f;
    bool CanWalk = true;
    bool CanJump = false;
    bool CanFly = false;
    bool CanSlide = false;
    bool CanDash = false;
    bool CanCharge = false;
};

class Movement
{
public:
    // Turns a movement intent into physics input.
    // TODO: Implement this function.
    void applyIntent(PhysicsBody& Body, const MovementIntent& Intent, const MovementConfig& Config) {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(PhysicsBody& Body, const MovementConfig& Config, float DeltaTime) {}
};
