#include "Game/Elements.hpp"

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

    bool passed = true;
    for (std::size_t enemy = 0; enemy < std::size(elements); ++enemy) {
        for (std::size_t player = 0; player < std::size(elements); ++player) {
            if (Code(ResolveElementContest(elements[enemy], elements[player])) != expected[enemy][player]) {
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
    return passed ? 0 : 1;
}
