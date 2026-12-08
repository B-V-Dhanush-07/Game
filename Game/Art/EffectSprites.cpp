#include "Game/Art/EffectSprites.hpp"

#include <string>
#include "Engine/Renderer/Renderer.hpp"

namespace Art {
void EffectSprites::Load(Renderer& renderer) {
    fireWindFrames.Load(renderer.GetSDLRenderer(), "Assets/Effects/fire-wind-frames.png");
    constexpr const char* weapons[] = {"arrow", "orb", "slash", "blast"};
    constexpr const char* names[] = {"fire", "water", "wind", "electric", "mud"};
    for (std::size_t i = 0; i < projectiles.size(); ++i) {
        const std::string path = std::string("Assets/Effects/") + names[i];
        projectiles[i].Load(renderer.GetSDLRenderer(), path + "-projectile.png");
        impacts[i].Load(renderer.GetSDLRenderer(), path + "-impact.png");
        for (std::size_t weapon = 0; weapon < enemyAttacks.size(); ++weapon) {
            const std::string enemyPath = std::string("Assets/Effects/Enemies/") + names[i] +
                                          "-" + weapons[weapon] + ".png";
            enemyAttacks[weapon][i].Load(renderer.GetSDLRenderer(), enemyPath);
        }
    }
}

void EffectSprites::Shutdown() {
    fireWindFrames.Destroy();
    for (auto& texture : projectiles) texture.Destroy();
    for (auto& texture : impacts) texture.Destroy();
    for (auto& weapon : enemyAttacks)
        for (auto& texture : weapon) texture.Destroy();
}

const Texture& EffectSprites::Projectile(Element element) const {
    return projectiles[static_cast<unsigned>(element)];
}

const Texture& EffectSprites::Impact(Element element) const {
    return impacts[static_cast<unsigned>(element)];
}
const Texture& EffectSprites::Enemy(WeaponEffect weapon, Element element) const {
    return enemyAttacks[static_cast<unsigned>(weapon)][static_cast<unsigned>(element)];
}
}
