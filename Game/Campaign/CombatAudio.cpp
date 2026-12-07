#include "Game/Campaign/CombatAudio.hpp"

#include <array>
#include <cmath>
#include <numbers>

namespace {
constexpr int rate = 24000;
constexpr float tau = 2 * std::numbers::pi_v<float>;

struct Tone { float frequency, noise, overtone; };
constexpr Tone tones[] = {
    {119, 0.34f, 2.72f}, {263, 0.12f, 1.52f}, {395, 0.25f, 1.18f},
    {681, 0.21f, 2.34f}, {83, 0.23f, 1.34f}, {173, 0.18f, 2.02f},
};

Tone Voice(std::optional<Element> element) {
    return tones[element ? static_cast<unsigned>(*element) : 5u];
}
}

CombatAudio::~CombatAudio() { Stop(); }

void CombatAudio::Start() {
    if (stream) return;
    const SDL_AudioSpec spec{SDL_AUDIO_F32, 1, rate};
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (stream) {
        SDL_SetAudioStreamGain(stream, 0.77f);
        SDL_ResumeAudioStreamDevice(stream);
    }
}

void CombatAudio::Stop() {
    SDL_DestroyAudioStream(stream);
    stream = nullptr;
}

void CombatAudio::Cast(std::optional<Element> element, bool enemy, bool blade) {
    Play(element, std::nullopt, blade ? 0.14f : 0.18f, enemy ? -5.2f : 4.7f,
         blade ? 0.19f : 0.04f, false);
}

void CombatAudio::Clash(std::optional<Element> enemy, Element player, Outcome outcome) {
    constexpr float lengths[] = {0.34f, 0.26f, 0.17f, 0.39f};
    constexpr float bends[] = {5.0f, -1.5f, 2.0f, -7.0f};
    constexpr float grits[] = {0.10f, 0.23f, 0.04f, 0.30f};
    const auto index = static_cast<unsigned>(outcome);
    Play(player, enemy, lengths[index], bends[index], grits[index], true);
}

void CombatAudio::Play(std::optional<Element> first, std::optional<Element> second, float seconds,
                       float sweep, float grit, bool layered) {
    if (!stream) return;
    // A fresh contact should replace a backlog rather than sound late.
    if (SDL_GetAudioStreamQueued(stream) > rate * static_cast<int>(sizeof(float)) / 6)
        SDL_ClearAudioStream(stream);
    std::array<float, rate / 2> samples;
    const int length = static_cast<int>(seconds * rate);
    const auto a = Voice(first);
    const auto b = Voice(second);
    Uint32 noise = 524289u;
    float smoothed = 0.0f;
    for (int i = 0; i < length; ++i) {
        const float t = i / static_cast<float>(rate);
        const float progress = t / seconds;
        const float envelope = (1 - progress) * (1 - progress) * (i < 48 ? i / 48.0f : 1.0f);
        noise = noise * 1664525u + 1013904223u;
        const float dust = (noise >> 24) / 127.5f - 1.0f;
        smoothed = smoothed * 0.61f + dust * 0.39f;
        const float phase = tau * a.frequency * (t + sweep * t * t * 0.2f);
        const float other = tau * b.frequency * (t - sweep * t * t * 0.10f);
        const float attack = std::sin(phase) * 0.26f + std::sin(phase * a.overtone) * 0.13f;
        const float contact = layered ? std::sin(other) * 0.18f + std::sin(other * b.overtone) * 0.10f : 0.0f;
        samples[i] = (attack + contact + smoothed * (a.noise + grit)) * envelope * 0.66f;
    }
    SDL_PutAudioStreamData(stream, samples.data(), length * sizeof(float));
}
