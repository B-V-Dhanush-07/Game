# Frozen Forest level format

Chapter 1 reads `Levels/chapter01.txt` at runtime. The 240 × 56 grid currently contains The Fork, from the first shrine at column 4 to the second at column 50. The playtest exit is at column 54. The other four sections are reserved for later milestones.

The file starts with a rectangular ASCII grid. Every row must have the same width. Coordinates in metadata are zero-based.

| Symbol | Meaning |
| --- | --- |
| `.`, `#`, `=` | Empty, solid, structure deck |
| `/`, `\` | Upward and downward slopes |
| `^`, `!` | Spikes and fire |
| `H`, `-` | Ladder and one-way platform |
| `P`, `E` | Spawn and exit. Use one of each. |
| `C`, `R` | Checkpoint, or checkpoint with a U/I side-route entrance |

Place each spawn, exit, and checkpoint marker immediately above its support. Allow clearance for the 90 × 90 player centered on the marker. Side-route checkpoints are ordered left to right, and a side-route exit returns to the next one or to the chapter exit after the last.

After an optional line containing only `---`, metadata can declare:

```text
enemy COLUMN FLOOR blade|archer|caster|bomber|shield fire|water|wind|electric|mud|void
structure FIRST_COLUMN LAST_COLUMN ROW gatehouse|bridge|viaduct
lightning COLUMN FLOOR
```

Write one choice from each list, for example `enemy 8 9 blade fire`. Comments in the metadata start with `;`. Invalid files report the path and a diagnostic. CMake copies the level and textures alongside the built executable and installs them with the game.

Use **W/S** to grab and climb ladders. **Space** jumps away. Jump through one-way platforms from below, and press **S+Space** to drop through from above. **S** also looks down in Chapter 1.


Forest objects use the same zero-based column and **support row** as enemy records.

```text
lever COLUMN FLOOR ID
gate COLUMN FLOOR ID
scroll COLUMN FLOOR
vent COLUMN FLOOR
```

A gate needs three clear cells above its support. Hold E near its matching lever to open it. Gates stay open and collected scrolls stay collected across heart losses. Restarting the chapter resets both. Vents repeat every four seconds, with a one-second amber warning before a one-second flame. Each vent has its own phase.
