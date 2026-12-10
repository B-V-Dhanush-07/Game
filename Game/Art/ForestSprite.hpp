#pragma once

#include "Engine/Renderer/Renderer.hpp"

namespace ForestArt {
enum Frame { UnlitShrine, LitShrine, Exit, Ladder, Plank, Spikes, ColdVent, HotVent, Flame, Lever, PulledLever, Scroll, Grille, Icicles, Roots, Crystals, Crate = 18, Coin, Nozzle, FirstJet = 22 };
inline void Draw(Renderer& renderer, const Texture& atlas, Frame frame, SDL_FRect destination) {
    const SDL_FRect src{float(frame % 6 * 128), float(frame / 6 * 128), 128, 128};
    renderer.DrawTexture(atlas, destination, &src);
}
}
