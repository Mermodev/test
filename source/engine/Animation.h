#pragma once

// ============================================================
// Animation
// ------------------------------------------------------------
// LIBRARY PURPOSE: Runs the prototype's player animation. Both
//                  states share one clock, so switching between them
//                  keeps the same point in the animation cycle.
// ============================================================

#include "Sprite.h"
#include <algorithm>
#include <cmath>

class Animation
{
public:
    // Gives the animation its standing and moving textures.
    void setTextures(const Texture* Standing, const Texture* Moving)
    {
        StandingTexture = Standing;
        MovingTexture = Moving;
    }

    // Switches state without resetting the shared animation phase.
    void setMoving(bool Moving)
    {
        if(Moving == MovingState)
            return;

        TransitionStart = currentColor();
        MovingState = Moving;
        TransitionTime = 0.0f;
    }

    // Advances the shared animation clock and state transition.
    void update(float DeltaTime)
    {
        Time += DeltaTime;
        if(Time >= CycleLength)
            Time = std::fmod(Time, CycleLength);

        if(TransitionTime < TransitionLength)
            TransitionTime = std::min(TransitionTime + DeltaTime, TransitionLength);
    }

    // Returns the current sprite and smoothly animated color.
    Sprite sprite() const
    {
        Sprite Result;
        Result.TextureData = MovingState ? MovingTexture : StandingTexture;

        Color Current = currentColor();
        float Pulse = 0.72f + 0.28f * std::sin(Time * 2.0f * PI);

        Result.Red = Current.R * Pulse;
        Result.Green = Current.G * Pulse;
        Result.Blue = Current.B * Pulse;
        Result.Alpha = 1.0f;
        return Result;
    }

private:
    struct Color
    {
        float R;
        float G;
        float B;
    };

    static constexpr float PI = 3.14159265358979323846f;
    static constexpr float CycleLength = 1.2f;
    static constexpr float TransitionLength = 0.18f;

    // Returns a color at a point in one of the animation palettes.
    Color colorAt(bool Moving, float Phase) const
    {
        // Eight evenly spaced stages make the color change feel like
        // an animation rather than a single red/blue interpolation.
        static const Color MovingColors[] = {
            {1.00f, 0.05f, 0.05f},
            {1.00f, 0.18f, 0.03f},
            {1.00f, 0.32f, 0.02f},
            {1.00f, 0.48f, 0.01f},
            {1.00f, 0.32f, 0.02f},
            {1.00f, 0.18f, 0.03f},
            {1.00f, 0.08f, 0.04f},
            {1.00f, 0.15f, 0.08f}
        };

        static const Color StandingColors[] = {
            {0.08f, 0.18f, 1.00f},
            {0.12f, 0.16f, 1.00f},
            {0.22f, 0.10f, 1.00f},
            {0.38f, 0.08f, 1.00f},
            {0.52f, 0.06f, 0.92f},
            {0.38f, 0.08f, 1.00f},
            {0.20f, 0.13f, 1.00f},
            {0.10f, 0.18f, 1.00f}
        };

        const Color* Colors = Moving ? MovingColors : StandingColors;
        constexpr int StageCount = 8;
        float ExactStage = Phase * static_cast<float>(StageCount);
        int Stage = static_cast<int>(ExactStage) % StageCount;
        int NextStage = (Stage + 1) % StageCount;
        float T = ExactStage - static_cast<float>(Stage);
        T = T * T * (3.0f - 2.0f * T);

        return {
            Colors[Stage].R + (Colors[NextStage].R - Colors[Stage].R) * T,
            Colors[Stage].G + (Colors[NextStage].G - Colors[Stage].G) * T,
            Colors[Stage].B + (Colors[NextStage].B - Colors[Stage].B) * T
        };
    }

    // Returns the current normalized point in the animation cycle.
    float phase() const
    {
        return Time / CycleLength;
    }

    // Returns the color currently visible during a state transition.
    Color currentColor() const
    {
        if(TransitionTime >= TransitionLength)
            return colorAt(MovingState, phase());

        float T = TransitionTime / TransitionLength;
        T = T * T * (3.0f - 2.0f * T);
        Color Target = colorAt(MovingState, phase());
        return {
            TransitionStart.R + (Target.R - TransitionStart.R) * T,
            TransitionStart.G + (Target.G - TransitionStart.G) * T,
            TransitionStart.B + (Target.B - TransitionStart.B) * T
        };
    }

    const Texture* StandingTexture = nullptr;
    const Texture* MovingTexture = nullptr;
    float Time = 0.0f;
    float TransitionTime = TransitionLength;
    bool MovingState = false;
    Color TransitionStart = {0.08f, 0.18f, 1.00f};
};
