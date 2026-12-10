#include "Game.hpp"

#include <cstdio>
#include <exception>
#include <filesystem>
#include <string_view>

int main(int argc, char** argv) {
    bool trial = false;
    bool newGame = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        if (argument == "--help") {
            std::puts("ShadowWorld [--new | --trial]\nStarts the title menu by default.");
            return 0;
        }
        trial |= argument == "--trial";
        newGame |= argument == "--new";
    }
    // An installed game keeps Assets alongside its executable.
    std::error_code assetError;
    if (!std::filesystem::is_directory("Assets", assetError)) {
        if (const char* base = SDL_GetBasePath()) {
            const std::filesystem::path folder(base);
            if (std::filesystem::is_directory(folder / "Assets", assetError))
                std::filesystem::current_path(folder, assetError);
        }
    }
    try {
        Game game;
        if (!game.initialize(trial, newGame)) return 1;
        game.run();
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Shadow World: %s\n", error.what());
        return 1;
    }
}
