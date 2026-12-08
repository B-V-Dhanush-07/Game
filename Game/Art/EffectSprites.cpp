#include "Game/Art/EffectSprites.hpp"

#include <string>
#include "Engine/Renderer/Renderer.hpp"

namespace Art {
void EffectSprites::Load(Renderer& renderer) {
    constexpr const char* names[] = {"fire", "water", "wind", "electric", "mud"};
    for (std::size_t i = 0; i < projectiles.size(); ++i) {
        const std::string path = std::string("Assets/Effects/") + names[i];
        projectiles[i].Load(renderer.GetSDLRenderer(), path + "-projectile.png");
        impacts[i].Load(renderer.GetSDLRenderer(), path + "-impact.png");
    }
}

void EffectSprites::Shutdown() {
    for (auto& texture : projectiles) texture.Destroy();
    for (auto& texture : impacts) texture.Destroy();
}

const Texture& EffectSprites::Projectile(Element element) const {
    return projectiles[static_cast<unsigned>(element)];
}

const Texture& EffectSprites::Impact(Element element) const {
    return impacts[static_cast<unsigned>(element)];
}
}
