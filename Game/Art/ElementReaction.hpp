#pragma once

#include "Game/Elements.hpp"

namespace Art {
enum class ImpactStyle {
    Fire, Water, Wind, Electric, Mud, Steam, Blood, Clash,
    FannedFire, ChargedWater, MudSpray, Plasma, MoltenClods,
    MistVortex, ThunderVortex, DustSpiral, GroundedSparks, PassThrough, ScatteredEmbers,
};

constexpr ImpactStyle StyleFor(std::optional<Element> element) {
    return element ? static_cast<ImpactStyle>(*element) : ImpactStyle::Clash;
}

constexpr ImpactStyle CombinationStyle(std::optional<Element> other, Element active) {
    if (!other) return ImpactStyle::Clash;
    using enum ImpactStyle;
    constexpr ImpactStyle combinations[5][5] = {
        {Fire,        Steam,        FannedFire,    Plasma,         MoltenClods},
        {Steam,       Water,        MistVortex,    ChargedWater,   MudSpray},
        {FannedFire,  MistVortex,   Wind,          ThunderVortex,  DustSpiral},
        {Plasma,      ChargedWater, ThunderVortex, Electric,       GroundedSparks},
        {MoltenClods, MudSpray,     DustSpiral,     GroundedSparks, Mud},
    };
    return combinations[static_cast<unsigned>(*other)][static_cast<unsigned>(active)];
}

struct OrderedReaction {
    Element player;
    Element enemy;
    bool playerRight;
    bool enemyRight;

    constexpr unsigned Index() const {
        return static_cast<unsigned>(player) * 5 + static_cast<unsigned>(enemy);
    }
    // Projectile examples in docs/Game_logic.md §6.6 are directional.
    constexpr ImpactStyle Core() const {
        if (Result() == Outcome::Neutral) return ImpactStyle::PassThrough;
        if (enemy == Element::Fire && player == Element::Wind) return ImpactStyle::ScatteredEmbers;
        if (enemy == Element::Fire && player == Element::Mud) return ImpactStyle::Steam;
        if (enemy == Element::Mud && player != Element::Mud) return ImpactStyle::Mud;
        return CombinationStyle(enemy, player);
    }
    constexpr Outcome Result() const { return ResolveElementContest(enemy, player); }
};
}
