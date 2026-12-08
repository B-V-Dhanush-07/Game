# Shadow World development plan

The supplied Game Design document guides the new systems. Use Shadow World's original story, five elemental attacks, characters, and campaign layouts. Use the schematic HUD, movement curves, and animation inventory as design references. The AI, trap timing, level rhythm, parallax, and skill-tree diagrams inform later phases. The linked video was unavailable through the workspace network.

## Phase 1 plan

1. Keep the existing SDL3 campaign playable and add a standalone Godot 4 landscape movement sandbox under `movement_sandbox/`.
2. Implement a reusable `CharacterBody2D` controller with exported tuning and fixed 60 Hz physics. Add keyboard, controller, and independent touch inputs.
3. Add a practice floor, gap, walls, and low ceiling with procedural movement poses. Test input timing, wall and ceiling collisions, dash, pause, and touch cancellation before moving on.
4. Keep Android packaging and device performance verification explicit. The desktop sandbox is the first playable target.

## Later gates

| Phase | Work and gate |
| --- | --- |
| 2 | Verify damage, melee, projectiles, and dash slash in a small combat prototype using Shadow World combat rules. |
| 3 | Verify trap timing, moving platforms, and checkpoint resets in an original traversal fixture. |
| 4 | Polish one original Shadow World route and play it with touch. |
| 5 | Verify progression and equipment persist through restarts. |
| 6 | Expand with Shadow World's campaign, bosses, and optional paths. |
| 7 | Verify Android packaging, accessibility, and sustained performance on devices. |
