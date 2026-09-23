#pragma once

// ============================================================
// Audio
// ------------------------------------------------------------
// LIBRARY PURPOSE: Placeholder for the future custom audio system.
//                  It deliberately does nothing in this prototype.
// ============================================================

#include <string>
#include "../lib/Vector2.h"

struct Sound
{
    bool Valid = false;

    // Returns whether the sound handle is valid.
    bool valid() const { return Valid; }
};

struct AudioConfig
{
    int SampleRate = 48000;
    int Channels = 2;
    int BufferSize = 1024;
};

class Audio
{
public:
    // Starts the audio system.
    bool initialize(const AudioConfig&) { return true; }
    // Shuts down the audio system.
    void shutdown() {}
    // Loads a future sound resource; currently returns an empty sound.
    Sound loadSound(const std::string&) { return {}; }
    // Starts a sound; currently does nothing.
    void play(const Sound&, float = 1.0f) {}
    // Stops a sound; currently does nothing.
    void stop(const Sound&) {}
    // Changes master volume; currently does nothing.
    void setMasterVolume(float) {}
    // Changes music volume; currently does nothing.
    void setMusicVolume(float) {}
    // Changes effects volume; currently does nothing.
    void setEffectsVolume(float) {}
    // Moves the audio listener; currently does nothing.
    void setListener(const Vector2&) {}
    // Advances the audio system; currently does nothing.
    void update(float) {}
};
