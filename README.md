# Shadow World

A dark-fantasy 2D action-platformer in C++20 and SDL3. Follow Ahan across ten regions, recover the five elemental jewels, and confront Vayun at the tower.

## Build and play

Install CMake, a C++20 compiler, SDL3, and SDL3_image. The campaign generates its character animation, effects, terrain, and moving scenery in SDL.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/ShadowWorld
```

The title menu offers New Game, Continue, Combat Trial, Settings, and Controls.
Use the mouse or the arrow keys and Enter. Press Esc during play to pause.
Music volume and fullscreen preferences persist between launches.

The campaign saves after each completed chapter and resumes at the next chapter's opening.
Use `--new` to start directly in the Frozen Forest or `--trial` to open the combat test room directly.

| Key | Campaign action |
| --- | --- |
| A / F | Move and face left or right |
| Space | Jump |
| 1–5 | Select Fire, Water, Wind, Electric, or Mud |
| J | Throw an elemental shot |
| K | Strike or clash with the blade |
| Hold E | Interact with shrines, exits, and story objects |
| Enter | Advance story dialogue |
| Tab | Open or close the current level map |
| M | Toggle music |
| R | Restart the current chapter |
| Esc | Pause or go back |

In the combat test room, Tab changes the target's element and R resets the room.

## Level routes

Each region has three checkpoint sections. Look for the flag on safe ground,
use raised ledges to cross spikes and fire, and watch for lower paths under
ruined roofs. Open the map with Tab to scout gaps, alternate platforms, traps,
and the exit.

The painted chapter backgrounds are stored in `Assets/Backgrounds/`. Their
camera drift, near scenery, weather, and structure lanterns animate in separate
layers. The terrain atlas in `Assets/Terrain/` supplies regional ground materials,
with animated plants and embers along exposed edges. Launch from the repository root so the game can find the atlases.
Diagonal ramps and violet roof/bridge sections are marked on the level map.

The Frozen Forest, Desert Canyon, Volcanic Caves, and Shadow Fortress have
optional dungeon routes. Enter through a shaft, then use the shelves to climb
back to the surface. Dungeon chambers have their own checkpoint, elemental
guard, and fire hazard. The level map shows both routes.

Elemental effects linger briefly after impact, including steam where fire
and water collide. Defeating regular enemies with the blade can produce a
stylized cut-apart effect and blood.

At each surface checkpoint, **U** enters the sky-island crossing and **I**
enters the submerged passage. Walking onward takes the surface route.
Use **E** at a route's exit to rejoin the chapter near the next checkpoint
or before a boss. Hold **Space** to rise underwater and release to sink.
Some submerged passages hide a doorway into the optional Quiet Hollow.
The final tower escape follows its own route.

Enemy outfits identify their elements by shape and material. Fire wears
ember plate, Water a blue layered coat, Wind pale ribbons, Electric gold
conductors, and Mud heavy earthen armor. A clash combines the two elemental
sound profiles, with a different envelope for Counter, Same, Neutral, and
Backfire.

## Phase 1 movement sandbox

Open `movement_sandbox/project.godot` with Godot 4.7.2 and run the main scene, or use the commands below from the repository root. The sandbox uses original placeholder art and a practice course. The SDL3 campaign still launches with the build instructions above.

```sh
godot --path movement_sandbox
godot --headless --path movement_sandbox --script res://tests/movement.gd
```

Use **A / F** to move, **Space** to jump, **Shift / X** to dash, **R** to reset, and **Esc** to pause. On a controller, use the left stick or D-pad, the south button to jump, the east button to dash, and Start to pause. The landscape touch HUD supports holding direction and jumping or dashing with another finger. Hold toward a wall while falling to slide, then jump to push away.

The project targets laptops. The Godot sandbox runs in landscape and supports keyboard and gamepad. Touch input remains available as an optional input method. The sandbox and the SDL campaign use separate saves.

See the [development plan](docs/Phase_1_Plan.md) for the phase gates.

Press **C** in the sandbox to toggle the Phase 2 duel. Use **1–5** to select an element, **J** to throw, and **K** to strike. Press **K** during a dash for a longer slash. Press **R** to retry. Run the combat regression with `godot --headless --path movement_sandbox --script res://tests/duel.gd`.

Press **V** to toggle the Phase 3 trap course. Cross the gap, use the checkpoint flag, avoid the saw and fire jet, and ride the lift to the optional relic near the exit. Run `godot --headless --path movement_sandbox --script res://tests/course.gd` to check traps and retry behavior.

The Phase 4 forest slice adds layered scenery, wind drift, synthesized movement and course cues, and touch buttons for mode selection, combat, and retry. Run `godot --headless --path movement_sandbox --script res://tests/slice.gd` to replay the full route using synthetic touch input without repositioning the player.

Complete the forest course once to earn 3 gold. Press **P** to buy and equip the Wind charm for 2 gold, then press **P** again to unequip or re-equip it. The charm shortens dash cooldown and enables **L** for Gust in the duel. Gold, the one-time reward, and equipment persist locally. Run `godot --headless --path movement_sandbox --script res://tests/progress.gd` to verify save and recovery behavior.

## Install the laptop campaign

After building the SDL campaign, install it into a folder with its original art and audio:

```sh
cmake --install build --prefix "$PWD/dist/ShadowWorld"
./dist/ShadowWorld/ShadowWorld
```

On Windows, run `ShadowWorld.exe` from the install folder. Provide the SDL3 and SDL3_image runtime libraries for your platform. On Linux, the executable also searches for them in its adjacent `lib/` directory. User preferences and story progress are stored in the system user data directory.
