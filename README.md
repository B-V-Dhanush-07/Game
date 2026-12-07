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
| A / D | Move and face left or right |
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
