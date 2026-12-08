#pragma once

#include <SDL3/SDL.h>
#include <optional>

#include "Game/Art/ElementReaction.hpp"

class Camera;
class Renderer;

namespace Art {
class EffectSprites;
enum class WeaponEffect { Arrow, Orb, Slash, Blast };
enum class Figure { Hero, Blade, Archer, Caster, Bomber, Shield, Warden, BellPriest, Vayun };
enum class Motion { Idle, Run, Rise, Fall, Land, Throw, Strike, Windup, BowDraw, BowLoose, CastGather, CastRelease, Hurt, Defeated, Severed };
struct Pose {
    Motion motion = Motion::Idle;
    float time = 0.0f;
    float progress = 0.0f;
    bool right = true;
};

inline constexpr float ThrowRelease = 0.42f;
inline constexpr float BladeContact = 0.37f;
SDL_FPoint ThrowHand(const SDL_FRect& box, const Pose& pose);
void DrawThrowEnergy(Renderer&, const Camera&, const SDL_FRect&, const Pose&, Element);

void DrawFigure(Renderer&, const Camera&, const SDL_FRect&, Figure, const Pose&, SDL_Color accent, std::optional<Element> uniform = std::nullopt);
void DrawProjectile(Renderer&, const Camera&, const SDL_FRect&, float direction, float time,
                    std::optional<Element>, bool friendly, const EffectSprites* sprites = nullptr,
                    WeaponEffect weapon = WeaponEffect::Orb, float verticalSpeed = 0.0f);
void DrawSlash(Renderer&, const Camera&, SDL_FPoint origin, float radius, bool right,
               float progress, SDL_Color);
void DrawEnemyStrike(Renderer&, const Camera&, SDL_FPoint origin, float radius, bool right,
                     float progress, std::optional<Element>, SDL_Color, const EffectSprites*);
void DrawEnemyBlast(Renderer&, const Camera&, SDL_FPoint origin, float age, bool right,
                    std::optional<Element>, SDL_Color, const EffectSprites*);
void DrawBurst(Renderer&, const Camera&, SDL_FPoint origin, float progress, SDL_Color accent, unsigned seed);
float ImpactLifetime(ImpactStyle style);
void DrawImpact(Renderer&, const Camera&, SDL_FPoint origin, ImpactStyle style, float age,
                SDL_Color accent, unsigned seed, bool right, const EffectSprites* sprites = nullptr);
void DrawOrderedReaction(Renderer&, const Camera&, SDL_FPoint origin, const OrderedReaction&,
                         float age, unsigned seed, const EffectSprites*);
void DrawResidue(Renderer&, const Camera&, SDL_FPoint origin, Element, float time, float opacity, float scale);
void DrawChain(Renderer&, const Camera&, SDL_FPoint start, SDL_FPoint end, float time, float opacity);
void DrawSigil(Renderer&, const Camera&, SDL_FPoint origin, float radius, float time, SDL_Color);
}
