#include "Game.hpp"
#include <algorithm>
#include <fstream>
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

Game::~Game() {
    menu.Shutdown();
    terrainMaterials.Destroy();
    effectSprites.Shutdown();
    campaign.Shutdown();
    renderer.Shutdown();

    if(window){
        SDL_DestroyWindow(window);
        window = nullptr;
    }

    SDL_Quit();
}

bool Game::initialize(bool combatTrial, bool newGame) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
        return false;
    }

    window = SDL_CreateWindow("Shadow World",1280,720,SDL_WINDOW_RESIZABLE);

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
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) SDL_Log("Audio unavailable: %s", SDL_GetError());
    menu.Load(renderer);
    terrainMaterials.Load(renderer.GetSDLRenderer(), "Assets/Terrain/RegionMaterials.png");
    effectSprites.Load(renderer);
    campaign.SetEffectSprites(&effectSprites);
    campaign.LoadBackgrounds(renderer);
    campaign.StartCombatAudio();
    loadPreferences();

    if (combatTrial) startTrial();
    else if (newGame) apply(MenuAction::NewGame);
    else apply(MenuAction::ReturnToTitle);

    running = true;
    return true;
}

void Game::run() {
    constexpr float fixedDt = 1.0f / 60.0f;
    constexpr Uint64 frameBudget = 1'000'000'000 / 60;
    float accumulator = 0.0f;

    while (running) {
        const Uint64 frameStart = SDL_GetTicksNS();
        time.Update();
        processEvents();
        if (!running) break;
        handleInput();
        if (!running) break;

        accumulator += time.GetDeltaTime();
        while(accumulator >= fixedDt){
            update(fixedDt);
            accumulator -= fixedDt;
        }
        render();
        const Uint64 frameTime = SDL_GetTicksNS() - frameStart;
        if (frameTime < frameBudget) SDL_DelayNS(frameBudget - frameTime);
    }
}

void Game::processEvents() {
    SDL_Event event;
    hover.reset();
    click.reset();
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            running = false;
        } else if (event.type == SDL_EVENT_MOUSE_MOTION ||
                   (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT)) {
            const bool button = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
            const SDL_FPoint windowPoint = button ? SDL_FPoint{event.button.x, event.button.y}
                                                  : SDL_FPoint{event.motion.x, event.motion.y};
            SDL_FPoint logical{};
            if (SDL_RenderCoordinatesFromWindow(renderer.GetSDLRenderer(), windowPoint.x, windowPoint.y,
                                                &logical.x, &logical.y)) {
                if (button) click = logical;
                else hover = logical;
            }
        }
    }

    // Update the keyboard state after processing SDL events.
    input.Update();
}

void Game::handleInput() {
    if (mode == Mode::Playing) {
        if (input.IsKeyPressed(SDLK_ESCAPE)) {
            mode = Mode::Paused;
            menu.OpenPause();
            menuContext.training = trialMode;
        } else if (trialMode) {
            player.ReadInput(input);
            combat.ReadInput(input);
        } else {
            campaign.ReadInput(input, player);
        }
        return;
    }
    menuContext.musicVolume = campaign.MusicVolume();
    apply(menu.Handle(input, hover, click, menuContext));
}

void Game::startTrial() {
    trialMode = true;
    mode = Mode::Playing;
    campaign.StopMusic();
    camera = {};
    player.StartSection(true);
    combat = {};
    combat.SetEffectSprites(&effectSprites);
    level.LoadFromStrings(BuildTestLevel());
}

void Game::apply(MenuAction action) {
    switch (action) {
        case MenuAction::None: break;
        case MenuAction::Continue:
        case MenuAction::NewGame:
            trialMode = false;
            camera = {};
            campaign.Start(player, action == MenuAction::NewGame);
            mode = Mode::Playing;
            break;
        case MenuAction::Training: startTrial(); break;
        case MenuAction::Resume: mode = Mode::Playing; break;
        case MenuAction::VolumeDown:
        case MenuAction::VolumeUp: {
            const int delta = action == MenuAction::VolumeDown ? -10 : 10;
            campaign.SetMusicVolume(menuContext.musicVolume + delta);
            menuContext.musicVolume = campaign.MusicVolume();
            savePreferences();
            break;
        }
        case MenuAction::Fullscreen:
            if (SDL_SetWindowFullscreen(window, !menuContext.fullscreen)) {
                menuContext.fullscreen = !menuContext.fullscreen;
                savePreferences();
            }
            break;
        case MenuAction::ReturnToTitle:
            mode = Mode::Title;
            trialMode = false;
            menuContext.training = false;
            menuContext.savedChapter = campaign.SavedChapter();
            menu.OpenTitle();
            campaign.StartTitleMusic();
            break;
        case MenuAction::Quit: running = false; break;
    }
}

void Game::loadPreferences() {
    char* directory = SDL_GetPrefPath("ShadowWorld", "CampaignPlaytest");
    if (!directory) return;
    preferencesPath = std::string(directory) + "preferences.txt";
    SDL_free(directory);
    std::ifstream file(preferencesPath);
    int volume = 0;
    bool fullscreen = false;
    if (file >> volume >> fullscreen) {
        campaign.SetMusicVolume(volume);
        if (fullscreen && SDL_SetWindowFullscreen(window, true)) menuContext.fullscreen = true;
    }
}

void Game::savePreferences() const {
    if (preferencesPath.empty()) return;
    std::ofstream file(preferencesPath, std::ios::trunc);
    file << campaign.PreferredMusicVolume() << ' ' << menuContext.fullscreen << '\n';
}

void Game::update(float dt) {
    menuClock += dt;
    if (mode != Mode::Playing) {
        if (!trialMode) campaign.UpdateMusic();
        return;
    }
    if (trialMode) {
        player.Update(dt, level);
        combat.Update(dt, player, level);
    } else {
        campaign.Update(dt, player);
    }

    const auto& map = trialMode ? level : campaign.Map();
    const auto& p = player.GetRect();
    const float zoom = trialMode ? 1.0f : Campaign::WorldZoom;
    const float width = ViewW / zoom;
    const float height = ViewH / zoom;
    const bool authored = !trialMode && campaign.UsesFileLevel();
    const bool offscreen = p.x < camera.x - width * 0.3f || p.x > camera.x + width ||
                           (authored && (p.y + p.h < camera.y || p.y > camera.y + height));
    const float followDt = offscreen ? 1.0f : dt;
    const float ahead = std::clamp(player.HorizontalSpeed() * 0.12f, -98.0f, 98.0f);
    const float lookDown = authored && input.IsKeyDown(SDLK_S) ? 110.0f : 0.0f;
    camera.Follow(p.x + p.w * 0.5f + ahead, p.y + p.h * 0.5f + lookDown, width, height,
                  map.PixelWidth(), map.PixelHeight(), followDt);
}

void Game::render() {
    renderer.Clear();
    if (mode == Mode::Title) {
        campaign.RenderTitleBackdrop(renderer, menuClock);
        menu.Render(renderer, menuContext, menuClock);
        renderer.Present();
        return;
    }
    if (trialMode) {
        level.Render(renderer, camera, static_cast<int>(ViewW), static_cast<int>(ViewH),
                     -1, -1, 0, menuClock, &terrainMaterials);
        player.Render(renderer, camera);
        combat.Render(renderer, camera, player);
    } else {
        campaign.Render(renderer, camera, player, &terrainMaterials);
    }
    if (mode == Mode::Paused) menu.Render(renderer, menuContext, menuClock);
    renderer.Present();
}