#include "Game.hpp"

#include <string_view>

int main(int argc, char** argv) {
    bool trial = false;
    bool newGame = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        trial |= argument == "--trial";
        newGame |= argument == "--new";
    }
    Game game;
    if (!game.initialize(trial, newGame)) return 1;
    game.run();
    return 0;
}
