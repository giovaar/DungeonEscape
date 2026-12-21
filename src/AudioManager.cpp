#include "AudioManager.h"
#include <string>

AudioManager::AudioManager() {
    InitAudioDevice();
    ready = IsAudioDeviceReady();
    if (!ready) return;
    constexpr const char* names[] = {
        "sword.wav", "coin.wav", "key.wav", "door.wav", "hit.wav", "victory.wav", "gameover.wav"
    };
    static_assert(sizeof(names) / sizeof(*names) == static_cast<unsigned>(Cue::Count));
    for (unsigned i = 0; i < sounds.size(); ++i) {
        const std::string path = std::string("assets/sounds/") + names[i];
        if (FileExists(path.c_str())) sounds[i] = LoadSound(path.c_str());
    }
}

AudioManager::~AudioManager() {
    if (!ready) return;
    for (Sound sound : sounds)
        if (IsSoundValid(sound)) UnloadSound(sound);
    CloseAudioDevice();
}

void AudioManager::toggleMute() {
    muted = !muted;
    if (ready) SetMasterVolume(muted ? 0.f : 1.f);
}

void AudioManager::play(Cue cue) const {
    Sound sound = sounds[static_cast<unsigned>(cue)];
    if (ready && !muted && IsSoundValid(sound)) PlaySound(sound);
}
