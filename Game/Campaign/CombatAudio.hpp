#pragma once

#include <optional>
#include <SDL3/SDL_audio.h>

#include "Game/Elements.hpp"

class CombatAudio {
public:
    ~CombatAudio();
    void Start();
    void Stop();
    void Cast(std::optional<Element> element, bool enemy, bool blade = false);
    void Clash(std::optional<Element> enemy, Element player, Outcome outcome);

private:
    void Play(std::optional<Element> first, std::optional<Element> second, float seconds,
              float sweep, float grit, bool layered);
    SDL_AudioStream* stream = nullptr;
};
