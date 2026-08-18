#pragma once

// ============================================================
// Audio
// ------------------------------------------------------------
// LIBRARY PURPOSE: Sound and music playback and mixing.
// ============================================================


#include <string>
#include <cstdint>
#include "../lib/Vector2.h"

struct Sound
{
    std::uint32_t Handle = 0;
    // Handles valid for this object.
    // TODO: Implement this function.
    bool valid() const {}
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
    // Starts this system and prepares its resources.
    // TODO: Implement this function.
    bool initialize(const AudioConfig& Config) {}
    // Releases this system and its resources.
    // TODO: Implement this function.
    void shutdown() {}

    // Loads a sound resource.
    // TODO: Implement this function.
    Sound loadSound(const std::string& Path) {}
    // Starts playback of a sound.
    // TODO: Implement this function.
    void play(const Sound& Sound, float Volume = 1.0f) {}
    // Stops playback of a sound.
    // TODO: Implement this function.
    void stop(const Sound& Sound) {}
    // Changes the master audio volume.
    // TODO: Implement this function.
    void setMasterVolume(float Volume) {}
    // Changes the music volume.
    // TODO: Implement this function.
    void setMusicVolume(float Volume) {}
    // Changes the effects volume.
    // TODO: Implement this function.
    void setEffectsVolume(float Volume) {}
    // Moves the audio listener.
    // TODO: Implement this function.
    void setListener(const Vector2& Position) {}
    // Advances this system by one frame.
    // TODO: Implement this function.
    void update(float DeltaTime) {}
};
