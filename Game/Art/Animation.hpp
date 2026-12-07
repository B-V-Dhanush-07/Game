#pragma once

#include <SDL3/SDL.h>
#include <optional>

#include "Game/Elements.hpp"

class Camera;
class Renderer;

namespace Art {
enum class Figure { Hero, Blade, Archer, Caster, Bomber, Shield, Warden, BellPriest, Vayun };
enum class Motion { Idle, Run, Rise, Fall, Land, Throw, Strike, Windup, Hurt, Defeated, Severed };
struct Pose {
    Motion motion = Motion::Idle;
    float time = 0.0f;
    float progress = 0.0f;
    bool right = true;
};

void DrawFigure(Renderer&, const Camera&, const SDL_FRect&, Figure, const Pose&, SDL_Color accent, std::optional<Element> uniform = std::nullopt);
void DrawProjectile(Renderer&, const Camera&, const SDL_FRect&, float direction, float time,
                    std::optional<Element>, bool friendly);
void DrawSlash(Renderer&, const Camera&, SDL_FPoint origin, float radius, bool right,
               float progress, SDL_Color);
void DrawBurst(Renderer&, const Camera&, SDL_FPoint origin, float progress, SDL_Color accent, unsigned seed);
enum class ImpactStyle { Fire, Water, Wind, Electric, Mud, Steam, Blood, Clash };
constexpr ImpactStyle StyleFor(std::optional<Element> element) {
    return element ? static_cast<ImpactStyle>(*element) : ImpactStyle::Clash;
}
float ImpactLifetime(ImpactStyle style);
void DrawImpact(Renderer&, const Camera&, SDL_FPoint origin, ImpactStyle style, float age,
                SDL_Color accent, unsigned seed, bool right);
void DrawSigil(Renderer&, const Camera&, SDL_FPoint origin, float radius, float time, SDL_Color);
}
