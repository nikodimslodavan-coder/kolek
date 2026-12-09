#pragma once

#include <SDL.h>
#include <cstdint>
#include <vector>

namespace kolek {

// Звуковые эффекты игры. Все клипы синтезируются при запуске, поэтому
// не требуют внешних файлов и одинаково работают на Windows, Linux и Android.
enum SoundId {
    SFX_JUMP = 0,
    SFX_LAND,
    SFX_SHOTGUN,
    SFX_RIFLE,
    SFX_RELOAD,
    SFX_HIT,
    SFX_MONSTER_DIE,
    SFX_PICKUP,
    SFX_DOOR,
    SFX_EXPLOSION,
    SFX_ENEMY_SHOT,
    SFX_THROW,
    SFX_DEATH,
    SFX_MENU,
    SFX_COUNT
};

struct SoundVoice {
    const std::vector<int16_t>* data = nullptr;
    size_t pos = 0;
    float volume = 1.0f;
};

// Простой микшер поверх SDL Audio: короткие одноголосные клипы можно
// накладывать друг на друга (выстрел + попадание + взрыв).
struct Audio {
    SDL_AudioDeviceID dev = 0;
    std::vector<std::vector<int16_t>> clips;
    std::vector<SoundVoice> voices;
    bool muted = false;
    float master = 0.75f;

    Audio() = default;
    ~Audio() { shutdown(); }
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool init();
    void shutdown();
    void setEnabled(bool on) { muted = !on; }
    bool enabled() const { return !muted; }
    void play(SoundId id, float volume = 1.0f);

private:
    static void sdlCallback(void* userdata, Uint8* stream, int len);
    void buildClips();
};

} // namespace kolek
