#pragma once
#include<cstddef>
#include<cstdint>
#include<vector>

#include "../lib/Math/Math.h"

namespace Contact
{
    constexpr unsigned Left =1;
    constexpr unsigned Right = 2;
    constexpr unsigned Top = 4;
    constexpr unsigned Bottom = 8;
}

enum class PhysicsState
{
    Grounded,
    Rising,
    Falling,
    Floating
};

enum class LaunchCondition
{
    OnGround,
    Anytime
};

struct SurfaceMaterial
{
    Double Friction = 0.8;
    Double Restitution = 0.0;
};

struct Solid
{
    AABB Bounds;
    SurfaceMaterial Surface;
};

struct Drive
{
    Vector2 Target;
    Double Acceleration = 0.0;
    bool ControlX = true;
    bool ControlY = false;
};

struct Launch
{
    Vector2 Velocity;
    LaunchCondition Condition = LaunchCondition::OnGround;
};

struct BodyProperties
{
    Vector2 HalfSize = Vector2(8.0, 8.0);
    Double GravityScale = 1.0;
    Double FallGravityScale = 1.0;
    Double AirDrag = 0.0;
    Double AirControl = 0.5;
    Double Grip = 1.0;
    Double Restitution = 0.0;
    Double BounceThreshold = 30.0;
    Vector2 MaxSpeed;
    bool LockX = false;
    bool LockY = false;
};

struct BodyId
{
    std::uint32_t Index = 0;
    std::uint32_t Generation = 0;

    bool valid() const{
        return Generation != 0;
    }

    bool operator==(const BodyId& Other) const{
        return Index == Other.Index && Generation == Other.Generation;
    }

    bool operator!=(const BodyId& Other) const{
        return !(*this == Other);
    }
};

struct ImpactEvent
{
    BodyId Body;
    Vector2 Normal;
    Vector2 Position;
    Double Speed = 0.0;
    SurfaceMaterial Surface;
};

struct PhysicsSettings
{
    Vector2 Gravity = Vector2(0.0, 900.0);
    Double MinImpactSpeed = 1.0;
    std::size_t MaxImpactEvents = 1024;
};

class PhysicsBody
{
    public:
        BodyProperties Properties;

        void setDrive(const Drive& NewDrive)
        {
            if(!IsFinite(NewDrive.Target.x) || !IsFinite(NewDrive.Target.y) || !IsFinite(NewDrive.Acceleration) || NewDrive.Acceleration < 0.0)
            {
                MoveDrive = Drive();
                return;
            }
            MoveDrive = NewDrive;
        }

        void clearDrive()
        {
            MoveDrive = Drive();
        }

        void requestLaunch(const Launch& NewLaunch)
        {
            if(!IsFinite(NewLaunch.Velocity.x) || !IsFinite(NewLaunch.Velocity.y))
                return;
            PendingLaunch = NewLaunch ;
            LaunchRequested = true;
        }

        const Vector2& position() const{
            return Position;
        }

        const Vector2& previousPosition() const{
            return PreviousPosition;
        }

        const Vector2& velocity() const{
            return Velocity;
        }

        PhysicsState state() const{
            return State;
        }

        bool grounded() const{
            return State == PhysicsState::Grounded;
        }

        unsigned contacts() const{
            unsigned Mask = 0;
            for(int Side = 0; Side < 4; ++Side)
            {
                if(Touching[Side])
                    Mask |= (1u << Side);
            }
            return Mask;
        }

        const Vector2& groundNormal() const
        {
            return GroundNormal;
        }

        bool launched() const{
            return Launched;
        }

        const Drive& drive() const{
            return MoveDrive;
        }

        Vector2 renderPosition(Double Alpha) const{
            return PreviousPosition + (Position - PreviousPosition) * Saturate(Alpha);
        }

        AABB bounds() const{
            return AABB::fromCenter(Point(Position.x, Position.y), Properties.HalfSize);
        }

        AABB renderBounds(Double Alpha) const{
            const Vector2 Center = renderPosition(Alpha);
            return AABB::fromCenter(Point(Center.x, Center.y), Properties.HalfSize);
        }

    private:
        friend class PhysicsWorld;
        
        Vector2 Position;
        Vector2 PreviousPosition;
        Vector2 Velocity;
        PhysicsState State = PhysicsState::Falling;
        Vector2 GroundNormal;
        SurfaceMaterial GroudSurface;

        bool Touching[4] = {false, false, false, false};
        SurfaceMaterial SideSurface[4];

        Drive MoveDrive;
        Launch PendingLaunch;
        bool LaunchRequested = false;
        bool Launched = false;

};

class PhysicsWorld
{
    public:
        explicit PhysicsWorld(const PhysicsSettings& Config = PhysicsSettings()) : Settings(Config)
        {  
        }

        const PhysicsSettings& settings() const{
            return Settings;
        }

        void setGravity(const Vector2& NewGravity)
        {
            if(IsFinite(NewGravity.x) && IsFinite(NewGravity.y))
                Settings.Gravity = NewGravity;
        }

        bool addSolid(const AABB& Bounds, const SurfaceMaterial& Surface = SurfaceMaterial())
        {
            if(!IsFinite(Bounds.min.x) || !IsFinite(Bounds.min.y) || !IsFinite(Bounds.max.x) || !IsFinite(Bounds.max.y))
                return false;
            Solid Entry;
            Entry.Bounds = Bounds;
            Entry.Surface = Surface;
            Solids.push_back(Entry);
            return true;
        }

        void clearSolids(){
            Solids.clear();
        }

        std::size_t solidCount() const{
            return Solids.size();
        }

        BodyId addBody(const Vector2& Position, const BodyProperties& Properties = BodyProperties())
        {
            if(!IsFinite(Position.x) || !IsFinite(Position.y))
                return BodyId();
            if(!IsFinite(Properties.HalfSize.x) || !IsFinite(Properties.HalfSize.y) || !(Properties.HalfSize. x > 0.0) ||!(Properties.HalfSize.y > 0.0))
                return BodyId();
                
            std::uint32_t Index;
            if(!FreeSlots.empty())
            {
                Index = FreeSlots.back();
                FreeSlots.pop_back();
            }
            else{
                Index = static_cast<std::uint32_t>(Slots.size());
                Slots.push_back(Slot());
            }

            Slot& Entry = Slots[Index];
            Entry.Body = PhysicsBody();
            Entry.Body.Properties = Properties;
            Entry.Body.Position = Position;
            Entry.Body.PreviousPosition = Position;
            Entry.Alive = true;
            evaluateState(Entry.Body);
            ++AliveCount;

            BodyId Id;
            Id.Index = Index;
            Id.Generation = Entry.Generation;
            return Id;
        }

        bool removeBody(BodyId Id)
        {
            if(body(Id) == nullptr)
                return false;
            Slot& Entry = Slots[Id.Index];
            Entry.Alive = false;
            ++Entry.Generation;
            if(Entry.Generation == 0)
                Entry.Generation = 1;
            FreeSlots.push_back(Id.Index);
            --AliveCount;
            return true;
        }
        
        PhysicsBody* body(BodyId Id)
        {
            if(!Id.valid() || Id.Index >= Slots.size())
                return nullptr;
            Slot& Entry = Slots[Id.Index];
            return (Entry.Alive && Entry.Generation == Id.Generation) ? &Entry.Body : nullptr;
        }

        const PhysicsBody* body(BodyId Id) const{
           if(!Id.valid() || Id.Index >= Slots.size())
                return nullptr;
            const Slot& Entry = Slots[Id.Index];
            return (Entry.Alive && Entry.Generation == Id.Generation) ? &Entry.Body : nullptr;
        }

        std::size_t bodyCount() const{
            return AliveCount;
        }

        bool teleport(BodyId Id, const Vector2& Position, const Vector2& Velocity = Vector2())
        {
            PhysicsBody* Target = body(Id);
            if(Target == nullptr)
                return false;
            if(!IsFinite(Position.x) || !IsFinite(Position.y) || !IsFinite(Velocity.x) || !IsFinite(Velocity.y))
                return false;
            Target->Position = Position;
            Target->PreviousPosition = Position;
            Target->Velocity = Velocity;
            for(int Side = 0; Side < 4; ++Side)
                Target->Touching[Side] = false;
            evaluateState(*Target);
            return true;
        }

        void step(Double Seconds)
        {
            if(!IsFinite(Seconds) || !(Seconds > 0.0))
                return;
            for(std::size_t Index = 0; Index < Slots.size(); ++Index)
            {
                if(Slots[Index].Alive)
                    stepBody(Slots[Index].Body, static_cast<std::uint32_t>(Index), Seconds);
            }
        }

        const std::vector<ImpactEvent>& impacts() const{
            return Impacts;
        }

        void clearImpacts()
        {
            Impacts.clear();
        }

    private:
        struct Slot
        {
            PhysicsBody Body;
            std::uint32_t Generation = 1;
            bool Alive = false;
        };

        static constexpr double kSkin = 1e-9;
        static constexpr double kGroundCosine = 0.7071;
        static constexpr int kLeft = 0;
        static constexpr int kRight = 1;
        static constexpr int kTop = 2;
        static constexpr int kBottom = 3;

        static Vector2 sideNormal(int Side)
        {
            switch(Side)
            {
                case kLeft:
                    return Vector2(1.0, 0.0);
                case kRight:
                    return Vector2(-1.0, 0.0);
                case kTop:
                    return Vector2(0.0, 1.0);
                default:
                    return Vector2(0.0, -1.0);
            }
        }

        PhysicsState airborneState(const PhysicsBody& B) const{
            const Vector2 Gravity = Settings.Gravity * B.Properties.GravityScale;
            if(!(Gravity.lengthSquared() > 1e-12))
                return PhysicsState::Floating;
            const Vector2 Up = (-Gravity) * (Double(1.0) / Gravity.length());
            return B.Velocity.dot(Up) > 0.0 ? PhysicsState::Rising : PhysicsState::Falling;
        }

        void evaluateState(PhysicsBody& B) const{
            B.GroundNormal = Vector2();
            const Vector2 Gravity = Settings.Gravity * B.Properties.GravityScale;
            if(Gravity.lengthSquared() > 1e-12)
            {
                const Vector2 Up = (-Gravity) * (Double(1.0) / Gravity.length());
                Double BestAlignment = kGroundCosine;
                int BestSide = -1;
                for(int Side = 0; Side < 4; ++Side)
                {
                    if(!B.Touching[Side])
                        continue;
                    const Vector2 Normal = sideNormal(Side);
                    const Double Alignment = Normal.dot(Up);
                    if(Alignment >= BestAlignment && B.Velocity.dot(Normal) <= 1e-9)
                    {
                        BestAlignment = Alignment;
                        BestSide = Side;
                    }
                }
                if(BestSide >= 0)
                {
                    B.State = PhysicsState::Grounded;
                    B.GroundNormal = sideNormal(BestSide);
                    B.GroudSurface = B.SideSurface[BestSide];
                    return;
                }
            }
            B.State = airborneState(B);
        } 

    const Solid* moveAxis(PhysicsBody& B, int Axis, double Distance) const{
        const double Direction = Distance > 0.0 ? 1.0 : -1.0;
        double Allowed = Direction * Distance;

        const double Center = (Axis == 0 ? B.Position.x : B.Position.y).raw();
        const double OtherCenter = (Axis == 0 ? B.Position.y : B.Position.x).raw();
        const double Half = (Axis == 0 ? B.Properties.HalfSize.x : B.Properties.HalfSize.y).raw();
        const double OtherHalf = (Axis == 0 ? B.Properties.HalfSize.y : B.Properties.HalfSize.x).raw();

        const Solid* Hit = nullptr;
        double HitFace = 0.0;
        for(const Solid& Candidate : Solids)
        {
            const double Near = (Axis == 0 ? Candidate.Bounds.min.x : Candidate.Bounds.min.y).raw();
            const double Far = (Axis == 0 ? Candidate.Bounds.max.x : Candidate.Bounds.max.y).raw();
            const double OtherNear = (Axis == 0 ? Candidate.Bounds.min.y : Candidate.Bounds.min.x).raw();
            const double OtherFar = (Axis == 0 ? Candidate.Bounds.max.y : Candidate.Bounds.max.x).raw();

            if(!(OtherCenter - OtherHalf < OtherFar - kSkin && OtherCenter + OtherHalf > OtherNear + kSkin))
                continue;
            
            const double Face = Direction > 0.0 ? Near : Far;
            double Gap = Direction > 0.0 ? Near - (Center + Half) : (Center - Half) - Far;
            if(Gap < -kSkin)
                continue;
            if(Gap < 0.0)
                Gap = 0.0;
            
            if(Gap < Allowed || (Hit == nullptr && Gap <= Allowed))
            {
                Allowed = Gap;
                Hit = &Candidate;
                HitFace = Face;
            }
        }
        Double& Coordinate = Axis == 0 ? B.Position.x : B.Position.y;
        if(Hit != nullptr)
            Coordinate = HitFace - Direction * Half;
        else
            Coordinate = Center + Direction * Allowed;
        return Hit;
    }

    void recordImpact(std::uint32_t Index, const Vector2& Normal, const Vector2& Where, const Double& Speed, const SurfaceMaterial& Surface)
    {
        if(Impacts.size() >= Settings.MaxImpactEvents)
            return;
        ImpactEvent Event;
        Event.Body.Index = Index;
        Event.Body.Generation = Slots[Index].Generation;
        Event.Normal = Normal;
        Event.Position = Where;
        Event.Speed = Speed;
        Event.Surface = Surface;
        Impacts.push_back(Event);
    }

    void stepBody(PhysicsBody& B, std::uint32_t Index, const Double& Dt)
    {
        const BodyProperties& P = B.Properties;
        B.PreviousPosition = B.Position;
        B.Launched = false;

        if(B.LaunchRequested)
        {
            if(B.PendingLaunch.Condition == LaunchCondition::Anytime || B.State == PhysicsState::Grounded)
            {
                B.Velocity += B.PendingLaunch.Velocity;
                B.Launched = true;

                if(B.State != PhysicsState::Grounded || B.PendingLaunch.Velocity.dot(B.GroundNormal) > 1e-9)
                    B.State = airborneState(B);
            }
            B.LaunchRequested = false;
        }

        Vector2 Gravity = Settings.Gravity * P.GravityScale;
        if(B.State == PhysicsState::Falling)
            Gravity = Gravity * P.FallGravityScale;
        B.Velocity += Gravity * Dt;

        const bool OnGround = B.State == PhysicsState::Grounded;
        const bool FloatingBody = B.State == PhysicsState::Floating;
        const int GroundAxis = Abs(B.GroundNormal.x) > 0.5 ? 0 : 1;
        Double Traction = 0.0;
        if(OnGround)
        {
            const Double Pressing = Max(-Gravity.dot(B.GroundNormal), Double(0.0));
            Traction = B.GroudSurface.Friction * P.Grip * Pressing;
        }
        for(int Axis = 0; Axis < 2; ++Axis)
        {
            Double& V = Axis == 0 ? B.Velocity.x : B.Velocity.y;
            const bool Controlled = B.MoveDrive.Acceleration > 0.0 && (Axis == 0 ? B.MoveDrive.ControlX : B.MoveDrive.ControlY);
            const bool AlongGround = OnGround && Axis != GroundAxis;
            if(Controlled)
            {
                const Double Target = Axis == 0 ? B.MoveDrive.Target.x : B.MoveDrive.Target.y;
                Double Push = B.MoveDrive.Acceleration;
                if(AlongGround)
                    Push = Min(Push, Traction);
                else if(!OnGround && !FloatingBody)
                {
                    Push = Push * P.AirControl;
                    V = MoveTowards(V, Target, Max(Push * Dt, Double(0.0)));
                }
            }
            else if(AlongGround)
            {
                V = MoveTowards(V, Double(0.0), Traction * Dt);
            }
        }
        if(!OnGround && P.AirDrag > 0.0)
            B.Velocity *= Double(1.0) / (Double(1.0) + P.AirDrag * Dt);

        if(P.MaxSpeed.x > 0.0)
            B.Velocity.x = Clamp(B.Velocity.x, -P.MaxSpeed.x, P.MaxSpeed.x);
        if(P.MaxSpeed.y > 0.0)
            B.Velocity.y = Clamp(B.Velocity.y, -P.MaxSpeed.y, P.MaxSpeed.y);
        if(P.LockX)
            B.Velocity.x = 0.0;
        if(P.LockY)
            B.Velocity.y = 0.0;


        bool WasTouching[4];
        for(int Side = 0; Side < 4; ++Side)
        {
            WasTouching[Side] = B.Touching[Side];
            B.Touching[Side] = false;
        }

        for(int Axis = 0; Axis < 2; ++Axis)
        {
            Double& V = Axis == 0 ? B.Velocity.x : B.Velocity.y;
            const double Distance = (V* Dt).raw();
            if(Distance == 0.0)
                continue;

            const Solid* Hit = moveAxis(B, Axis, Distance);
            if(Hit == nullptr)
                continue;
            
            const double Direction = Distance > 0.0 ? 1.0 : -1.0;
            const int Side = Axis == 0 ? (Direction > 0.0 ? kRight : kLeft) : (Direction > 0.0 ? kBottom : kTop);
            const Double Speed = Abs(V);
            const bool FreshContact = !WasTouching[Side];
            B.Touching[Side] = true;
            B.SideSurface[Side] = Hit->Surface;

            if(FreshContact)
            {
                if(Speed >= Settings.MinImpactSpeed)
                {
                    const Vector2 Normal = sideNormal(Side);
                    Vector2 Where = B.Position;
                    if(Axis == 0)
                        Where.x += Double(Direction) * P.HalfSize.x;
                    else
                        Where.y += Double(Direction) * P.HalfSize.y;
                    recordImpact(Index,Normal,Where,Speed,Hit->Surface);
                }
                const Double Bounce = Max(P.Restitution, Hit->Surface.Restitution);
                if(Bounce > 0.0 && Speed >= P.BounceThreshold)
                {
                    V = Double(-Direction) * Bounce * Speed;
                    continue;
                }

            }
            V = 0.0;

            evaluateState(B);
        }

       
    }
     PhysicsSettings Settings;
        std::vector<Solid> Solids;
        std::vector<Slot> Slots;
        std::vector<std::uint32_t> FreeSlots;
        std::size_t AliveCount = 0;
        std::vector<ImpactEvent> Impacts;
};      