#pragma once

#include <SDL3/SDL.h>
#include "Engine/Input/Input.hpp"
#include "Engine/Time/Time.hpp"
#include "Game/Player/Player.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Game/Levels/TileMap.hpp"

class Game {
public:
    Game();
    ~Game();

    bool initialize();
    void run();

private:
    void processEvents();
    void update(float dt);
    void render();

    SDL_Window* window;
    Renderer renderer;
    
    Input input;
    Time time;
    Player player;
    TileMap level;
    Camera camera;

    bool running;
};