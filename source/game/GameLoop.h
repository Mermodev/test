#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

#include "engine/Clock.h"
#include "engine/Framebuffer.h"
#include "game/renderer/Render.h"
#include "game/renderer/Rasterizer.h"
#include "engine/Input.h"
#include "engine/Window.h"

class Gameloop;

inline double LoopSeconds(const Double& Value){
    return Value.raw();
}

struct LoopConfig
{
    double TickRate = 60.0; // must be > 0
    double FrameLimit = 60.0; // 0 = no limit
};

class RenderContext
{
    public:
        RenderContext(FrameRenderer& Target, int ViewWidthValue, int ViewHeightValue, double AlphaValue) 
            : Renderer(Target), Width(ViewWidthValue), Height(ViewHeightValue), BlendFactor(AlphaValue)
        {
        }

        void setCamera(const CameraView& Camera, std::uint32_t ClearColor = 0x000000FF)
        {
            Renderer.beginFrame(Camera, ClearColor);
        }

        bool submit(const RenderItem& Item)
        {
            return Renderer.submit(Item);
        }
        int viewWidth() const{
            return Width;
        }
        int viewHeight() const{
            return Height;
        }

        double alpha() const{
            return BlendFactor;
        }

        private:
            FrameRenderer& Renderer;
            int Width;
            int Height;
            double BlendFactor;
};

class GameState
{
public:
    virtual ~GameState() = default;

    virtual void onEnter() {}
    virtual void onExit() {}
    virtual void onPause() {}
    virtual void onResume() {}

    virtual void handleInput(const Input& Keys) { (void)Keys; }
    virtual void fixedUpdate(double Seconds) { (void)Seconds;}
    virtual void frameUpdate(double Seconds) { (void)Seconds; }
    virtual void render(RenderContext& Context) const { (void)Context;}

    protected:
        Gameloop& loop() const{
            return *Owner;
        }

    private:
        friend class Gameloop;
        Gameloop* Owner = nullptr;
};


class Gameloop
{
    public:
    explicit Gameloop(const LoopConfig& Config = LoopConfig()) : Settings(Config)
    {
    }

    ~Gameloop(){
        shutdown();
    }

    Gameloop(const Gameloop&) = delete;
    Gameloop& operator=(const Gameloop&) = delete;

    bool initialize(const WindowConfig& Config)
    {
        if(Initialized)
            return false;
        if(!std::isfinite(Settings.TickRate) || !(Settings.TickRate > 0.0))
            return false;
        if(!std::isfinite(Settings.FrameLimit) || !(Settings.FrameLimit >= 0.0))
            return false;
        if(!Frame.resize(Config.VirtualWidth, Config.VirtualHeight))
            return false;
        if(!AppWindow.create(Config))
            return false;

        Handler.bindSurface(PixelSurface{Frame.pixels(), Frame.width(), Frame.height(), Frame.width()});
        Renderer.setHandler(&Handler);
        
        FrameSeconds = Settings.FrameLimit > 0.0 ? 1.0 / Settings.FrameLimit : 0.0;
        LoopClock.setTickRate(Settings.TickRate);
        LoopClock.reset();

        QuitRequested = false;
        Initialized = true;
        return true;
    }


    void shutdown()
    {
        Pending.clear();
        while(!Stack.empty())
            removeTop();
        if(Initialized)
        {
            AppWindow.destroy();
            Initialized = false;
        }
    }

    void run()
    {
        while(runFrame())
        {
        }
    }

    bool runFrame()
    {
        if(!Initialized)
            return false;

        const std::chrono::steady_clock::time_point FrameStart = std::chrono::steady_clock::now();

        applyPendingChanges();
        if(QuitRequested || Stack.empty())
            return false;

        Keys.beginFrame();
        AppWindow.pollEvents();
        Keys.processEvents();
        if(AppWindow.shouldClose())
        {
            QuitRequested = true;
            return false;
        }

        LoopClock.step();

        GameState& Current = *Stack.back();

        Current.handleInput(Keys);

        int Ticks = 0;
        while(LoopClock.ready() && Ticks < kMaxTicksPerFrame)
        {
            Current.fixedUpdate(LoopSeconds(LoopClock.tickTime()));
            LoopClock.tick();
            ++Ticks;
        }

        Current.frameUpdate(LoopSeconds(LoopClock.delta()));

        const int ViewWidth = Frame.width();
        const int ViewHeight = Frame.height();
        Renderer.beginFrame(CameraView{0.0f, 0.0f, ViewWidth, ViewHeight});
        RenderContext Context(Renderer, ViewWidth, ViewHeight, LoopSeconds(LoopClock.alpha()));
        Current.render(Context);
        Renderer.endFrame();
        Frame.presentTo(AppWindow);

        if(FrameSeconds > 0.0)
        {
            std::this_thread::sleep_until(
                FrameStart + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                    std::chrono::duration<double>(FrameSeconds)
                )
            );
        }
        return true;
    }


    void pushState(std::unique_ptr<GameState> NewState)
    {
        queue(ChangeKind::Push, std::move(NewState));
    }

    void replaceState(std::unique_ptr<GameState> NewState)
    {
        queue(ChangeKind::Replace, std::move(NewState));
    } 

    void popState()
    {
        queue(ChangeKind::Pop, nullptr);
    }

    template <typename StateType, typename... Arguments>
    void emplaceState(Arguments&&... Values)
    {
        pushState(std::make_unique<StateType>(std::forward<Arguments>(Values)...));
    }

    void quit()
    {
        QuitRequested = true;
    }

    void pause()
    {
        LoopClock.pause();
    }

    void resume(){
        LoopClock.resume();
    }

    bool paused() const
    {
        return LoopClock.isPaused();
    }

    void stepOnce()
    {
        LoopClock.stepOnce();
    }

    void setTimeScale(double Scale){
        if(std::isfinite(Scale))
            LoopClock.setScale(Scale);
    }

    bool setTickRate(double Hz)
    {
        if(!std::isfinite(Hz) || !(Hz > 0.0))
            return false;
        Settings.TickRate = Hz;
        LoopClock.setTickRate(Hz);
        return true;
    }

    double tickRate() const{
        return Settings.TickRate;
    }

    const Clock& clock() const{
        return LoopClock;
    }
    Input& input()
    {
        return Keys;
    }

    GameWindow& window()
    {
        return AppWindow;
    }

    FrameBuffer& frame()
    {
        return Frame;
    }

    ProgramRenderer& programrenderer()
    {
        return Handler;
    }

    std::size_t stateCount() const{
        return Stack.size();
    }

    bool initialized() const
    {
        return Initialized;
    }

private:
    enum class ChangeKind
    {
        Push,
        Replace,
        Pop
    };

    struct Change
    {
        ChangeKind Kind = ChangeKind::Pop;
        std::unique_ptr<GameState> State;
    };

    static constexpr int kMaxTicksPerFrame = 1000;

    void queue(ChangeKind Kind, std::unique_ptr<GameState> NewState)
    {
        if(Kind != ChangeKind::Pop && NewState == nullptr)
            return;
        Change Entry;
        Entry.Kind = Kind;
        Entry.State = std::move(NewState);
        Pending.push_back(std::move(Entry));
    }

    void applyPendingChanges()
    {
        while(!Pending.empty())
        {
            std::vector<Change> Batch;
            Batch.swap(Pending);
            for(Change& Entry : Batch)
            {
                switch(Entry.Kind)
                {
                    case ChangeKind::Push:
                        if(!Stack.empty())
                            Stack.back()->onPause();
                        enter(std::move(Entry.State));
                        break;
                    case ChangeKind::Replace:
                        if(!Stack.empty())
                            removeTop();
                        enter(std::move(Entry.State));
                        break;
                    case ChangeKind::Pop:
                        if(!Stack.empty())
                        {
                            removeTop();
                            if(!Stack.empty())
                                Stack.back()->onResume();
                        }
                        break;
                }
            }
        }
    }

    void enter(std::unique_ptr<GameState> NewState)
    {
        NewState->Owner = this;
        Stack.push_back(std::move(NewState));
        Stack.back()->onEnter();
    }

    void removeTop()
    {
        Stack.back()->onExit();
        Stack.pop_back();
    }

    LoopConfig Settings;
    double FrameSeconds =0.0;
    bool Initialized = false;
    bool QuitRequested = false;

    Clock LoopClock;
    Input Keys;
    GameWindow AppWindow;
    FrameBuffer Frame;
    ProgramRenderer Handler;
    FrameRenderer Renderer;

    std::vector<std::unique_ptr<GameState>> Stack;
    std::vector<Change> Pending;
    
};
