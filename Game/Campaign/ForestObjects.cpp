#include "ForestObjects.hpp"
#include "Game/Player/Player.hpp"
#include <algorithm>
#include <cmath>

float CanopyWind(const SDL_FRect& box, float clock) {
    const float exposure = std::clamp((16 * TileMap::TileSize - box.y - box.h) / 448.0f, 0.0f, 1.0f);
    return exposure * std::sin(clock * 0.9f) * 72.0f;
}

float VentPhase(float clock, int column) {
    return std::fmod(clock + column * 0.37f, 4.0f);
}

void UpdateForestObjects(LevelFile& level, TileMap& map, const SDL_FRect& box, float clock, bool interact) {
    for (auto& obj : level.objects) {
        const auto [col, floor] = obj.at;
        const bool nearby = std::abs((box.x + box.w * 0.5f) - (col + 0.5f) * 64) < 72 &&
                            std::abs(box.y + box.h - floor * 64) < 70;
        if (obj.kind == ForestKind::Scroll && nearby) obj.active = true;
        if (obj.kind == ForestKind::Lever && nearby && interact) obj.active = true;
        if (obj.kind == ForestKind::Vent)
            map.SetTile(col, floor - 1, VentPhase(clock, col) >= 3.0f ? '!' : '.');
    }
    for (auto& obj : level.objects) {
        if (obj.kind != ForestKind::Gate) continue;
        obj.active = std::any_of(level.objects.begin(), level.objects.end(), [&](const auto& lever) {
            return lever.kind == ForestKind::Lever && lever.link == obj.link && lever.active;
        });
        for (int dy = 1; dy <= 3; ++dy) map.SetTile(obj.at.col, obj.at.row - dy, obj.active ? '.' : '=');
    }
}

TrapPulse SampleTrap(const Emitter& trap, float time) {
    constexpr float tile = TileMap::TileSize;
    const SDL_FPoint source{(trap.at.col + 0.5f - trap.dx*0.5f)*tile,
                            (trap.at.row + 0.5f - trap.dy*0.5f)*tile};
    const float phase = std::fmod(time + trap.at.col*0.19f + trap.at.row*0.07f, 5.0f);
    const float range = tile*trap.length;
    const float reach = range*std::clamp((phase-3.6f)/0.45f, 0.0f, 1.0f);
    SDL_FRect hit{source.x-12,source.y-12,24,24};
    if (trap.dx) { hit.x = source.x + std::min(0.0f,reach*trap.dx); hit.w=reach; }
    else { hit.y = source.y + std::min(0.0f,reach*trap.dy); hit.h=reach; }
    return {source,hit,phase};
}

void ApplyTraps(const std::vector<Emitter>& traps, Player& player, float time) {
    for (const auto& trap : traps) {
        const auto pulse = SampleTrap(trap,time);
        if (pulse.phase <= 3.6f || pulse.phase >= 4.5f ||
            !SDL_HasRectIntersectionFloat(&pulse.hit,&player.GetRect())) continue;
        if (!player.TakeDamage(trap.element == Element::Electric ? 30 : 15, pulse.source.x)) continue;
        if (trap.element == Element::Wind) player.ElementImpulse(trap.dx*620.0f,trap.dy*540.0f);
        if (trap.element == Element::Water) player.ElementImpulse(trap.dx*330.0f,-420.0f);
        if (trap.element == Element::Mud) player.ApplyMud(1.0f);
    }
}
