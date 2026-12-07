# Chhaya Veer: The Five Elements — Code Progress Summary

_Paste this file at the start of a new chat so Claude can continue from here._

## Project

- 2D side-scrolling ninja action-platformer, C++20, SDL3 (+ SDL3_image), built with CMake/Ninja.
- Local folder: `~/Documents/Game`. CMake target is still named `ShadowKnight` (old name; can be renamed).
- Design docs live in `docs/` (`Game_logic.md`, `Build_guide.md`, two story PDFs). The Build Guide defines the phases; we follow it and avoid building engine features the game doesn't need yet.
- Story: protagonist Ahan (royal knight), antagonist Vayun, five elemental kingdoms, ten levels. Indian weapons replace shuriken (e.g. chakram, katar, bhala).

## Folder layout

```
Engine/
  Input/      Input.hpp/.cpp        keyboard state: IsKeyDown, IsKeyPressed
  Renderer/   Renderer.hpp/.cpp     SDL renderer wrapper
              Texture.hpp/.cpp      loads/owns an SDL_Texture (non-copyable)
              Animation.hpp/.cpp    sprite-sheet frame selection
              Camera.hpp            header-only camera (x, y, Follow)
  Time/       Time.hpp/.cpp         delta time
Game/
  Player/     Player.hpp/.cpp       player movement, jump, collision
  Level/      TileMap.hpp/.cpp      tile grid, solid check, rendering
include/Game.hpp
src/Game.cpp, src/main.cpp          game loop, test level
docs/
```

## What is done (in order)

1. **Base engine:** window, renderer, input, delta time, texture loading, animation class, a sprite moving on screen.
2. **Bug fixes:**
   - Shutdown order: `Player::Shutdown()` frees the texture before `Renderer::Shutdown()`.
   - `window == nullptr;` typo fixed to `window = nullptr;`.
   - `Texture` copy constructor/assignment deleted.
   - Window title changed to "Chhaya Veer: The Five Elements".
   - Delta time clamped to 0.25 s.
3. **Platformer physics:**
   - Logical resolution 1280x720, letterboxed (`Renderer::SetLogicalSize`).
   - Fixed 60 Hz update with an accumulator in `Game::run()`. Input is read once per frame (`Player::ReadInput`), physics runs in `Player::Update(dt, map)`.
   - Gravity, jump, **variable jump height** (release Space early to cut the jump), **coyote time** (0.1 s) and **jump buffer** (0.1 s).
4. **Tile map + collision + camera:**
   - `TileMap`: text-defined level, `#` = solid, `.` = empty, 64 px tiles. Out of bounds: left/right solid, top/bottom empty.
   - Per-axis AABB collision (`ResolveX`, then `ResolveY`) in `Player`. Landing sets `onGround`; hitting a ceiling bumps the head.
   - Falling far below the level calls `Respawn()` (back to the spawn point).
   - `Camera::Follow` eases toward the player and is clamped to the level. Drawing uses `world - camera`, rounded to whole pixels.
   - Test level (60x12 tiles) in `BuildTestLevel()` in `src/Game.cpp`: pit, 1-tile step, 2-tile step, floating platform, head-bump block, wall.
5. Verified: all files compile against SDL3 headers; a headless fuzz test of 200,000 random-input frames produced zero overlaps with solid tiles.

## Controls

A / D = move, Space = jump, Esc = quit.

## Tuning constants (in `Player.hpp`)

| Name | Value | Meaning |
|---|---|---|
| runSpeed | 420 | px/s horizontal |
| gravity | 2400 | px/s² |
| jumpSpeed | 900 | initial upward px/s (peak about 160 px) |
| coyoteTime | 0.1 | s of jump grace after leaving the ground |
| jumpBufferTime | 0.1 | s a Space press is remembered |

Player hitbox = the full sprite rect, 91 x 160 px. Spawn at (128, 300).

## How the loop works

```
every frame:    time.Update → processEvents (+input.Update) → player.ReadInput
60x per second: update(dt): player.Update(dt, level) → camera.Follow
every frame:    render: Clear → level.Render → player.Render → Present
```

## Known limitations / placeholders

- Player is a single-frame sprite: no Idle/Run/Jump animation states yet.
- Asset path `Assets/Player/Knight.png` is relative (run from project root; folder name case matters on Linux).
- The test level is hard-coded in `Game.cpp`; no file loader yet.
- No hazards, health, enemies, projectiles, audio, UI or story layer yet.
- Gravity/collision currently live inside `Player`. Plan: when the first enemy and projectile exist, extract into `Engine/Physics/` (a `Body` struct plus `Physics::Step`). Don't build it before then.
- A patch file failed to apply earlier (likely line endings or local edits), so changes are delivered as whole files.

## Planned next steps

1. Hazards and health: spike tiles (`^`), health with invulnerability frames and knockback, checkpoint tile, health bar drawn with rectangles.
2. Element table (`Elements.h`, the 5x5 matrix from `Game_logic.md` §6.2) plus a unit test, before any element gameplay.
3. First projectile (Indian weapon) and first enemy; then extract `Engine/Physics/`.
4. Idle/Run/Jump animations using the existing `Animation` class.
5. Optional: load levels from a `.txt` file.

## What to give Claude when you come back

- This file.
- Say which step you want next (or paste any compile error plus the file it points to).
- If you changed code since the last zip, upload the current `Src` folder as a zip.