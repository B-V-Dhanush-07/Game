#pragma once

#include <array>
#include "Engine/Renderer/Texture.hpp"
#include "Game/Elements.hpp"

class Renderer;

namespace Art {
class EffectSprites {
public:
    void Load(Renderer& renderer);
    void Shutdown();
    const Texture& Projectile(Element element) const;
    const Texture& Impact(Element element) const;

private:
    std::array<Texture, 5> projectiles;
    std::array<Texture, 5> impacts;
};
}
