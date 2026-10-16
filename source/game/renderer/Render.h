#pragma once

#include<algorithm>
#include<cmath>
#include<cstddef>
#include<cstdint>
#include<vector>

// Frame renderer
// kompilowany z argumentami -Wall -Wextra -Wpedantic -Wshadow -Wconversion plus AddressSanitizer oraz UBSan (claude)

struct CameraView
{
    float X = 0.0f;
    float Y = 0.0f;
    int ViewHeight = 0;
    int ViewWidth = 0;
};

struct RenderItem
{
    std::uint32_t Id = 0;
    std::uint32_t SpriteId = 0;
    std::uint32_t FrameIndex = 0;
    float X = 0.0f;
    float Y = 0.0f;
    int Width = 0;
    int Height = 0;
    int Layer = 0;
    int Order = 0;
    bool FlipX = false;
};

struct DrawCommand
{
    std::uint32_t Id = 0;
    std::uint32_t SpriteId = 0;
    std::uint32_t FrameIndex = 0;
    int ScreenX = 0;
    int ScreenY = 0;
    int Width = 0;
    int Height = 0;
    int Layer = 0;
    int Order = 0;
    std::uint32_t Sequence = 0;
    bool FlipX = false;
};

struct FramePlan
{
        int ViewHeight = 0;
        int ViewWidth = 0;
        std::uint32_t ClearColor =  0x000000FF;
        std::vector<DrawCommand> Commands;
        std::size_t Submitted = 0;
        std::size_t Culled = 0;
};

inline bool DrawCommandBefore(const DrawCommand& A, const DrawCommand B)
{
    if(A.Layer != B.Layer)
        return A.Layer < B.Layer;
    if(A.Order != B.Order)
        return A.Order < B.Order;
    return A.Sequence < B.Sequence;
}

class FramePlanner
{
    public:
        void beginFrame(const CameraView& Camera, std::uint32_t ClearColor = 0x000000FF)
        {
            View = Camera;
            Plan.ViewWidth = Camera.ViewWidth;
            Plan.ViewHeight = Camera.ViewHeight;
            Plan.ClearColor = ClearColor;
            Plan.Commands.clear();
            Plan.Submitted = 0;
            Plan.Culled = 0;
            Active = true;
      }

      bool submit(const RenderItem& Item)
      {
        if(!Active){
            return false;
        }

        const std::uint32_t Sequence = static_cast<std::uint32_t>(Plan.Submitted);
        ++Plan.Submitted;

        if(Item.Width <= 0 || Item.Height <= 0){
            ++Plan.Culled;
            return false;
        }

        const float RelX = std::floor(Item.X - View.X);
        const float RelY = std::floor(Item.Y - View.Y);
        const float Width = static_cast<float>(Item.Width);
        const float Height = static_cast<float>(Item.Height);
const float ViewW = static_cast<float>(View.ViewWidth);
const float ViewH = static_cast<float>(View.ViewHeight);

        const bool Visible = RelX > -kCoordinateLimit && RelY > -kCoordinateLimit && RelX + Width > 0.0f && RelX < ViewW && RelY + Height > 0.0f && RelY < ViewH;
        
        if(!Visible)
        {
            ++Plan.Culled;
            return false;
        }

        DrawCommand Command;
        Command.Id = Item.Id;
        Command.SpriteId = Item.SpriteId;
        Command.FrameIndex = Item.FrameIndex;
        Command.ScreenX = static_cast<int>(RelX);
        Command.ScreenY = static_cast<int>(RelY);
        Command.Width = Item.Width;
        Command.Height = Item.Height;
        Command.Layer = Item.Layer;
        Command.Order = Item.Order;
        Command.Sequence = Sequence;
        Command.FlipX = Item.FlipX;
        Plan.Commands.push_back(Command);
        return true;
      }

    const FramePlan& FinishFrame(){
        if(Active)
        {
            std::sort(Plan.Commands.begin(), Plan.Commands.end(), DrawCommandBefore);
            Active = false;
        }
        return Plan;
    }

    const FramePlan& build(const CameraView&& Camera, const RenderItem* Items, std::size_t Count, std::uint32_t ClearColor = 0x000000FF){
        beginFrame(Camera, ClearColor);
        if(Items != nullptr){
            for(std::size_t Index = 0; Index < Count; ++Index){
                submit(Items[Index]);
            }
            return FinishFrame();
        }

    }

    bool isActive() const{
        return Active;
    }

    const FramePlan& plan() const{
        return Plan;
    }

private:

static constexpr float kCoordinateLimit = 1.0e9f;

CameraView View;
FramePlan Plan;
bool Active = false;
};


class FrameHandler
{
    public:
        virtual ~FrameHandler() = default;
        virtual void handleFrame(const FramePlan& Plan) = 0;
};


class FrameRenderer{
public:
    void setHandler(FrameHandler* NewHandler)
    {
        Handler = NewHandler;
    }

    void beginFrame(const CameraView& Camera , std::uint32_t ClearColor = 0x000000FF)
    {
        Planner.beginFrame(Camera,ClearColor);
    }

    bool submit(const RenderItem& Item)
    {
        return Planner.submit(Item);
    }

    const FramePlan& endFrame()
    {
        const bool WasActive = Planner.isActive();
        const FramePlan& Plan = Planner.FinishFrame();
        if(WasActive && Handler != nullptr)
            Handler->handleFrame(Plan);
        return Plan; 
    }

private:
    FramePlanner Planner;
    FrameHandler* Handler = nullptr;

};


