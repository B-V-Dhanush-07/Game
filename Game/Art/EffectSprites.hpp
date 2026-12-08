#pragma once

#include <array>
#include "Engine/Renderer/Texture.hpp"
#include "Game/Art/Animation.hpp"

class Renderer;

namespace Art {
class EffectSprites {
public:
    void Load(Renderer& renderer);
    void Shutdown();
    const Texture& Projectile(Element element) const;
    const Texture& Impact(Element element) const;
    const Texture& FireWindFrames() const { return fireWindFrames; }
    const Texture& Enemy(WeaponEffect weapon, Element element) const;

private:
    Texture fireWindFrames;
    std::array<Texture, 5> projectiles;
    std::array<Texture, 5> impacts;
    std::array<std::array<Texture, 5>, 4> enemyAttacks;
};
}
