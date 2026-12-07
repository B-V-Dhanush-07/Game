#pragma once

#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Elements.hpp"

#include <array>
#include <optional>

namespace CampaignDraw {
inline constexpr std::array<SDL_Color, 5> colors{{
    {255, 90, 31, 255}, {70, 140, 255, 255}, {143, 232, 196, 255},
    {255, 210, 31, 255}, {201, 138, 69, 255},
}};
inline SDL_Color Color(std::optional<Element> element) {
    return element ? colors[static_cast<unsigned>(*element)] : SDL_Color{181, 119, 248, 255};
}
inline void Rect(Renderer& renderer, SDL_FRect box, SDL_Color color) {
    renderer.DrawRect(box, color.r, color.g, color.b, color.a);
}
inline void World(Renderer& renderer, const Camera& camera, SDL_FRect box, SDL_Color color) {
    box.x -= camera.x;
    box.y -= camera.y;
    Rect(renderer, box, color);
}
inline void Text(Renderer& renderer, float x, float y, const char* text,
                 SDL_Color color = {230, 235, 246, 255}) {
    SDL_SetRenderDrawColor(renderer.GetSDLRenderer(), color.r, color.g, color.b, color.a);
    SDL_RenderDebugText(renderer.GetSDLRenderer(), x, y, text);
}
inline float MidX(const SDL_FRect& box) { return box.x + box.w * 0.5f; }
inline float MidY(const SDL_FRect& box) { return box.y + box.h * 0.5f; }
}
