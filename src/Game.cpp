#include "Game.hpp"
#include <iostream>
#include <string>
#include <vector>

namespace {
    constexpr float ViewW = 1280.0f;
    constexpr float ViewH = 720.0f;

    // '#' = solid, '.' = empty. One character = one 64 px tile.
    std::vector<std::string> BuildTestLevel() {
        return {
        "............................................................",
        "............................................................",
        "............................................................",
        "............................................................",
        "............................................................",
        "............................................................",
        ".............................................####...........",
        ".................................######.....................",
        "..............................##.......................##...",
        "........##....................##.......................##...",
        "####################...#####################################",
        "####################...#####################################",
        };
    }
}

Game::Game() : window(nullptr), running(false) {}

Game::~Game() {
    player.Shutdown(); //textures must dies before the renderer.
    renderer.Shutdown();

    if(window){
        SDL_DestroyWindow(window);
        window = nullptr;
    }

    SDL_Quit();
}

bool Game::initialize() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
        return false;
    }

    window = SDL_CreateWindow("Shadow Knight",1280,720,SDL_WINDOW_RESIZABLE);

    if (window == nullptr) {
        std::cerr << "Window creation failed: " << SDL_GetError() << '\n';
        SDL_Quit();
        return false;
    }

    if(!renderer.Initialize(window)){
        std::cerr << "Renderer creation failed: " << SDL_GetError() << '\n';

        SDL_DestroyWindow(window);
        window = nullptr;

        SDL_Quit();
        return false;
    }
    renderer.SetLogicalSize(1280,720);
    //Intialize player.
    if(!player.Initialize(renderer.GetSDLRenderer())){
        return false;
    }

    level.LoadFromStrings(BuildTestLevel());

    //snap the camera to the player at the start
    const SDL_FRect& p = player.GetRect();
    camera.Follow(p.x+p.w+0.5f,p.y+p.h*.5f,ViewW,ViewH,level.PixelWidth(),level.PixelHeight(),1.0f);
    
    running = true;
    return true;
}

void Game::run() {
    const float fixedDt = 1.0f/60.0f;
    float accumulator = 0.0f;

    while (running) {
        time.Update();
        processEvents();
        if(input.IsKeyPressed(SDLK_ESCAPE)){
            running = false;
        }
        player.ReadInput(input);

        accumulator += time.GetDeltaTime();
        while(accumulator >= fixedDt){
            update(fixedDt);
            accumulator -= fixedDt;
        }
        render();
    }
}

void Game::processEvents() {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            running = false;
        }
    }

    // Update the keyboard state after processing SDL events.
    input.Update();
}

void Game::update(float dt) {
    player.Update(dt,level);

    const SDL_FRect& p = player.GetRect();
    camera.Follow(p.x+p.w*0.5f,p.y+p.h*0.5f,ViewW,ViewH,level.PixelWidth(),level.PixelHeight(),dt);
}

void Game::render() {
    renderer.Clear();
    level.Render(renderer,camera,static_cast<int>(ViewW),static_cast<int>(ViewH));
    player.Render(renderer,camera);
    renderer.Present();
}