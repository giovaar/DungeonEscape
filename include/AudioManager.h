#pragma once
#include <array>
#include <raylib.h>

enum class Cue { Sword, Coin, Key, Door, Hit, Victory, GameOver, Count };

class AudioManager {
public:
    AudioManager();
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;
    void toggleMute();
    void play(Cue cue) const;
private:
    std::array<Sound, static_cast<unsigned>(Cue::Count)> sounds{};
    bool ready = false, muted = false;
};
