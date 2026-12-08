#pragma once

#include <SDL3/SDL.h>

#include "Engine/Input/Input.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Time/Time.hpp"
#include "Game/Campaign/Campaign.hpp"
#include "Game/Art/EffectSprites.hpp"
#include "Game/CombatTrial.hpp"
#include "Game/Levels/TileMap.hpp"
#include "Game/Menu/Menu.hpp"
#include "Game/Player/Player.hpp"

class Game {
public:
    Game() = default;
    ~Game();

    bool initialize(bool combatTrial = false, bool newGame = false);
    void run();

private:
    enum class Mode { Title, Playing, Paused };
    void processEvents();
    void handleInput();
    void apply(MenuAction action);
    void startTrial();
    void update(float dt);
    void render();
    void loadPreferences();
    void savePreferences() const;

    SDL_Window* window = nullptr;
    Renderer renderer;
    Input input;
    Time time;
    Player player;
    CombatTrial combat;
    Campaign campaign;
    Menu menu;
    MenuContext menuContext;
    TileMap level;
    Texture terrainMaterials;
    Art::EffectSprites effectSprites;
    Camera camera;
    std::optional<SDL_FPoint> hover;
    std::optional<SDL_FPoint> click;
    std::string preferencesPath;
    Mode mode = Mode::Title;
    bool trialMode = false;
    bool running = false;
    float menuClock = 0.0f;
};
