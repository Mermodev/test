#pragma once

#include "engine/Physics.h";

struct PlayerCommand
{
    int Move = 0;
    bool JumpPressed = false;
    bool JumpHeld = false;
    bool DashPressed = false;
};

inline BodyProperties PlayerDefaultBody()
{
    BodyProperties Body;
    Body.HalfSize = Vector2(6.0, 10.0);
    Body.FallGravityScale = 1.6;
    Body.AirControl = 0.6;
    Body.MaxSpeed = Vector2(0.0, 520.0);
    return Body;
}

struct PlayerMovementConfig
{
    Double MoveSpeed = 110.0;
    Double Acceleration = 900.0;

    Double JumpSpeed = 330.0;
    Double CoyoteTime = 0.1;
    Double JumpBuffer = 0.1;
    Double LowJumpGravity = 2.5;

    bool DashEnabled = true; // można zmienić później 
    Double DashSpeed = 250.0;
    Double DashTime = 0.14;
    Double DashCooldown = 0.4;
    Double DashAcceleration = 4000.0;
    int AirDashes = 1;

    BodyProperties Body = PlayerDefaultBody();
};

class PlayerMovement
{
    public:
        explicit PlayerMovement(const PlayerMovementConfig& Config = PlayerMovementConfig()) : Settings(Config)
        {
            AirDashesLeft = Settings.AirDashes;
        }

        const PlayerMovementConfig& config() const{
            return Settings;
        }

        BodyProperties bodyProperties() const{
            return Settings.Body;
        }

        void update(PhysicsBody& Body, const PlayerCommand& Command, Double Seconds)
        {
            if(!IsFinite(Seconds) || !(Seconds > 0.0))
                return;
            

            const bool Grounded = Body.grounded();
            const int Direction = Command.Move > 0 ? 1 : (Command.Move < 0 ? -1 : 0);
            if(Direction != 0)
                Facing = Direction;

            DashCooldownLeft = Max(DashCooldownLeft - Seconds, Double(0.0));
            if(Command.JumpPressed)
                JumpBufferLeft = Settings.JumpBuffer;
            else
                JumpBufferLeft = max(JumpBufferLeft - Seconds, Double(0.0));
            if(Grounded)
            {
                 CoyoteLeft = Settings.CoyoteTime;
                    AirDashesLeft = Settings.AirDashes;
            }
            else
            {
                CoyoteLeft = Max(CoyoteLeft - Seconds, Double(0.0));
            }
            if(Dashing)
            {
                DashLeft -= Seconds;
                if(DashLeft <= 0.0)
                   endDash();
            }

            bool WantsLaunch = false;
            bool OnlyFromGround = true;
            Vector2 LaunchVelocity;

            bool Jumped = false;
            if(JumpBufferLeft > 0.0 && (Grounded || CoyoteLeft > 0.0))
            {
                LaunchVelocity.y = -Settings.JumpSpeed - Body.velocity().y;
                if(!Grounded)
                    OnlyFromGround = false;
                WantsLaunch = true;
                Jumped = true;
                JumpBufferLeft = 0.0;
                CoyoteLeft = 0.0;
                if(Dashing)
                {
                    endDash();
                }
            }

            if(!Jumped && Settings.DashEnabled && Command.DashPressed && !Dashing && DashCooldownLeft <= 0.0 && (Grounded || AirDashesLeft > 0))
            {
                Dashing = true;
                    DashLeft = Settings.DashTime;
                    DashCooldownLeft = Settings.DashCooldown;
                    DashDirection = Direction != 0 ? Direction : Facing;
                    DashInAir = !Grounded;
                    if(DashInAir)
                        --AirDashesLeft;
                    Facing  = DashDirection;
                    LaunchVelocity.x = Double(DashDirection) * Settings.DashSpeed - Body.velocity().x;
                    WantsLaunch = true;
                    OnlyFromGround = false;
                }

                if(WantsLaunch)
                {
                    Launch Request;
                    Request.Velocity = LaunchVelocity;
                    Request.Condition = OnlyFromGround ? LaunchCondition::OnGround : LaunchCondition::Anytime;
                    Body.requestLaunch(Request);
                }

                if(Dashing)
                {
                    Drive Hold;
                    Hold.Target = Vector2(Double(DashDirection) * Settings.DashSpeed, 0.0);
                    Hold.Acceleration = Settings.DashAcceleration;
                    Hold.ControlX = true;
                    Hold.ControlY = DashInAir;
                    Body.setDrive(Hold);
                }
                else if (Direction != 0)
                {
                    Drive Run;
                    Run.Target = Vector2(Double(Direction) * Settings.MoveSpeed, 0.0);
                    Run.Acceleration = Settings.Acceleration;
                    Body.setDrive(Run);
                }
                else{
                    Drive Brake;
                    Brake.Target = Vector2(0.0,0.0);
                    Brake.Acceleration = Settings.Acceleration;
                    Body.setDrive(Brake);
                }

                Double Gravity = Settings.Body.GravityScale;
                if(Dashing && DashInAir)
                    Gravity = 0.0;
                else if(Body.state() == PhysicsState::Rising && !Command.JumpHeld)
                    Gravity = Gravity * Settings.LowJumpGravity;
                Body.Properties.GravityScale = Gravity;
            
        }

        void reset(PhysicsBody& Body)
        {
            endDash();
            Facing = 1;
            DashCooldownLeft = 0.0;
            JumpBufferLeft = 0.0;
            CoyoteLeft = 0.0;
            AirDashesLeft = Settings.AirDashes;
            Body.clearDrive();
            Body.Properties.GravityScale = Settings.Body.GravityScale;
        }

        int facing() const{
            return Facing;
        }

        bool dashing() const{
            return Dashing;
        }

        int airDashesLeft() const{
            return AirDashesLeft;
        }

        const Double& coyoteTimeLeft() const{
            return CoyoteLeft;
        }

        const Double& jumpBufferLeft() const{
            return JumpBufferLeft;
        }

        const Double& dashCooldownLeft() const{
            return DashCooldownLeft;
        }

    private:
        void endDash()
        {
            Dashing = false;
            DashInAir = false;
            DashLeft = 0.0;
        }

        PlayerMovementConfig Settings;

        int Facing = 1;
        bool Dashing = false;
        bool DashInAir = false;
        int DashDirection = 1;
        int AirDashesLeft = 0;
        Double DashLeft = 0.0;
        Double DashCooldownLeft = 0.0;
        Double JumpBufferLeft = 0.0;
        Double CoyoteLeft = 0.0;

        
    };