# Shadow World development plan

The supplied Game Design document guides the new systems. Use Shadow World's original story, five elemental attacks, characters, and campaign layouts. Use the schematic HUD, movement curves, and animation inventory as design references. The AI, trap timing, level rhythm, parallax, and skill-tree diagrams inform later phases. The linked video was unavailable through the workspace network.

## Phase 1 plan

1. Keep the existing SDL3 campaign playable and add a standalone Godot 4 landscape movement sandbox under `movement_sandbox/`.
2. Implement a reusable `CharacterBody2D` controller with exported tuning and fixed 60 Hz physics. Add keyboard, controller, and independent touch inputs.
3. Add a practice floor, gap, walls, and low ceiling with procedural movement poses. Test input timing, wall and ceiling collisions, dash, pause, and touch cancellation before moving on.
4. Target laptop play with keyboard and gamepad. Keep touch available as an optional input path.

## Later gates

| Phase | Work and gate |
| --- | --- |
| 2 | Verify damage, melee, projectiles, and dash slash in a small combat prototype using Shadow World combat rules. |
| 3 | Verify trap timing, moving platforms, and checkpoint resets in an original traversal fixture. |
| 4 | Polish one original Shadow World route and play it with touch. |
| 5 | Verify progression and equipment persist through restarts. |
| 6 | Verify the existing SDL campaign chapters, bosses, and optional paths. The Godot prototype has a separate forest course. |
| 7 | Verify desktop build and installation. Measure performance on target laptops before declaring release readiness. |

## Laptop milestone verification

| Phase | Verified in this workspace |
| --- | --- |
| 1 | Linux headless movement tests cover keyboard, simulated multitouch, coyote time, buffering, wall and ceiling contacts, dash, and focus loss. |
| 2 | Duel tests cover the 25 outcome cells, projectile damage, one hit per neutral strike, dash slash, and defeat. The duel uses one melee enemy. |
| 3 | Course tests cover checkpoint retries, lift carry, spikes, warned fire, saw contact, and the relic and exit. |
| 4 | Synthetic touch replay clears the forest course and collects its relic using movement inputs throughout. |
| 5 | Profile tests cover one-time rewards, save and reload, corrupt-save fallback, equipping the Wind charm, and the Gust cooldown. |
| 6 | All ten existing SDL chapters opened and rendered. A smoke test started at the first chapter exit and verified the resulting save. Another exercised the sky, underwater, and secret route transitions. A full campaign and boss playthrough remains unverified. |
| 7 | Linux x86-64 campaign package built and launched headlessly from outside its install folder. The desktop Godot project runs separately from source. Windows and macOS packages and real laptop performance measurements remain pending. |
