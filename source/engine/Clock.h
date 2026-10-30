#pragma once
#include<chrono>
#include"../lib/Math/Math.h"

/*
 * @brief Clock class for constant time implementation. 
 */
class Clock{
  private:
    using ChronoClock = std::chrono::steady_clock;
    ChronoClock::time_point PrevTime;
    ChronoClock::time_point StartTime;

    Double deltaTime = 0.0;
    Double totalTime = 0.0;
    Double timePerTick = 1.0 / 60.0;
    Double accumulator = 0.0;
    Double maxDelta = 0.1;
    Double Scale = 1.0;
    Double RealDelta = 0.0;
    Double Fps = 0.0;

    Long FrameCount = 0;
    bool paused = false;
  public:
    /*
     * @brief Creates the clock and starts it.
     */
    Clock(){
      reset();
    }

    /*
     * @brief Resets the clock.
     */
    void reset(){
      PrevTime = ChronoClock::now();
      StartTime = PrevTime;
      deltaTime = 0.0;
      totalTime = 0.0;
      accumulator = 0.0;
      RealDelta = 0.0;
      Fps = 0.0;
      FrameCount = 0;
    }

    /*
     * @brief Progresses the clock by a tick. Call after every physics calculation.
     */
    void tick(){
      if(!ready())
        return;
      accumulator -= timePerTick;
      totalTime += timePerTick;
    }

    /*
     * @brief Progresses the clock by a step. Call after every graphic calculation.
     */
    void step(){
      ChronoClock::time_point Now = ChronoClock::now();
      RealDelta = Double(std::chrono::duration<double>(Now - PrevTime).count());
      PrevTime = Now;
      FrameCount += 1;
      deltaTime = paused ? 0.0 : Min(RealDelta * Scale, maxDelta);
      accumulator += deltaTime;
      if(RealDelta > 0.0)
        Fps += (1.0 / RealDelta - Fps) * 0.05;
    }

    /*
     * @brief Owes the clock one physics tick, even while paused. Useful for frame by frame debugging.
     */
    void stepOnce(){
      accumulator += timePerTick;
    }

    /*
     * @brief Returns true if a physics tick is owed.
     */
    bool ready() const{
      return accumulator >= timePerTick;
    }

    /*
     * @brief Returns how far between two ticks the clock is, in [0, 1], for interpolation.
     */
    Double alpha() const{
      return Saturate(accumulator / timePerTick);
    }

    /*
     * @brief Returns the time of the last step in seconds, 0 while paused.
     */
    Double delta() const{
      return deltaTime;
    }

    /*
     * @brief Returns the time of the last step in seconds, ignoring pause and time scale.
     */
    Double realDelta() const{
      return RealDelta;
    }

    /*
     * @brief Returns the simulated time in seconds, a multiple of the tick time.
     */
    Double total() const{
      return totalTime;
    }

    /*
     * @brief Returns the real time since the reset in seconds, ignoring pause and time scale.
     */
    Double elapsed() const{
      return std::chrono::duration<double>(ChronoClock::now() - StartTime).count();
    }

    /*
     * @brief Returns the number of steps since the reset.
     */
    Long frames() const{
      return FrameCount;
    }

    /*
     * @brief Returns the smoothed number of steps per second.
     */
    Double fps() const{
      return Fps;
    }

    /*
     * @brief Returns the current time scale.
     */
    Double scale() const{
      return Scale;
    }
    /*
     * @brief Returns the length of one physics tick in seconds.
     */
    Double tickTime() const{
      return timePerTick;
    }

    /*
     * @brief Sets the time scale, 1 is normal speed, 0.5 is slow motion. Never negative.
     */
    void setScale(Double NewScale){
      Scale = Max(NewScale, Double(0.0));
    }

    /*
     * @brief Sets the number of physics ticks per second. Call between frames.
     */
    void setTickRate(Double Hz){
      if(!IsFinite(Hz) || !(Hz > 0.0)){
        LogError("Clock.h", "Clock::setTickRate", "the tick rate must be finite and greater than zero.");
        return;
      }
      timePerTick = 1.0 / Hz;
    }

    /*
     * @brief Returns true if the clock is paused.
     */
    bool isPaused() const{
      return paused;
    }

    /*
     * @brief Stops the clock from collecting time.
     */
    void pause(){
      paused = true;
    }

    /*
     * @brief Lets the clock collect time again.
     */
    void resume(){
      paused = false;
    }
};
