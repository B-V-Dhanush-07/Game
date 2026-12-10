# Shadow World campaign movement playtest

This separate branch applies the movement section of the supplied Ninja Game Design ZIP to the SDL campaign. It uses Shadow World's painted backgrounds, terrain, characters, story, and elemental combat.

- **A / F** moves with acceleration and quick braking.
- **Space** jumps. Release early for a short jump, or press it again in the air for one double jump.
- Hold toward a wall while falling to slide. Press **Space** to jump away.
- **Shift / X** dashes on the ground or in the air. An air dash recharges on landing and all dashes share a short cooldown.
- **J / K** still throw the selected element or strike with the blade. Underwater, hold **Space** to rise.

The camera leads slightly in the direction of movement. The new poses and dust use the existing character renderer. The playtest has its own save and settings directory.

Build from this checkout with the commands in the [README](../README.md).
