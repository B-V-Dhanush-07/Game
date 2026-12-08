#include "Game/Art/ElementReaction.hpp"

#include <array>
#include <iostream>
#include <string_view>

namespace {
char Code(Outcome outcome) {
    switch (outcome) {
        case Outcome::Counter: return 'C';
        case Outcome::Same: return 'S';
        case Outcome::Neutral: return 'N';
        case Outcome::Backfire: return 'B';
    }
    return '?';
}
}

int main() {
    constexpr Element elements[] = {
        Element::Fire, Element::Water, Element::Wind, Element::Electric, Element::Mud,
    };
    constexpr std::string_view expected[] = {"SCCNC", "CSNCC", "BNSCC", "NBNSC", "CCCCS"};

    using Art::ImpactStyle;
    using enum Art::ImpactStyle;
    constexpr Art::ImpactStyle cores[5][5] = {
        {Fire, Steam, ScatteredEmbers, PassThrough, Steam},
        {Steam, Water, PassThrough, ChargedWater, MudSpray},
        {FannedFire, PassThrough, Wind, ThunderVortex, DustSpiral},
        {PassThrough, ChargedWater, PassThrough, Electric, GroundedSparks},
        {Mud, Mud, Mud, Mud, Mud},
    };

    bool passed = true;
    for (std::size_t enemy = 0; enemy < std::size(elements); ++enemy) {
        for (std::size_t player = 0; player < std::size(elements); ++player) {
            const Art::OrderedReaction reaction{elements[player], elements[enemy], true, false};
            if (reaction.Index() != player * std::size(elements) + enemy ||
                Code(reaction.Result()) != expected[enemy][player] ||
                reaction.Core() != cores[enemy][player]) {
                std::cerr << "Unexpected matchup at row " << enemy << ", column " << player << '\n';
                passed = false;
            }
        }

        if (ResolveElementContest(elements[enemy], std::nullopt) != Outcome::Neutral ||
            ResolveElementContest(std::nullopt, elements[enemy]) != Outcome::Neutral) {
            std::cerr << "Void matchup should be neutral for element " << enemy << '\n';
            passed = false;
        }
    }

    if (ResolveElementContest(std::nullopt, std::nullopt) != Outcome::Neutral) {
        std::cerr << "Void against Void should be neutral\n";
        passed = false;
    }
    constexpr std::array reactions{
        ImpactStyle::Steam, ImpactStyle::FannedFire, ImpactStyle::Plasma, ImpactStyle::MoltenClods,
        ImpactStyle::MistVortex, ImpactStyle::ChargedWater, ImpactStyle::MudSpray,
        ImpactStyle::ThunderVortex, ImpactStyle::DustSpiral, ImpactStyle::GroundedSparks,
    };
    std::size_t pair = 0;
    for (std::size_t a = 0; a < std::size(elements); ++a) {
        if (Art::CombinationStyle(elements[a], elements[a]) != Art::StyleFor(elements[a]) ||
            Art::CombinationStyle(std::nullopt, elements[a]) != ImpactStyle::Clash) {
            std::cerr << "Unexpected same-element or Void visual at " << a << '\n';
            passed = false;
        }
        for (std::size_t b = a + 1; b < std::size(elements); ++b) {
            const auto expectedStyle = reactions[pair++];
            if (Art::CombinationStyle(elements[a], elements[b]) != expectedStyle ||
                Art::CombinationStyle(elements[b], elements[a]) != expectedStyle) {
                std::cerr << "Unexpected reaction in one or both orders of pair " << a << ", " << b << '\n';
                passed = false;
            }
        }
    }
    return passed ? 0 : 1;
}
