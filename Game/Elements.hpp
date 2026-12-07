#pragma once

#include <cstddef>
#include <optional>

enum class Element { Fire, Water, Wind, Electric, Mud };
enum class Outcome { Counter, Same, Neutral, Backfire };

// A missing element on either attack means it uses Void.
constexpr Outcome ResolveElementContest(std::optional<Element> enemy,
                                        std::optional<Element> player) {
    if (!enemy || !player) {
        return Outcome::Neutral;
    }

    using enum Outcome;
    // Rows are enemy elements and columns are player elements.
    constexpr Outcome matchups[5][5] = {
        {Same,     Counter,  Counter, Neutral, Counter},
        {Counter,  Same,     Neutral, Counter, Counter},
        {Backfire, Neutral,  Same,    Counter, Counter},
        {Neutral,  Backfire, Neutral, Same,    Counter},
        {Counter,  Counter,  Counter, Counter, Same},
    };
    return matchups[static_cast<std::size_t>(*enemy)][static_cast<std::size_t>(*player)];
}
