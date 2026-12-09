#include "audio/audio.h"

#include <algorithm>
#include <cmath>
#include <functional>

namespace kolek {
namespace {

constexpr int SAMPLE_RATE = 44100;
constexpr float TAU = 6.28318530718f;

// Детерминированный шум: не зависит от игрового rngState, чтобы звук
// не сбивал синхронизацию мира в сетевой игре.
struct Noise {
    uint32_t state = 0x9e3779b9u;
    float next()
    {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>(state >> 8) / 8388608.0f - 1.0f;
    }
};

using Synth = std::function<float(float, Noise&)>;

float decay(float t, float k)
{
    return std::exp(-t * k);
}

float square(float phase)
{
    return std::sin(phase) >= 0.0f ? 1.0f : -1.0f;
}

std::vector<int16_t> makeClip(float seconds, Synth fn)
{
    const int n = std::max(1, static_cast<int>(seconds * SAMPLE_RATE));
    std::vector<int16_t> out(static_cast<size_t>(n));
    Noise noise;
    for (int i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / SAMPLE_RATE;
        float v = fn(t, noise);
        v = std::max(-1.0f, std::min(1.0f, v));
        out[static_cast<size_t>(i)] = static_cast<int16_t>(v * 32000.0f);
    }
    return out;
}

} // namespace

void Audio::buildClips()
{
    clips.resize(SFX_COUNT);

    // Прыжок: короткий восходящий тон.
    clips[SFX_JUMP] = makeClip(0.14f, [](float t, Noise&) {
        const float phase = TAU * (300.0f * t + 1100.0f * t * t);
        const float v = std::sin(phase) * 0.45f + square(phase) * 0.12f;
        return v * decay(t, 16.0f);
    });

    // Приземление: глухой удар.
    clips[SFX_LAND] = makeClip(0.10f, [](float t, Noise& n) {
        const float v = n.next() * 0.35f +
                        std::sin(TAU * 70.0f * t) * 0.45f;
        return v * decay(t, 30.0f);
    });

    // Дробовик: шумовой хлопок и низкий тычок.
    clips[SFX_SHOTGUN] = makeClip(0.32f, [](float t, Noise& n) {
        const float v = n.next() * 0.75f * decay(t, 16.0f) +
                        std::sin(TAU * 95.0f * t) * 0.65f * decay(t, 11.0f) +
                        std::sin(TAU * 210.0f * t) * 0.20f * decay(t, 24.0f);
        return v * 0.85f;
    });

    // Автомат: резкий короткий щелчок.
    clips[SFX_RIFLE] = makeClip(0.11f, [](float t, Noise& n) {
        const float v = n.next() * 0.70f * decay(t, 52.0f) +
                        std::sin(TAU * 170.0f * t) * 0.40f * decay(t, 34.0f);
        return v * 0.80f;
    });

    // Перезарядка: два металлических щелчка.
    clips[SFX_RELOAD] = makeClip(0.18f, [](float t, Noise& n) {
        float click = 0.0f;
        if (t < 0.03f) click = decay(t, 90.0f);
        else if (t > 0.10f && t < 0.135f) click = decay(t - 0.10f, 80.0f);
        const float v = n.next() * click * 0.55f +
                        std::sin(TAU * 1400.0f * t) * click * 0.12f;
        return v;
    });

    // Попадание: сухой шлепок.
    clips[SFX_HIT] = makeClip(0.06f, [](float t, Noise& n) {
        const float v = n.next() * decay(t, 65.0f) * 0.55f +
                        std::sin(TAU * 380.0f * t) * decay(t, 45.0f) * 0.25f;
        return v;
    });

    // Смерть монстра: падающий хрип.
    clips[SFX_MONSTER_DIE] = makeClip(0.34f, [](float t, Noise& n) {
        const float phase = TAU * (260.0f * t - 300.0f * t * t);
        const float v = square(phase) * 0.30f + n.next() * 0.18f +
                        std::sin(phase) * 0.18f;
        return v * decay(t, 5.0f);
    });

    // Подбор награды: две восходящие ноты.
    clips[SFX_PICKUP] = makeClip(0.22f, [](float t, Noise&) {
        const bool second = t >= 0.075f;
        const float lt = second ? t - 0.075f : t;
        const float freq = second ? 1320.0f : 880.0f;
        const float v = std::sin(TAU * freq * lt) * 0.35f +
                        std::sin(TAU * freq * 2.0f * lt) * 0.10f;
        return v * decay(lt, 14.0f);
    });

    // Дверь: низкий гул и скрип.
    clips[SFX_DOOR] = makeClip(0.50f, [](float t, Noise& n) {
        const float v = std::sin(TAU * 58.0f * t) * 0.45f * decay(t, 3.0f) +
                        n.next() * 0.12f * decay(t, 2.0f) +
                        std::sin(TAU * (220.0f + 60.0f * t) * t) * 0.08f *
                            decay(t, 2.5f);
        return v;
    });

    // Взрыв гранаты: шум и низкий бум.
    clips[SFX_EXPLOSION] = makeClip(0.70f, [](float t, Noise& n) {
        const float v = n.next() * 0.90f * decay(t, 6.0f) +
                        std::sin(TAU * 45.0f * t) * 0.65f * decay(t, 4.0f) +
                        std::sin(TAU * 130.0f * t) * 0.20f * decay(t, 12.0f);
        return v * 0.95f;
    });

    // Выстрел братка: тише и глуше автомата.
    clips[SFX_ENEMY_SHOT] = makeClip(0.13f, [](float t, Noise& n) {
        const float v = n.next() * 0.45f * decay(t, 48.0f) +
                        std::sin(TAU * 135.0f * t) * 0.35f * decay(t, 30.0f);
        return v * 0.75f;
    });

    // Бросок гранаты: короткий свист.
    clips[SFX_THROW] = makeClip(0.16f, [](float t, Noise& n) {
        const float phase = TAU * (200.0f * t + 900.0f * t * t);
        const float v = std::sin(phase) * 0.18f + n.next() * 0.06f;
        return v * decay(t, 9.0f);
    });

    // Гибель Коляна: длинный падающий тон.
    clips[SFX_DEATH] = makeClip(0.75f, [](float t, Noise& n) {
        const float phase = TAU * (380.0f * t - 210.0f * t * t);
        const float v = square(phase) * 0.28f + std::sin(phase) * 0.22f +
                        n.next() * 0.05f;
        return v * decay(t, 2.6f);
    });

    // Меню: мягкий блип.
    clips[SFX_MENU] = makeClip(0.07f, [](float t, Noise&) {
        const float v = std::sin(TAU * 700.0f * t) * 0.28f +
                        std::sin(TAU * 1400.0f * t) * 0.08f;
        return v * decay(t, 26.0f);
    });
}

bool Audio::init()
{
    if (dev) return true;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        SDL_Log("audio: SDL_InitSubSystem failed: %s", SDL_GetError());
        return false;
    }

    buildClips();

    SDL_AudioSpec want{};
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 1024;
    want.callback = &Audio::sdlCallback;
    want.userdata = this;

    SDL_AudioSpec have{};
    dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (!dev) {
        SDL_Log("audio: SDL_OpenAudioDevice failed: %s", SDL_GetError());
        return false;
    }
    SDL_PauseAudioDevice(dev, 0);
    return true;
}

void Audio::shutdown()
{
    if (dev) {
        SDL_CloseAudioDevice(dev);
        dev = 0;
    }
    voices.clear();
}

void Audio::play(SoundId id, float volume)
{
    if (!dev || muted || master <= 0.0f || volume <= 0.0f) return;
    const int idx = static_cast<int>(id);
    if (idx < 0 || idx >= static_cast<int>(clips.size())) return;
    if (clips[static_cast<size_t>(idx)].empty()) return;

    volume = std::min(volume, 1.0f);
    SDL_LockAudioDevice(dev);
    if (voices.size() >= 24) voices.erase(voices.begin());
    voices.push_back(SoundVoice{&clips[static_cast<size_t>(idx)], 0, volume});
    SDL_UnlockAudioDevice(dev);
}

void Audio::sdlCallback(void* userdata, Uint8* stream, int len)
{
    Audio* self = static_cast<Audio*>(userdata);
    SDL_memset(stream, 0, len);

    int16_t* out = reinterpret_cast<int16_t*>(stream);
    const int frames = len / static_cast<int>(sizeof(int16_t));

    for (SoundVoice& voice : self->voices) {
        if (!voice.data) continue;
        const std::vector<int16_t>& clip = *voice.data;
        for (int i = 0; i < frames && voice.pos < clip.size(); ++i) {
            const int mixed = static_cast<int>(out[i]) +
                static_cast<int>(clip[voice.pos++] * voice.volume * self->master);
            out[i] = static_cast<int16_t>(std::max(-32768, std::min(32767, mixed)));
        }
    }

    self->voices.erase(
        std::remove_if(self->voices.begin(), self->voices.end(),
                       [](const SoundVoice& v) {
                           return !v.data || v.pos >= v.data->size();
                       }),
        self->voices.end());
}

} // namespace kolek
