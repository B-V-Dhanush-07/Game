# BUILD_GUIDE.md: from zero to a working game (C++, your own engine)

**Game: Shadow World.** Written for someone who knows C++ and basic Linux but has never made a game. Read it top to bottom once, then follow the phases in order. Rules and numbers live in `GAME_LOGIC.md`; this file is only about **how to build it**.

**Revision note.** Updated for the current story: the hero is **Ahan**, a royal knight; his weapons are the **chakram** and **katar**; elemental power comes from five jewels (Tattva Mani); there are cutscenes, boss fights and story flags. The engine decisions are unchanged. New work is marked **[STORY]** and mostly lives in two new phases: **7b (story layer)** and **7c (bosses)**.

**The one rule:** never start a phase until the previous phase's **Done when** line is true. Commit to git at the end of every step.

---

## 0. Decisions already made for you

| Question | Decision | Why |
|---|---|---|
| Language | C++20 | You know C++ |
| Window, input, audio device, images | **SDL3** + **SDL3_image** | Small, stable, handles every OS |
| Rendering | **SDL3's built-in 2D renderer** (`SDL_Renderer`) | Teaches game logic first. Move to raw OpenGL only after the game works |
| Audio | **miniaudio** (one header file) | Simple, no dependencies |
| Data files | **nlohmann/json** | Levels, enemies and balance live in JSON, not code |
| Build system | **CMake**, libraries pulled with `FetchContent` | One command builds everything |
| Architecture | Plain structs and `std::vector`. **No ECS, no scripting language, no editor** | You will feel what is missing and learn why engines have it |
| Physics | **Your own** AABB tile collision | A platformer needs very little |
| Resolution | Logical 1280x720, tile = 64 px | Never change it later |
| Art, voices, music | AI-generated (you already have sample scenes) | See phase 9 |
| Story, dialogue, cutscenes **[STORY]** | JSON-driven dialogue and cutscene scripts played by a tiny state machine. No scripting language | Phase 7b |
| Bosses **[STORY]** | Plain C++ state machines, one class per boss, numbers in JSON | Phase 7c |

"Write my own engine" in practice means: you write the **loop, renderer wrapper, input, camera, collision, entities, projectiles, audio and data loading** (about 4,000-8,000 lines). You do not write the OS window code or the PNG decoder. That is the right level for a first game.

**Trap to avoid:** engine work feels like progress while no game exists. Every engine feature must be demanded by something in the game. If you cannot name which level or enemy needs it, do not build it yet.

---

## 1. Concepts you need first (read before coding, about 3 hours)

1. **The game loop.** Every frame: read input -> update the world -> draw the world. Repeat 60 times a second.
2. **Fixed timestep.** Update the world at a fixed 60 Hz (`dt = 1/60`). Draw as often as the screen allows. This makes physics identical on every computer. Read Glenn Fiedler's "Fix Your Timestep".
3. **Delta time.** Movement = velocity x dt. Never "move 5 pixels per frame".
4. **Coordinates.** Origin top-left, x to the right, y **down**. Gravity is a positive y acceleration.
5. **AABB collision.** An Axis-Aligned Bounding Box is a rectangle (x, y, w, h). Two boxes overlap if all four checks pass. You will resolve collisions one axis at a time.
6. **Sprites and sprite sheets.** An image drawn at a position. A sheet is one image holding many animation frames; you draw one cut-out rectangle (`src`) at a time.
7. **State machines.** An enemy or the player is in exactly one state (Idle, Run, Jump, Hurt, Dead) and transitions on events. Most game logic is this.
8. **Data-driven design.** Numbers (damage, speeds, hearts) go in JSON. You tweak the game without recompiling.
9. **Story flags and cutscene scripts. [STORY]** A flag is a named boolean ("jewel_fire"). A cutscene is a list of steps (show a still, play a line, wait, set a flag) stored in JSON. Both are tiny and make a story game very easy to change.

Free reading: *Game Programming Patterns* (Game Loop, Update Method, State chapters) and Lazy Foo's SDL tutorials (SDL2, but the ideas carry over).

---

## 2. Set up your machine (30 minutes)

```bash
sudo apt install build-essential cmake git ninja-build gdb valgrind
git config --global user.name  "Your Name"
git config --global user.email "you@example.com"
```

(Use your distro's equivalent if not Debian/Ubuntu. On Linux you may also need `libx11-dev libxext-dev libwayland-dev libasound2-dev libpulse-dev libgl1-mesa-dev` for SDL3 to build; CMake will tell you what is missing.)

Editor: VS Code with the C/C++ and CMake Tools extensions, or CLion.

---

## 3. Project layout

```
chhaya-veer/
├── CMakeLists.txt
├── GAME_LOGIC.md
├── BUILD_GUIDE.md
├── TODO.md                  # the next 3 tasks only
├── engine/                  # reusable code, knows nothing about Ahan
│   ├── Core/                #   App, Timer, Input
│   ├── Render/              #   Renderer, Texture, Camera, Animation
│   ├── Audio/               #   Audio
│   ├── Physics/             #   AABB, TileCollision
│   └── Util/                #   Json, Log, Math
├── game/                    # everything specific to this game
│   ├── Elements.h/.cpp      #   Element enum (+Void) + TABLE + resolve()
│   ├── Player.h/.cpp        #   Ahan: chakram, katar, jewel belt
│   ├── Enemy.h/.cpp         #   Rikta raiders
│   ├── Projectile.h/.cpp
│   ├── Level.h/.cpp
│   ├── Hud.h/.cpp           #   hearts, element wheel, mud drops, jewel belt
│   ├── Story/               #   [STORY] Flags, Dialogue, Cutscene, Interact
│   ├── Boss/                #   [STORY] Warden, Kaalaketu, VayunDuel, VayunFinal
│   └── main.cpp
├── assets/
│   ├── data/                #   balance.json, enemies.json, bosses.json, jewels.json
│   │   ├── levels/          #     level01.json ... level10.json
│   │   └── story/           #     flags.json, dialogue_*.json, cutscene_*.json
│   ├── gfx/                 #   backgrounds, tiles, characters, vfx, jewels, idols, stills
│   └── audio/
└── tests/
    ├── test_elements.cpp
    └── test_story.cpp       #   [STORY] flags, spoiler gating, boss non-lethality
```

**Keep `engine/` and `game/` separate from day one.** The Karna game later will reuse `engine/`.

---

## 4. Phase 0: it builds (day 1-2)

### 4.1 `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.24)
project(ChhayaVeer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

# IMPORTANT: pin to real release tags. Check https://github.com/libsdl-org/SDL/releases
# and https://github.com/libsdl-org/SDL_image/releases and use the newest 3.2.x tag.
FetchContent_Declare(SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.2.0)            # replace with the newest release-3.2.x
FetchContent_Declare(SDL3_image
  GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
  GIT_TAG release-3.2.0)            # replace with the newest release-3.2.x
FetchContent_Declare(json
  URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)

set(SDLIMAGE_VENDORED ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL3 SDL3_image json)

file(GLOB_RECURSE ENGINE_SRC engine/*.cpp)
file(GLOB_RECURSE GAME_SRC   game/*.cpp)
list(REMOVE_ITEM GAME_SRC ${CMAKE_SOURCE_DIR}/game/main.cpp)

add_library(engine STATIC ${ENGINE_SRC})
target_include_directories(engine PUBLIC engine)
target_link_libraries(engine PUBLIC SDL3::SDL3 SDL3_image::SDL3_image nlohmann_json::nlohmann_json)

add_library(gamelib STATIC ${GAME_SRC})
target_include_directories(gamelib PUBLIC game)
target_link_libraries(gamelib PUBLIC engine)

add_executable(chhayaveer game/main.cpp)
target_link_libraries(chhayaveer PRIVATE gamelib)

# Debug builds: catch memory bugs automatically
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  target_compile_options(gamelib PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra)
  target_link_options(gamelib PUBLIC -fsanitize=address,undefined)
endif()

enable_testing()
add_executable(test_elements tests/test_elements.cpp)
target_link_libraries(test_elements PRIVATE gamelib)
add_test(NAME elements COMMAND test_elements)

# [STORY] added in phase 7b
# add_executable(test_story tests/test_story.cpp)
# target_link_libraries(test_story PRIVATE gamelib)
# add_test(NAME story COMMAND test_story)
```

Build commands:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/chhayaveer
ctest --test-dir build --output-on-failure
```

(The first build downloads and compiles SDL, which takes several minutes. Later builds are fast. If a tag in the file does not exist, open the releases page above and copy a real one.)

### 4.2 `game/main.cpp`: window and loop

```cpp
#include <SDL3/SDL.h>
#include <cstdio>

int main() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window*   window   = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Shadow World", 1280, 720,
                                     SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        std::printf("Window failed: %s\n", SDL_GetError());
        return 1;
    }
    // Draw in a fixed 1280x720 space; SDL scales and letterboxes it.
    SDL_SetRenderLogicalPresentation(renderer, 1280, 720, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    const double dt = 1.0 / 60.0;               // fixed update step
    double accumulator = 0.0;
    Uint64 last = SDL_GetPerformanceCounter();
    const double freq = (double)SDL_GetPerformanceFrequency();

    bool running = true;
    while (running) {
        Uint64 now = SDL_GetPerformanceCounter();
        double frame = (now - last) / freq;
        last = now;
        if (frame > 0.25) frame = 0.25;          // avoid a "spiral of death" after a pause
        accumulator += frame;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) running = false;
            if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE) running = false;
        }

        while (accumulator >= dt) {              // update 60 times per second
            // update(dt);  (nothing yet)
            accumulator -= dt;
        }

        SDL_SetRenderDrawColor(renderer, 20, 40, 55, 255);
        SDL_RenderClear(renderer);
        // draw(renderer);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
```

*SDL3 note:* SDL3's API differs from the many SDL2 tutorials online (functions return `bool` on success, `SDL_FRect` floats are used for drawing, events are `SDL_EVENT_*`). When a tutorial snippet does not compile, check SDL's official "SDL2 to SDL3 migration guide".

**Done when:** a dark-blue window opens, Esc and the close button quit it, no sanitizer errors.

---

## 5. Phase 1: moving a box (week 1)

Goal: understand the loop with the simplest possible object.

1. Add `engine/Core/Input.h/.cpp`: wraps `SDL_GetKeyboardState(nullptr)` and gives `bool held(Key)` and `bool pressed(Key)` (true only on the frame the key goes down).
2. Create a `Player` struct (this will become Ahan): `float x, y, vx, vy; float w = 64, h = 128;`.
3. In `update(dt)`: left/right sets `vx = +-speed`; add gravity `vy += 2400 * dt`; `x += vx * dt; y += vy * dt`; stop at a floor at y = 600.
4. Draw it with `SDL_RenderFillRect` and an `SDL_FRect`.
5. Jump: set `vy = -900` when `pressed(Space)` and on the floor.

Suggested numbers: run speed 420 px/s, gravity 2400 px/s², jump 900 px/s. Tune by feel.

**Done when:** the box runs, jumps and falls identically if you change the window size or a slow computer's frame rate.

---

## 6. Phase 2: sprites and the camera (week 2)

1. `engine/Render/Texture`: load with `IMG_LoadTexture(renderer, path)`; draw with `SDL_RenderTexture(renderer, tex, &src, &dst)`.
2. `engine/Render/Animation`: a list of frames (src rectangles) and a frames-per-second; `update(dt)` advances the frame; `currentRect()`.
3. `engine/Render/Camera`: `float x, y`. Everything is drawn at `worldPos - camera`. The camera eases toward the player: `cam.x += (target - cam.x) * min(1, 8 * dt)`. Clamp to level bounds.
4. **Parallax:** draw 3-4 background layers; each moves at a fraction of the camera speed (far = 0.1, mid = 0.4, near = 0.8).
5. Use a throwaway placeholder sprite (any PNG).
6. **Debug view:** key F1 toggles drawing all hitboxes and the FPS. You will use this constantly.

**Done when:** a character sprite animates, the camera follows, and 3 background layers scroll at different speeds.

---

## 7. Phase 3: tiles and platforming (weeks 3-4)

This is the first hard phase. Take your time.

### 7.1 Tile map
- Level = grid of ints (0 empty, 1 solid, 2 one-way platform, 3 spike, 4 pit...). Load from JSON.
- Tile = 64 px. Draw only tiles visible in the camera.
- Solid tiles are drawn as your generated black snow-capped platform pieces (phase 9); use colored squares until then.

### 7.2 Collision (one axis at a time)
```cpp
// move X, then fix X collisions; then move Y, then fix Y collisions
x += vx * dt;
resolveX();      // if overlapping a solid tile: push out horizontally, vx = 0
y += vy * dt;
onGround = false;
resolveY();      // if moving down and hit: snap to the top, vy = 0, onGround = true
                 // if moving up and hit: snap below, vy = 0
```
Resolving each axis separately removes almost every "stuck in the wall" bug.

### 7.3 Good platformer feel
- **Coyote time:** you may jump for 0.1 s after leaving a ledge.
- **Jump buffer:** a jump pressed 0.1 s before landing still fires.
- **Variable jump:** if the button is released while rising, cut `vy` by half.

### 7.4 Hazards
Spikes, pits and (later) lava are tile types: touching one triggers `player.die()`.

**Done when:** you can run and jump across a hand-made test level with gaps, stairs, a ceiling and spikes, and never clip through anything.

---

## 8. Phase 4: elements and projectiles (week 5), the heart of your game

### 8.1 The rule table
Create `game/Elements.h`: copy the enums and the `TABLE` from `GAME_LOGIC.md` section 6.2. **[STORY]** Add `Void` as a separate flag on attacks (not as a sixth row in the table): `resolve()` returns `Neutral` for any contest that involves a Void attack (`GAME_LOGIC.md` 5.4).

```cpp
Outcome resolve(Element enemy, Element player) { return TABLE[(int)enemy][(int)player]; }
```

### 8.2 Test it before using it
`tests/test_elements.cpp` checks all 25 cells against the matrix, plus the five-contest effects (sections 6.4 and 6.6). Run it with `ctest`. **Do not move on until it is green.** This single test file will save you days.

### 8.3 Projectiles
```cpp
struct Projectile {
    Vec2 pos, vel;
    Element element;
    enum class Owner { Player, Enemy } owner;
    ProjectileKind kind;   // Chakram, Arrow, Bhala (spear), Slash, Sphere, Void
    bool alive = true;
};
std::vector<Projectile> projectiles;   // update, test collisions, erase dead ones
```

Each frame:
1. Move every projectile.
2. For each (player-owned x enemy-owned) pair that overlaps: call the **contest 1** logic from `GAME_LOGIC.md` 6.4.
3. Player chakram vs enemy body: contest 2. Enemy projectile vs player body: apply the damage table (section 4.1).
4. Remove projectiles that are dead or off-screen.

### 8.4 Player input for elements
Keys 1-5 select; the HUD shows the active element. Throw the chakram with a key (J); the katar is K. The chakram spawns with the selected element, flat or angled up and down.

### 8.5 Placeholder visuals
Colored circles (element colors from `GAME_LOGIC.md` section 2; Electric is golden yellow now) with a short trail. No art needed yet.

**Done when:** a stationary test dummy shoots each element at you and you can verify **all 25 matrix cells** by playing, with the debug overlay printing the outcome code on every collision.

---

## 9. Phase 5: health, status effects and checkpoints (week 6)

1. `Health { int hearts = 5; int hp = 100; }` with `takeDamage(n)`, `loseHeart()` and `isDead()`.
2. Statuses (`Pushback`, `Stuck`, `Invulnerable`) as small timers on the player (see section 4.3 of `GAME_LOGIC.md`). While `Stuck`, ignore movement input but still allow element select and chakram.
3. Hit feedback: flash the player white for 0.1 s, hit-stop of 0.05 s, small screen shake.
4. Checkpoints: a struct with a position. On losing a heart, move the player there and reset the **enemies of that segment**.
5. HUD: five hearts (partial fill for the current heart), selected element, three mud drops, and the **jewel belt [STORY]**: five empty sockets along the bottom edge that fill (with the jewel sprite) as flags `jewel_*` become true.
6. Level fail screen when all hearts are gone.

**Done when:** each damage type works exactly as in the damage table, lethal events cost a whole heart, and respawning is smooth.

---

## 10. Phase 6: first enemy and the AI state machine (weeks 6-7)

Start with the **Fire Archer**, nothing else. In the story it is a **Rikta** raider (ragged grey wraps, jewel shard in the mask); in the gray-box it is a black rectangle with a red glow.

```cpp
enum class AIState { Patrol, Detect, Telegraph, Attack, Cooldown, Hurt, Dead };
```

Per frame, per enemy:
- **Patrol:** walk between two points.
- **Detect:** player within range and line of sight -> go to Telegraph.
- **Telegraph:** stand still 0.4-0.6 s while the mask glows brighter (this is the most important part of fair gameplay).
- **Attack:** spawn the projectile with the enemy's element.
- **Cooldown:** wait, then back to Detect or Patrol.
- **Hurt/Dead:** play a short animation, then remove.

Put every number in `assets/data/enemies.json`:

```json
{
  "fire_archer": {
    "class": "bow", "element": "fire", "hp": 100,
    "detectTiles": 14, "telegraphSec": 0.5, "cooldownSec": 1.8,
    "projectileSpeedTiles": 14
  }
}
```

**Playtest this phase with a friend. If the single archer fight is not fun, fix the rules now, before building anything else.**

**Done when:** you can win the fight three ways: counter the arrow, dodge it, and trade (same element).

---

## 11. Phase 7: remaining enemies and the katar (weeks 7-9)

Add in this order, finishing each one completely before the next:

1. **Swordsman** (melee, telegraph, strike, blade clash rules from contest 3). Story name: Rikta Swordsman (talwar).
2. **Player katar:** the button is enabled only when an enemy is inside 1.5 tiles; element infusion; contest 3-5 rules; a 0.5-tile lunge.
3. **Bhala thrower / wind slasher** (just new projectile shapes and speeds).
4. **Sphere caster** (hold, slam or lob, splash radius 1.5 tiles).
5. **Agni-ghat bomber** (run, fuse, explosion radius 2.5 tiles; harmless if killed with a counter at range).
6. **Mud rules:** 3 charges, recharge, stuck.
7. Later: Dhal shield bearer, Chakra-Mukhya (the shifting-element elite), mud ambusher, Urumi whip-blade.

For each enemy: add its entry to `enemies.json`, write its test cases (section 13 of `GAME_LOGIC.md`), and add it to a test room.

**Done when:** every row in the roster table of `GAME_LOGIC.md` section 5.2 for levels 1-4 works.

---

## 11b. Phase 7b: the story layer [STORY] (weeks 9-10)

The story needs five small systems. None is large. Build them in this order and test each on a throwaway level.

### 11b.1 Story flags
```cpp
struct Flags {
    std::unordered_map<std::string, bool> v;
    bool get(const std::string& k) const;
    void set(const std::string& k, bool b = true);
    void save(const char* path);   // JSON file
    void load(const char* path);
};
```
The flag names live in `assets/data/story/flags.json` (see `GAME_LOGIC.md` section 0.4 and 12). The HUD jewel belt reads `jewel_fire` ... `jewel_mud`.

### 11b.2 Dialogue box
A black strip at the bottom with the speaker name and one line. Lines come from JSON:
```json
{ "id": "l1_raider", "lines": [
  { "who": "Raider", "text": "It was not the cold. It was the Parishad.", "ms": 3000 },
  { "who": "Ahan",   "text": "That is not relevant.",                  "ms": 1600 } ] }
```
Rule for Ahan: **very short lines, no exclamation marks, no emotion words** until the level 6 cottage scene.

### 11b.3 Cutscenes
A cutscene is an array of steps played by a small state machine:
```json
{ "id": "l9_reveal", "steps": [
  { "t": "still", "img": "stills/fortress_hall.png", "pan": [0, 0, 0.1, 0] },
  { "t": "line",  "dialogue": "l9_vayun_1" },
  { "t": "wait",  "ms": 800 },
  { "t": "setFlag", "flag": "truth_known" },
  { "t": "still", "img": "stills/memory_mrinalini.png" },
  { "t": "shake", "ms": 600 },
  { "t": "setFlag", "flag": "identity_known" } ] }
```
Step types you need: `still`, `line`, `wait`, `shake`, `fade`, `setFlag`, `playSound`, `loadLevel`, `showText` (for "TO BE CONTINUED."). Stills with a slow pan/zoom are enough: you do **not** need character animation for cutscenes, and you do not need a video player.

The cutscenes the game needs are listed in `GAME_LOGIC.md` section 9 (Varma's briefing, the level 2 pond scene, the facility tag, the lighthouse cottage, the level 7 lamp, the level 8 duel dialogue, the level 9 revelation, the final surrender, the final chamber).

### 11b.4 Interact prompts
A world object with a radius and a prompt: "Hold to take" (the jewel on an idol), "Listen" (the conch), "Light a lamp" (level 7), "Inspect" (the tag). Holding fills a small ring over 1.5 s. On completion it sets a flag and starts a cutscene. The final **Offer** prompt (hold 2.0 s, no cancel) is the same system.

### 11b.5 Spoiler gating
All text that depends on a reveal checks a flag (`GAME_LOGIC.md` section 0.2). Write one helper, `Text::allowed(id)`, that returns false when a text is tagged `"needs": "truth_known"` and the flag is not set. The hint system, loading tips and codex use it.

### 11b.6 Tests
Create `tests/test_story.cpp` and enable it in CMake. It checks: flags save and load; the belt fills in order; a text with `needs` is blocked until its flag is set; every cutscene step type is known; no cutscene file references a missing image.

**Done when:** you can play a gray-box level 1 start to end with the Varma briefing, an Order card, the fire jewel pickup (hold to take), a filled first belt socket, and a saved flag after you quit and reload.

---

## 11c. Phase 7c: bosses [STORY] (weeks 10-12, then each boss when its level is built)

Four bosses (`GAME_LOGIC.md` 5.4 and 9.1-9.3, level 10). Build one reusable shell first, then each boss as a state machine.

### 11c.1 The boss shell
```cpp
struct Boss {
    int bars = 3, hpPerBar = 100, hp = 300;
    std::vector<Phase> phases;      // each phase has attacks, element, entry scene
    virtual void update(double dt) = 0;
    virtual void draw() = 0;
    bool defeated() const { return hp <= 0; }   // never "killed": see 11c.4
};
```
Reuse the enemy pieces: telegraph timers, projectiles, contest rules. A boss attack is an existing class (sword, bow, sphere) with different numbers, plus a few boss-only mechanics.

### 11c.2 Order of work
1. **Drowned Warden (level 5):** sinking pier arena (a tile that gets lower on a timer), three chains that open damage windows, the Electric self-arc rule in the wet arena.
2. **Kaalaketu (level 7):** the **Void** attack flag (always Neutral), bells that stun on any chakram hit, shade hands (ground telegraph then rise), a summon.
3. **Vayun, scripted duel (level 8):** no HP bar; a counter-window counter that ends the fight at 3; three lines of in-fight dialogue; the belt flashes on every clash.
4. **Vayun, final (level 10):** six phases. Build phase 1 (pata only) completely before phase 2. The **Pancha-Pata** is a sword attack whose element advances by one each swing; its telegraph color tells the player which counter to use.

### 11c.3 Boss data
Put all boss numbers in `assets/data/bosses.json` (the block in `GAME_LOGIC.md` section 12). Each phase lists its element, attack list and checkpoint.

### 11c.4 Non-lethal rule
Every boss death goes to a **cutscene**, never to a removal. The Warden becomes Arinjay, Kaalaketu becomes the priest, Vayun kneels. Add a test: `defeated()` always triggers a scripted outcome and no boss has a "kill" input. In the final fight, the ending has **no input at all**.

### 11c.5 Done when
Each boss can be beaten three ways (the intended counter, a trade, a dodge-heavy run). Playtest each with a friend before moving on, exactly like the first archer fight in phase 6.

---

## 12. Phase 8: your first real level (weeks 9-10)

Build **Level 1** (frozen forest) completely as the template for all others.

### 12.1 Level file (`assets/data/levels/level01.json`)
```json
{
  "name": "Frozen Forest",
  "tileSize": 64,
  "width": 220, "height": 14,
  "tiles": "ascii-or-array-of-rows...",
  "background": ["bg_far.png", "bg_mid.png", "bg_near.png"],
  "fog": 0.25,
  "checkpoints": [{"x": 2, "y": 9}, {"x": 80, "y": 7}, {"x": 150, "y": 5}],
  "finish": {"x": 215, "y": 5},
  "orderCard": "The jewel of Agni has been taken from Himdahan. Follow the raiders. Recover it.",
  "introCutscene": "l1_varma_briefing",
  "endEvent": { "interact": "take_jewel_fire", "sets": "jewel_fire", "cutscene": "l1_fire_shrine" },
  "enemies": [
    {"type": "fire_swordsman", "x": 40, "y": 9},   // a Rikta raider
    {"type": "fire_archer",    "x": 98, "y": 6}
  ]
}
```

### 12.2 Making level data easy
- Write levels as ASCII rows in a text file (`#` solid, `^` spike, `P` player, `E` enemy...). Parse it into the tile array. You can design a level in a text editor in minutes.
- Build the levels **in the order of the difficulty table** in `GAME_LOGIC.md`.

### 12.3 Flow screens
Main menu, pause, level complete, game over and level select. Keep them plain; they are small state-machine screens (`Menu`, `Playing`, `Paused`, `GameOver`).

**Done when:** a friend who has never seen the game plays Level 1 from start to finish without asking you anything.

---


**[STORY] Level 1 must include** the Varma briefing cutscene, the Order card, a Parishad watchtower in the far background, the ice-cave shrine of Agni at the end, the hold-to-take jewel interaction, and the first jewel-belt socket filling. That small sequence is the template for levels 2-4.

---

## 13. Phase 9: art, effects, audio (weeks 10-12)

Only after the gray-box level is fun.

### 13.1 Asset list for level 1 (write it before generating anything)
- 3 background layers (far / mid / near) + foreground trunks. [STORY] Add a far-background Parishad watchtower with a saffron flag.
- Platform tile set: snow-capped black rock (top, middle, corners, hanging icicles), one-way platform, spikes, wooden bridge.
- Player (Ahan): idle, run, jump, fall, throw chakram, katar strike, hurt, death. **Early concept [STORY]:** indigo-black wrapped clothes, crimson scarf, dark mask over the lower face, silver crescent on the headband, bronze arm-guards, amber eyes, a katar on each wrist, three chakram on the belt, a five-socket jewel belt. Confirm the revised design before producing sprites, then keep it consistent across frames.
- Enemy bodies (Rikta): idle, walk, telegraph, attack, hit, death. Ragged grey wraps, burned palms. **One black body set, five mask glows** (tint the mask area in code or an additive overlay). The glow is a small **jewel shard** set in the mask.
- Projectiles for all 5 elements; impact effects for Counter, Same, Neutral, Backfire.
- UI: hearts, 5 element icons, mud drops, buttons, **the jewel belt** (five sockets and five jewel sprites).
- [STORY] Jewels: five faceted jewels in gold settings, each with its element pattern (flame, wave, swirl, lightning, stone). Colors: red-orange, deep blue, pale green and silver, golden yellow, earthy brown.
- [STORY] Idols: five seated stone gods on lotus pedestals (Agni, Varun, Vayu, Indra, Prithvi) with an empty brow socket and a filled variant.
- [STORY] Boss sprites and sheets: the Drowned Warden (armour, chains, anchor), Kaalaketu (ram skull, bells, violet ghost-fire scythe), Vayun (silver hair, scar, black and violet armour, pata).
- [STORY] Cutscene stills (one image each, no animation): Varma's address, the Venuvan dry pond, the facility, the conch, Arinjay and Meera, the lamp, the revelation hall, Mrinalini's memory, the hybrid shadow, the surrender, the final chamber.
- [STORY] Architecture direction: original dark fantasy. Define the silhouette and materials for each area before producing final assets.

### 13.2 How to use your AI images
- Generate backgrounds and platforms **separately from characters**, on a flat background, and keep the best of several tries.
- Remove the background (GIMP, Krita, or a background-remover) and export PNG with transparency.
- Split the background into 3-4 layers by generating them separately or cutting in Krita.
- For character animation: generate 4-6 pose frames per action with a reference image, clean them up, align the feet to the same baseline, and pack them into a sprite sheet.
- Hand-clean the silhouettes: crisp edges matter more than detail.
- **Realistic effects (fire, water, lightning, wind, mud):** generate them on a **pure black background** and draw with additive blending (`SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_ADD)`); the black disappears. Spawn, scale, rotate and fade them as particles.
- Mask glow: a soft additive circle around the mask in the element color, pulsing during the telegraph.
- Fog: a semi-transparent gradient sprite drifting slowly in front of the far layers.

### 13.3 Audio
- Add `miniaudio.h` to `engine/Audio/` (single header from miniaud.io).
- Channels: SFX, music, ambience, each with its own volume.
- Sounds needed: jump, land, throw, five element hits, hurt, death, checkpoint, katar swing and clash, explosion, UI click, plus telegraph cues for each element.
- Export WAV for effects and OGG for music. Normalize the volume.

### 13.4 Legal check before release
- Read the license terms of each AI tool for commercial use.
- Keep your prompts and generated source files.
- Steam requires disclosure of AI-generated content.
- Do not copy another game's characters, levels or UI. Use the Arashi screenshots only as a style reference.

**Done when:** no placeholder rectangle remains in Level 1.

---

## 14. Phase 10: polish and ship level 1 (weeks 12-13)

1. Playtest with 3-5 people. Watch silently. Write down where they die, where they get confused, where they stop having fun.
2. Fix the top three issues. Rebalance in JSON.
3. Optimization check: 60 FPS in a Release build (`-DCMAKE_BUILD_TYPE=Release`).
4. Package: copy `assets/` next to the executable and build a Release zip. **Run it on a second machine.**

**Milestone 1 reached: you have a shippable vertical slice.**

---

## 15. After Level 1: the production loop

For each remaining level (2-9):
1. Read its section in `GAME_LOGIC.md`.
2. Add its new enemy types and test them in a test room.
3. Gray-box the 3 segments with ASCII maps. **[STORY]** Add the Order card, the end event (jewel, boss or scene) and any cutscene named in `GAME_LOGIC.md` section 9.
4. Playtest. Then drop in its art, VFX and music.
5. Ship the build.

Levels 5, 7 and 8 contain bosses or the scripted duel (phase 7c). Level 6 contains a no-combat cottage scene, so build its cutscene and interact prompts early.

Level 10 (boss) is last. The special weapon is already decided in the story: the **Pancha-Pata** (`GAME_LOGIC.md` section 9, Level 10). Build the final fight phase by phase, then the collapse run, then the surrender prompt, then the final cutscene and the "TO BE CONTINUED." card.

---

## 16. Timeline (10-15 hours a week)

| Phase | What | Time |
|---|---|---|
| 0 | Builds, window and loop | 2 days |
| 1 | Moving box | 1 week |
| 2 | Sprites, camera, parallax | 1 week |
| 3 | Tiles and platforming | 2 weeks |
| 4 | Elements and projectiles | 1 week |
| 5 | Health, status, checkpoints | 1 week |
| 6 | First enemy | 1-2 weeks |
| 7 | Remaining enemies, katar | 2-3 weeks |
| 7b | Story layer: flags, dialogue, cutscenes, prompts | 1-2 weeks |
| 7c | Boss shell and the Warden | 1-2 weeks |
| 8 | Level 1 complete | 1-2 weeks |
| 9 | Art, VFX, audio | 2-3 weeks |
| 10 | Polish | 1-2 weeks |
| | **Playable level 1** | **about 14-18 weeks** |
| | Levels 2-9 | about 2-3 weeks each (levels 5, 7, 8 add 1-2 weeks for their boss) |
| | Final boss, collapse run, ending | 3-4 weeks |

If you only complete Phase 6, you already have a real working model.

---

## 17. Habits that save you

- **Commit at every working state.** If something breaks, `git diff` shows why.
- **`TODO.md` holds the next 3 tasks only.** Not 50.
- **Draw your debug info:** hitboxes, AI state names, outcome codes, FPS. Toggle with F1.
- **Fix a bug as soon as you see it.** Bugs compound.
- **Make it smaller, not cleverer** when something feels hard.
- **Never skip the test file** for the element table. **[STORY]** Add `test_story.cpp` the day the story layer exists.
- **Use the sanitizers in Debug.** They catch crashes before players do.
- **Stop at 8 weeks without a playable Phase 4?** Cut features, do not extend the deadline.

---

## 18. Common problems (and fixes)

| Symptom | Likely cause |
|---|---|
| Character jitters | Rendering at a non-integer position, or mixing variable and fixed time steps |
| Character falls through the floor | Missing per-axis collision resolution, or dt too large (clamp it) |
| Sticks to walls | Resolving both axes at once |
| Everything runs faster on another PC | Moving per frame instead of per second |
| Black rectangle behind a sprite | The PNG has no alpha channel |
| Effects look dirty | Using normal blending for glow effects; use additive |
| SDL tutorial code does not compile | It is SDL2 code; check the SDL3 migration guide |
| Projectile "tunnels" through a thin enemy | Fast projectile skipping the hitbox; move in sub-steps or use a swept test |

---

## 19. When you are ready for more (after the game works)

- Replace `SDL_Renderer` with OpenGL and GLSL for fog, glow and color grading (LearnOpenGL.com).
- Add a simple particle system class for the effects.
- Add an in-game level editor or use Tiled (`.tmj` JSON).
- Consider reusing `engine/` for KARNA, your story game. Multiplayer comes last.

First step right now: **install the tools (section 2), create the folders (section 3), paste the `CMakeLists.txt` and `main.cpp` (section 4), and get the dark-blue window open.** When you hit an error, send me the full compiler output and I will help.

## Shadow World route pass

The campaign uses authored terrain profiles in `Game/Campaign/Chapter.cpp`.
Each 20-column section has a safe checkpoint and a distinct approach, obstacle,
and exit. Buildings sit behind the playable route. Collision is defined by the
terrain so a roof, ruin, or distant tower cannot obscure an invisible wall.

| Region | Route and landmark |
|---|---|
| Frozen Forest | Snow shelf, spike bed, broken ledge, watchtower |
| Rainy Bamboo Forest | Raised banks, burning bridge approach, shelters and hall |
| Desert Canyon | Sandstone steps, upper traverse over a broken floor, ruined spire |
| Volcanic Caves | Descending basin, fire vents, broken crossing, foundry |
| Haunted Swamp | Low boardwalk, fire patch and broken spans, pier and Warden arena |
| Stormy Sea Cliffs | Stone steps, broken deck and cliff crossing, lighthouse |
| Autumn Mountain Temple | Spiked approach, fire gate, hall and Bell-Priest courtyard |
| Storm Peaks | Raised shelves and wide gaps, relay towers and duel platform |
| Shadow Fortress | Spike gate, furnace corridor, five pillars and keep |
| The Last Tower | Open boss platform, then the broken escape spans above spikes |

Slopes follow terrain height transitions and support walking, sprinting,
and jumping onto the incline. Violet platforms on the in-game map are
building roofs, bridges, and viaducts. These routes let the player use a
roof or take the passage below where the terrain allows it.
