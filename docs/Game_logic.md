# GAME_LOGIC.md: Shadow World

**Art direction.** Shadow World uses an original dark-fantasy setting. The story PDFs are early drafts of the plot and level progression. Names and cultural references in those drafts are provisional. Confirm each character's appearance with the creator before producing character art.

Single source of truth for rules, enemies, elemental crossovers, story binding and all 10 levels.

**Revision note.** This file was updated to match the current story canon: elemental power comes from five **Tattva Mani jewels** set on the temple gods of five villages (not bracelets); the hero **Ahan** is a royal knight of the Chhaya Dal who obeys without emotion; his combat kit has a thrown weapon and a close-range blade; nobody in the main cast dies. Every rule that changed because of the story is tagged **[STORY]**. The element matrix, damage table and contest rules are unchanged, so the balance you already planned still holds.

**How to read this document**

- **[CORE]** = needed for the first playable game. **[LATER]** = nice extras, add only after the core works. **[STORY]** = added or changed for the current story.
- **Default** = my suggested value or assumption. Everything marked Default is tunable and lives in JSON (section 12), not in code.
- Section 14 lists the decisions I assumed that you should confirm or change.
- Units: 1 tile = 64 px at a logical resolution of 1280x720. The player is about 2 tiles tall.

---

## 0. Story binding [CORE] [STORY]

The two story PDFs establish the plot and level progression. This section turns the canon into rules so that gameplay and story never contradict each other.

### 0.1 Canon facts and the rules they create

| Story fact | Game rule |
|---|---|
| Every person is born with a small, equal gift for all five elements. The jewel in each village temple feeds it. | The player can select **all five elements from level 1** (his native gift). The jewels are story goals, and an optional [LATER] empowerment (3.5). |
| **Law of One Current:** a body can bear only one jewel's current. | **Every elemental enemy carries exactly one element**, shown as a jewel shard on the mask and weapon. No enemy ever mixes elements. The one exception is the Chakra-Mukhya elite (5.2), who burns out. |
| Monsters cannot use the five elements. | Kaalaketu and the Parishad leaders use the non-elemental **Void** type (5.4). Void is outside the matrix. |
| Ahan alone can carry all five jewels. | The HUD shows a **jewel belt** with five sockets (3.5). No enemy ever carries two jewels. |
| Ahan is a royal knight who follows orders without emotion. | Minimal dialogue. Each level opens with an **Order** card. The emotional beats are sparse and placed exactly where section 9 puts them. |
| Nobody in the main cast dies. | Bosses end in a **non-lethal knockout or cutscene**. There is never a "finish him" prompt. |
| Vayun raids temple villages and takes the jewels. The Kendra Parishad is the hidden enemy. | Levels 1-4 are pursuits of Vayun's raiders, the **Rikta**. Parishad guards are never enemies. The Parishad appears only in cutscenes, briefings and the facility. |

### 0.2 Spoiler discipline [CORE]

The story depends on two reveals, so the game must not leak them through its rules, UI or text.

1. **The Parishad's true nature** (its highest authorities are monsters in human form) is first stated in the level 9 revelation and shown in the final cutscene. Before that, the player may see **clues only**: wrong dates, locked wagons, the facility, forged letters. The Parishad is shown as a helpful institution.
2. **Ahan's hybrid nature** is first stated in the level 9 revelation. Before that, only the allowed hints exist: he carries more than one jewel without harm, his night vision, a faint hum from the belt when Vayun is near, and Vayun's question in level 8.
3. **Never leak in UI text.** Hint-system messages, loading tips, achievement names and the codex must not use the words "monster", "hybrid" or "Parishad's secret" before the matching reveal.
4. Story progress is stored in **flags** (0.4). Any text that depends on a reveal checks its flag first.

### 0.3 Naming map (old working title -> current story)

| Old (first design) | Current story |
|---|---|
| Elemental Shadow Ninja | **Shadow World** |
| Hero, "the ninja" | **Ahan**, royal knight (Rajveer) of the Chhaya Dal |
| Shuriken | **Chakram** (flat steel throwing ring) |
| Sword | **Katar** (push-dagger, one on each wrist) |
| Elemental bracelets | **Tattva Mani** jewels (together: Pancha Tattva Mani) |
| Enemy "ninjas" | **Rikta** raiders, followers of Vayun, in ragged grey wraps |
| Chain-sickle | **Urumi** (flexible whip-sword) |
| Spear thrower | **Bhala** thrower |
| Shield bearer | **Dhal** shield bearer |
| Bomber | **Agni-ghat** bomber (clay fire-pot) |

### 0.4 Story flags [CORE]

Booleans saved with the game, set by cutscenes and pickups: `order_received`, `jewel_fire`, `jewel_water`, `jewel_wind`, `jewel_electric`, `jewel_mud`, `saw_facility`, `read_tag_date`, `warden_freed`, `heard_conch`, `lit_lamp`, `met_vayun`, `truth_known`, `identity_known`, `surrendered_jewels`. Cutscene scripts and HUD read them. Nothing else in the game depends on them, so they can be added late.

---

## 1. Game summary [CORE]

- 2D side-scrolling action-platformer in a dark silhouette art style: black shapes, glowing colored masks, painterly misty backgrounds, with original dark-fantasy architecture. [STORY]
- Story: the royal knight **Ahan** is ordered to recover the five stolen jewels of the elemental gods from the raiders of **Vayun**. He gradually learns the truth about the order he serves. See section 0 and section 9.
- 10 levels: levels 1-9 each have their own climate; level 10 is the final boss with all five elements and a special weapon.
- The hero has only two weapons: **chakram** (ranged) and **katar** (melee, usable only when an enemy is near). He has all five elements and picks one at a time.
- Every enemy carries one element, shown by the glow color of its mask and weapon (a jewel shard). Enemy attack types: **sword, bow, sphere, bomb**.
- Goal of each level: reach the finish line by killing or dodging enemies using the **correct element**. Levels 1-4 end at a temple shrine where Ahan takes a jewel. Levels 5, 7, 8 and 10 end in a boss encounter. [STORY]

---

## 2. Elements [CORE]

| Element | Mask / glow color | Hex (default) | God and jewel [STORY] | Identity |
|---|---|---|---|---|
| Fire | Red-orange | `#FF5A1F` | Agni, the fire jewel (flame pattern) | Burst damage, burns, melts ice |
| Water | Deep blue | `#1F6BFF` | Varun, the water jewel (flowing lines) | Pushback, puts out fire, conducts electricity |
| Wind | Pale green and silver | `#8FE8C4` | Vayu, the wind jewel (swirl) | Pushback, speed, clears fog and sand |
| Electric | Golden yellow | `#FFD21F` | Indra, the lightning jewel (bolt) | Damage, conducts through water and metal, hardest to counter |
| Mud | Earthy brown | `#C98A45` | Prithvi, the earth jewel (stone and soil) | Universal counter, sticks the target, limited charges |

Colors changed from the first design to match the story art: Electric is now **golden yellow** (it was white) and the others are slightly warmer. If white reads better on your dark backgrounds, keep white for the mask glow and use gold only for the jewel. Change the hex values in JSON.

Visual rule: enemy bodies are pure black silhouettes. **Only the mask glow, weapon rim and attack effect show the element.** In the story that glow is a **jewel shard** set in the Rikta's mask. This keeps one sprite set usable for all five colors.

---

## 3. Player: Ahan [CORE]

### 3.1 Health: hearts and lives

- 5 hearts. Each heart = 100 HP (500 total).
- Small damage (25 or 50) drains the **current heart's** HP. When it reaches 0, you lose that heart.
- A **lethal event** (section 4.2) removes the whole current heart at once.
- When a heart is lost you respawn at the last checkpoint with the next heart at full 100 HP.
- Lose all 5 hearts = level fails; restart the level from the first checkpoint (default: hearts reset to 5).

### 3.2 Actions

| Action | Rule |
|---|---|
| Move | Run left or right |
| Jump | Variable height (hold longer = higher). Coyote time 0.1 s, jump buffer 0.1 s |
| Double jump / wall jump | [LATER] |
| Duck | [LATER] (ducking under high arrows) |
| Select element | Cycle (button) or wheel; keys 1-5 on PC |
| Throw chakram | Flat, up-angle or down-angle in the facing direction. Carries the selected element |
| Katar | **Only enabled when an enemy is within 1.5 tiles** (button greyed out otherwise). Carries the selected element |

### 3.3 Chakram (default)

- Cooldown 0.5 s. Speed 18 tiles/s. One chakram in flight per throw; it is consumed by its first contact.
- Fire, Water, Wind, Electric: unlimited.
- **Mud: 3 charges, recharges 1 charge every 8 s.** Mud is a universal counter, so it must be limited.

### 3.4 Katar (default)

- Range 1.5 tiles, swing 0.25 s, cooldown 0.4 s.
- The katar is **infused with the currently selected element**.
- Used for: killing near enemies, clashing with enemy blades, and deflecting projectiles that arrive inside the katar range (section 6.3).

### 3.5 Weapons in the story and the jewel belt [STORY]

- **Chakram:** a flat steel ring with a razor edge, three on Ahan's belt (the HUD does not count them; the cooldown is the limit). Visual only: if a chakram hits nothing it arcs back toward Ahan and vanishes at his hand.
- **Katar:** a push-dagger on each wrist. Swings alternate left and right (cosmetic). The strike is a short step-forward lunge, so Ahan moves 0.5 tile as he swings. Range stays 1.5 tiles measured from his front foot.
- **Jewel belt [CORE for the HUD]:** a leather belt with five sockets. A socket fills when its jewel is taken (levels 1, 2, 3, 4 and 4). The belt is the progress display for the whole game.
- **Jewel empowerment [LATER, Default]:** each jewel in the belt adds a small perk to its element. Keep these out of version 1 so the balance in sections 4 and 6 stays testable.

| Jewel | Perk (Default) |
|---|---|
| Fire | Fire chakram melts thin ice walls and burns ropes at range |
| Water | Water chakram leaves a puddle platform for 3 s on stone |
| Wind | Wind chakram curves and returns if it misses (free re-throw) |
| Electric | Electric chakram chains once to a second enemy within 3 tiles for chip damage |
| Mud | Mud charges 3 -> 4 and recharge 8 s -> 6 s |

---

## 4. Damage, status and death [CORE]

### 4.1 Damage the player takes

| Element that hits the player | Health lost | Extra effect |
|---|---|---|
| Fire | 50 | none |
| Electric | 50 | none |
| Water | 25 | **Pushback** |
| Wind | 25 | **Pushback** |
| Mud | 25 | **Stuck** |

(The 50 / 25 values follow your design: fire and electric are the dangerous ones. All numbers are tunable.)

### 4.2 Lethal events (lose a whole heart = 100)

1. **Stuck + melee hit:** the player is stuck and a sword-type enemy hits him.
2. **Suicide bomber explosion with fire or electric.**
3. Touching spikes, lava, or falling into a pit.
4. Being crushed or pushed into any of the above (pushback into a hazard).
5. The current heart's HP reaching 0.

### 4.3 Status effects

| Effect | Rule |
|---|---|
| **Pushback** | Moves the player 3 tiles away from the source over 0.25 s. Input is locked for 0.3 s. Can push the player into a hazard (design the level so this is telegraphed and avoidable). |
| **Stuck** | Player cannot move or jump for 1.0 s. Each button press shortens it by 0.1 s. **Chakram and element select still work**, so the player can kill the nearby enemy and survive. The katar is disabled. |
| **Invulnerability** | 1.0 s after a non-lethal hit; 2.0 s after respawn. Lethal events ignore it except right after a respawn. |

### 4.4 Checkpoints [CORE]

- Each level has 3 segments (A, B, C). A checkpoint sits at the start of each segment and at the finish.
- Respawn resets the enemies of the current segment to their initial state, not the player's progress.

---

## 5. Enemies

### 5.1 Attack classes

| Class | Range | Behavior |
|---|---|---|
| **Sword** (melee) | Hits at 1.5 tiles. Wind-up 0.5 s, swing 0.3 s | The Urumi whip-blade variant reaches 2.5 tiles |
| **Bow** (ranged) | Whole screen | Arrow speed 14 tiles/s. Variants: thrown **bhala** spear (thicker, slower, slight arc), **wind slash** (curved, green), **lightning arrow** (golden, crackling) |
| **Sphere** (near to mid) | Held and slammed within 2.5 tiles, or lobbed up to 4 tiles | Slower, bigger hitbox, **splash radius 1.5 tiles** when it bursts |
| **Bomb** (suicide) | Runs at 1.3x player speed. Starts a **1.5 s fuse** when within 3 tiles | Explosion radius **2.5 tiles**. Can be killed before it arrives |

### 5.2 Roster [STORY]

All normal enemies are **Rikta**: Vayun's followers, ragged grey wraps, burned palms, a jewel shard in the mask. The stats are unchanged from the first design; only names and story identity changed.

| Enemy | Class | Possible elements | HP | First level | Story identity |
|---|---|---|---|---|---|
| Rikta Swordsman (talwar) | Sword | any | 100 | 1 | Raider guarding the trail |
| Rikta Archer | Bow | any | 100 | 1 | Raider with a short bow |
| Bhala Thrower | Bow (spear) | Water, Fire | 100 | 1 | Raider with throwing spears |
| Wind Slasher | Bow (wind slash) | Wind | 100 | 2 | Kite-glider raider, canyon and temple |
| Agni-ghat Bomber | Bomb | Fire, Water, Mud, Electric | 100 | 3 | Raider with a clay pot of jewel-dust |
| Sphere Caster | Sphere | Mud, Electric, Water | 100 | 4 | In level 4 a brass facility caster (the same stats in a Parishad-made body) |
| Mud Ambusher | Sword or Sphere (emerges from mud) | Mud | 100 | 5 | Swamp raider hidden in the mud |
| Urumi Whip-Blade | Sword (long reach) | Water, Electric | 100 | 6 | Coastal raider with a flexible blade |
| Chakra-Mukhya (elite) | Sword or Bow | **changes element every 3 s** (mask color visibly shifts) | 100 | 7 [LATER] | A captain whose five-shard mask burns him out. He can only fight for a short time, which is why he shifts |
| Dhal Shield Bearer | Sword | Mud | 200 | 9 | Fortress guard with a stone shield |

**Why the Chakra-Mukhya is allowed:** the Law of One Current forbids carrying several shards, so he is visibly unstable: the mask cracks and smokes between shifts, and he becomes **Hurt** automatically after 12 s of fighting (a free damage window). This keeps the story rule intact.

### 5.3 Dhal Shield Bearer (level 9)

- Front shield blocks everything except a **Counter (C)** hit. A neutral hit bounces off with a spark.
- Hits from behind always apply normally. Jumping over him and throwing backward is the intended solution.

### 5.4 Bosses and mid-bosses [CORE for the levels that use them] [STORY]

Four fights are bosses. All of them are **non-lethal**: at 0 HP the boss is knocked out or the fight ends in a cutscene. See section 9 for where each appears and section 12 for the numbers.

| Boss | Level | Type | HP | Core idea |
|---|---|---|---|---|
| **The Drowned Warden** (Arinjay, cursed) | 5 | Water, with a wet arena | 3 bars of 100 | Cut his chains to open damage windows. Electric backfires on you in the wet arena |
| **Kaalaketu, the Bell-Priest** | 7 | **Void** (non-elemental) | 4 bars of 100 | Break his bells to stun him. Elements cannot counter his attacks; you must dodge |
| **Vayun, first duel** | 8 | Void-like Aadya light | no HP bar: 3 counter windows | A scripted clash duel. You cannot win by damage; you survive and land three counter hits |
| **Vayun, final** | 10 | Pata (Void), then all five | 6 phases | Multi-phase boss, special weapon, non-lethal ending |

**Void type [STORY].** Void is a sixth, non-elemental type used only by monsters and by Vayun's raw Aadya-light blade. Rules:

1. Void is **not in the matrix**. Against any player element every contest with a Void attack resolves as **Neutral (N)**: projectiles pass through, blades clang with a 0.5 s counter window, and body hits only chip.
2. A **Mud wall** (7.2) can still absorb one Void projectile, because it is a physical barrier.
3. Void damage values are in section 12. Void never causes Stuck. It can cause Pushback.

---

## 6. Elemental interaction rules [CORE]

### 6.1 Outcome codes

| Code | Name | Meaning |
|---|---|---|
| **C** | Counter | The player's element beats the enemy's. |
| **S** | Same | Same element meets same element. A trade: the enemy attack or enemy dies, the **player takes recoil damage**. |
| **N** | Neutral | No effect. The two pass through each other, or the hit only chips. |
| **B** | Backfire | The player's element makes the enemy's stronger and burns the player: **self damage**. |

### 6.2 Master matrix

Row = **enemy's element**. Column = **the player's element** used against it.

| Enemy ↓ / Player → | Fire | Water | Wind | Electric | Mud |
|---|---|---|---|---|---|
| **Fire** | S | C | C | N | C |
| **Water** | C | S | N | C | C |
| **Wind** | B | N | S | C | C |
| **Electric** | N | B | N | S | C |
| **Mud** | C | C | C | C | S |

Implementation form (order Fire, Water, Wind, Electric, Mud):

```cpp
enum class Element { Fire, Water, Wind, Electric, Mud };
enum class Outcome { Counter, Same, Neutral, Backfire };

constexpr Outcome TABLE[5][5] = {              // [enemy][player]
  /* Fire     */ { Outcome::Same,    Outcome::Counter, Outcome::Counter, Outcome::Neutral, Outcome::Counter },
  /* Water    */ { Outcome::Counter, Outcome::Same,    Outcome::Neutral, Outcome::Counter, Outcome::Counter },
  /* Wind     */ { Outcome::Backfire,Outcome::Neutral, Outcome::Same,    Outcome::Counter, Outcome::Counter },
  /* Electric */ { Outcome::Neutral, Outcome::Backfire,Outcome::Neutral, Outcome::Same,    Outcome::Counter },
  /* Mud      */ { Outcome::Counter, Outcome::Counter, Outcome::Counter, Outcome::Counter, Outcome::Same    },
};
```

### 6.3 Cheat sheet

**To beat an enemy of element X, throw:**

| Enemy element | Counter with | Same (trade) | Neutral | Backfire (avoid) |
|---|---|---|---|---|
| Fire (red) | Water, Wind, Mud | Fire | Electric | none |
| Water (blue) | Fire, Electric, Mud | Water | Wind | none |
| Wind (green) | Electric, Mud | Wind | Water | **Fire** |
| Electric (gold) | **Mud only** | Electric | Fire, Wind | **Water** |
| Mud (brown) | Fire, Water, Wind, Electric | Mud | none | none |

**Consequences for design:**

- Electric enemies can only be countered by Mud, so they are the hardest. Introduce them late (level 5) and keep them few.
- Wind enemies need Electric or Mud.
- Mud counters everything, which is why Mud chakram are limited to 3 charges.

### 6.4 The five contests

The same matrix applies to five different situations. The outcome code is the same; the **effect** depends on the contest.

| Contest | C (Counter) | S (Same) | N (Neutral) | B (Backfire) |
|---|---|---|---|---|
| **1. Chakram x enemy projectile** (arrow, spear, orb, slash) | Enemy projectile destroyed. Chakram consumed. Element VFX (steam, shatter, spark). | Both destroyed in a blast. Player takes **25** if within 2 tiles of the blast. | **Both pass through** and keep flying. The enemy projectile can still hit the player; the chakram can still hit the enemy. | Chakram consumed. A flare hits the player for **50** if within 4 tiles of the collision. Enemy projectile continues. |
| **2. Chakram x enemy body** | Enemy **dies**. | Enemy **dies**. Player takes **25** recoil. | Chip damage **34** (three neutral hits kill). Chakram consumed. | Chakram consumed. Player takes **50**. Enemy unharmed. |
| **3. Katar x enemy blade (clash)** | Enemy blade breaks, enemy **dies**. | Enemy dies. Player takes **25**. | Clang. Both pushed back 1 tile. Player gets a **0.5 s counter window**. | Player takes **50** and is pushed back 1.5 tiles. |
| **4. Katar x enemy body (strike)** | Enemy dies. | Enemy dies. Player takes **25**. | Chip damage **50** (two hits kill). | Player takes **50**. Enemy unharmed. |
| **5. Katar x enemy projectile** (only within 1.5 tiles) | Projectile destroyed. | Destroyed. Player takes **25**. | Not deflected. It hits the player normally. | Player takes **50** and the projectile continues. |

Note on contest 1 (**N**): this is your "fire arrow x electric chakram: the arrow passes as if nothing happened, fire hits the player, and electricity hits the enemy" rule.

---

## 6.5 Crossover catalogue: every enemy attack x element [CORE]

What each enemy attack looks like, what it does when it hits the player, and the best answers.

### Bow (arrow-class)

| Element | Signature | On hit | Best answer |
|---|---|---|---|
| Fire | Flaming arrow, embers, heat haze | 50 | Water, Wind, Mud. Dodge. (Electric passes through) |
| Water | Water-wrapped arrow, droplet trail | 25 + pushback | Fire, Electric, Mud. (Wind passes through) |
| Wind | Curved green slash, bends nearby snow and leaves | 25 + pushback | Electric, Mud. (Do **not** use Fire) |
| Electric | Golden crackling arrow, lights the fog | 50 | **Mud only.** Dodge. (Do **not** use Water) |
| Mud | Heavy dripping clump, slow, arcing | 25 + stuck | Any of the other four |

### Blade (melee)

| Element | Signature | On hit | Best answer |
|---|---|---|---|
| Fire | Flame-edged blade, sparks | 50 | Water, Wind, Mud. Back away. |
| Water | Water-blade with splashes | 25 + pushback | Fire, Electric, Mud |
| Wind | Blade that shreds the air, leaf vortex | 25 + pushback | Electric, Mud |
| Electric | Arcing blade, golden crackle | 50 | Mud only. Back away |
| Mud | Dripping heavy blade | 25 + stuck. **Stuck + any melee hit = death** | Any of the other four |

### Sphere (near to mid)

| Element | Signature | On hit and splash (1.5 tiles) | Best answer |
|---|---|---|---|
| Fire | Burning orb, glowing core | 50 | Water, Wind, Mud |
| Water | Wobbling water ball | 25 + pushback | Fire, Electric, Mud |
| Wind | Compressed air sphere, visible vortex | 25 + pushback | Electric, Mud |
| Electric | Crackling plasma orb | 50 | Mud only |
| Mud | Heavy mud sphere, dripping clumps | 25 + stuck | Any of the other four (clumps splatter harmlessly) |

### Bomb (suicide bomber)

| Element | Explosion effect on the player | Notes |
|---|---|---|
| Fire | **Death** (lose a heart) | Shoot with Water, Wind or Mud before he is within 2.5 tiles |
| Electric | **Death** | Only Mud kills him cleanly. Otherwise run or jump over him |
| Water | Pushback (25) | Can push the player into hazards |
| Wind | Pushback (25) (default assumption) | |
| Mud | Stuck (25) | If another melee enemy is nearby, this is deadly |

- Killing a bomber with a **Counter (C)** at more than 2.5 tiles: the blast is harmless.
- Killing him inside the blast radius: pushback only, no heart loss, no stuck.

---

## 6.6 Worked crossover examples (all used in tests)

| # | Scenario | Result |
|---|---|---|
| 1 | Fire arrow x **Water** chakram | C: arrow destroyed, steam burst |
| 2 | Fire arrow x **Electric** chakram | N: both pass. Arrow hits player (50) unless dodged. Chakram chips the archer (34) |
| 3 | Fire arrow x **Fire** chakram | S: blast; player takes 25 if within 2 tiles |
| 4 | Fire arrow x **Wind** chakram | C: flame blown out, scattered embers |
| 5 | Fire arrow x **Mud** chakram | C: swallowed, steam |
| 6 | Water arrow x **Fire** | C: boils away |
| 7 | Water arrow x **Wind** | N: both pass |
| 8 | Wind slash x **Fire** chakram | B: flames fanned back, player takes 50 |
| 9 | Wind slash x **Water** chakram | N: both pass |
| 10 | Wind slash x **Electric** chakram | C: slash shattered by the discharge |
| 11 | Electric arrow x **Water** chakram | B: arcs run back along the water, player takes 50 |
| 12 | Electric arrow x **Fire** or **Wind** chakram | N: both pass |
| 13 | Electric arrow x **Mud** chakram | C: mud wall absorbs it, sparks scatter |
| 14 | Mud sphere x Fire / Water / Wind / Electric | C: sphere bursts, clumps splatter (no damage) |
| 15 | Mud sphere x **Mud** chakram | S: both burst, recoil 25 |
| 16 | Player **fire katar** x enemy **water blade** | C: water blade evaporates, enemy dies |
| 17 | Player **water katar** x enemy **fire blade** | C: enemy dies |
| 18 | Player **wind katar** x enemy **electric blade** | N: clang, 0.5 s counter window |
| 19 | Player **fire katar** x enemy **wind blade** | B: flare, player takes 50 |
| 20 | Player **water katar** x enemy **electric blade** | B: player takes 50 |
| 21 | Player **mud katar** x any enemy blade | C (except mud: S) |
| 22 | Fire bomber x **Water** chakram at range | C: bomber dies, harmless fizzle |
| 23 | Electric bomber x **Wind** chakram | N: chip 34, keeps running |
| 24 | Mud bomber reaches player | Stuck (25). Any melee enemy within range = death |
| 25 | Stuck, then swordsman strikes | **Death.** Counterplay: chakram with the counter element while stuck |
| 26 | Pushback toward spikes | Death. Level design must telegraph this |
| 27 | Two projectiles arrive together | Resolved in order of collision time. A chakram is consumed by its first contact |
| 28 [STORY] | Any element x **Void** bell shockwave or ghost-flame (Kaalaketu) | N: passes through. Dodge or absorb with a Mud wall |
| 29 [STORY] | Katar x Vayun's pata (level 8 or 10 phase 1) | N: clang, both pushed back 1 tile, 0.5 s counter window |
| 30 [STORY] | Electric chakram thrown while standing on a wet plank in the Warden arena | Hits the Warden normally, but the arc runs back: player takes 25 + 0.3 s stun if within 3 tiles |

---
## 6.7 Edge-case rules [CORE]

1. One chakram resolves **one** contest, then it is consumed (except a **Neutral** pass-through in contest 1).
2. Changing element mid-air affects only the **next** throw.
3. Enemies do not damage each other. [LATER: reflect mechanic]
4. Backfire and recoil damage also respect invulnerability frames.
5. A katar swing that hits nothing has a 0.4 s cooldown.
6. If two enemies of different elements are in line, the first one hit takes the contest.
7. Mud charges are shown on the HUD (three small drops).

---

## 7. Environment and hazards

### 7.1 Hazards [CORE]

| Hazard | Effect | Levels |
|---|---|---|
| Spikes (red-tipped) | Lethal | 1, 6, 9 |
| Pit / fall | Lethal | all |
| Lava | Lethal | 4 |
| Falling icicles | 25 damage. Triggered by time or any chakram | 1 |
| Cracking bridge | Collapses 1 s after the player steps on it | 1, 3, 4 |
| Steam vents | 25 on a timer, with a visible hiss before | 4 |
| Lightning strike zone | 50. Telegraphed by a 1.0 s flash line | 6, 8 |
| Wave splash | Pushback on a timer | 6 |
| Wind gust zone | Pushes the player and projectiles sideways | 3, 8 |

### 7.2 Element x environment

| Element | [CORE] | [LATER] |
|---|---|---|
| Fire | Burns rope, wooden bridges and paper screens | Melts thin ice walls (opens shortcuts), lights dark tunnels |
| Water | Puts out braziers; makes a surface **wet** | Freezes small puddles into platforms in cold levels |
| Wind | Pushes light platforms and leaves | Clears fog, sand and mist to reveal hidden enemies |
| Electric | **Conducts through wet surfaces**: if lightning strikes within 3 tiles of a wet platform the player stands on, 25 damage + 0.3 s stun | Powers gates and lightning rods |
| Mud | Absorbs one projectile (visual mud wall) | Creates a temporary stepping platform over lava (3 s) |

**Wet** surfaces: puddles, rotten planks, logs, swamp water, rainy ground. Stone and metal are never wet.

---

## 8. Enemy AI [CORE]

States: `Patrol -> Detect -> Telegraph -> Attack -> Cooldown -> (Hurt) -> Dead`.

| Rule | Value (default) |
|---|---|
| Detection range | 10 tiles (archers 14) |
| Telegraph (visible wind-up) | At least 0.4 s. Glowing mask pulses in the element color + audio cue |
| Projectile visible before reaching the player | At least 0.6 s |
| Attack cooldown | Swordsman 1.2 s, Archer 1.8 s, Sphere 2.2 s |
| Max active (alert) enemies on screen | 3 |
| No unavoidable damage | Every attack can be dodged or countered |

**Hint system [CORE]:** after dying twice to the same enemy element, the element wheel highlights the counter element.

---

## 9. Level structure and levels

Each level = **3 segments (A, B, C)**, about 60-90 s each, about 3-4 minutes total. Checkpoint at the start of each segment and at the finish. The "Ref" lines point to your generated reference images (1A-9C). In the current story every level also has an **Order card** at the start, a **story beat** and an **end event**. [STORY]

### Difficulty curve

| Level | Climate | Elements in play | New idea | Max enemies on screen | End event [STORY] |
|---|---|---|---|---|---|
| 1 | Frozen forest | Fire, Water | Throw, counter, katar | 1-2 | **Fire jewel** (Agni shrine) |
| 2 | Rainy bamboo | Water, Wind | Wind enemies, incline, tunnel | 2 | **Water jewel** (Varun pond) |
| 3 | Desert canyon | Fire, Wind | Bomber, two-level routes | 2 | **Wind jewel** (Vayu spire) |
| 4 | Volcanic caves | Fire, Mud | Mud, stuck, lava | 2-3 | **Electric and Mud jewels** (facility vault) |
| 5 | Haunted swamp | Mud, Electric | Electric, wet conduction | 2-3 | **Boss: the Drowned Warden** |
| 6 | Stormy sea cliffs | Electric, Water | Lightning strikes, long reach | 3 | Lighthouse scene (no combat) |
| 7 | Autumn temple | Wind, Fire, Water | Blade duels, ambush behind screens | 3 | **Boss: Kaalaketu** |
| 8 | Storm peaks | Electric, Wind | Floating platforms, gusts | 3 | **Scripted duel: Vayun** |
| 9 | Shadow fortress | All five | Shield, door puzzle, mixed groups | 3 | **Revelation cutscene** |
| 10 | Boss tower | All five | Boss phases, special weapon | 1 boss + hazards | **Final boss, surrender, ending** |

All five elements are **available to the player from level 1** (his native gift, 0.1), but each level only uses a subset of enemy elements so the player learns gradually.

---

### Level 1: Frozen Forest

- **Order card:** "The jewel of Agni has been taken from Himdahan. Follow the raiders. Recover it." The briefing comes from Mahendra Varma in a short cutscene before the level: he gives Ahan the one-jewel belt. Ahan answers only: "The order is the duty." [STORY]
- **Climate:** snowy forest at dusk, deep blue-teal fog, falling snow. A Parishad watchtower glows warmly far in the background (the Parishad looks trustworthy).
- **Teaches:** element select, chakram, Water beats Fire, katar near enemies, hearts, checkpoints.
- **Roster:** Fire Swordsman (red), Fire Archer (red), Water Bhala Thrower (blue). All Rikta.
- **Segment A: straight snowy ledge** (Ref 1A). One red swordsman. On-screen tip: "Water beats Fire". Hazard: thin ice crack.
- **Segment B: stepped pillars with gaps** (Ref 1B). Fire archer across a gap, the chakram-vs-arrow collision lesson. Rickety plank bridge that collapses. Red-tipped spikes on a wall.
- **Segment C: snowy incline** (Ref 1C). Water Bhala thrower at the top. Falling icicles. At the top, instead of a plain finish gate: **the ice-cave shrine of Agni**.
- **End event [STORY]:** Ahan lifts the fire jewel from the idol's brow (hold-to-take interaction, 1.5 s). The jewel belt's first socket glows. `jewel_fire = true`. A defeated raider's line is shown as a subtitle: "It was not the cold. It was the Parishad." Ahan's reply is "That is not relevant." (no choice). The hint stays quiet; the player only hears it.
- **Environment:** Water extinguishes a brazier; Fire melts an ice wall [LATER].

### Level 2: Rainy Bamboo Forest

- **Order card:** "The water jewel has been taken from Venuvan."
- **Opening [STORY]:** a short scene at the dry pond of Venuvan. The priestess Sarayu cannot make a drop of water. This is the first emotional cue; Ahan shows nothing.
- **Climate:** overcast green mist, steady rain, paper lanterns.
- **Teaches:** wind enemies (answer: Electric or Mud), incline running, dark tunnels, blade clash.
- **Roster:** Wind Slasher (green), Water Swordsman (blue), Water Archer (blue).
- **Segment A: winding incline** (Ref 2A). Wind Slasher at the top, bamboo bending in a vortex.
- **Segment B: straight path into a tunnel** (Ref 2B). Dark inside, lanterns light the way. Water swordsman ambushes from the tunnel mouth.
- **Segment C: wet stone bridge** (Ref 2C). Katar duel against a water swordsman. Ends at the sacred pond.
- **End event [STORY]:** the raiders have brought the jewel back and lay down their weapons. Ahan takes the water jewel from the Varun idol. A raider leader says: "Take it. We cannot keep it. It will not stay." The belt carries **two** jewels without harm; Ahan notes it as "a rare talent." `jewel_water = true`.
- **Environment:** Rain marks the ground as **wet** (used by level 5-6 rules).

### Level 3: Desert Canyon

- **Order card:** "The wind jewel has been taken from Pavanpur. The canyon is in disorder."
- **Story beat [STORY]:** wanted posters of Vayun on every wall. Torn Parishad banners. Three small **clue props** the player can inspect (optional, set `read_clues`): circular scorch marks burned from below, a chemical smell at the well, a shepherd who says relief wagons came three days before the raid with their cargo locked. Ahan reports all of it and draws no conclusion.
- **Climate:** sunset orange, long shadows, drifting sand.
- **Teaches:** the **bomber**, choosing between routes, gust zones.
- **Roster:** Fire Bomber, Wind Slasher, Fire Swordsman, Fire Archer.
- **Segment A: straight road through a rock arch tunnel** (Ref 3A). Wind Slasher on top of the arch.
- **Segment B: two levels, upper bridge and lower canyon floor** (Ref 3B). Upper = archers and a collapsing bridge. Lower = fire bomber ambush. Both routes meet at the end.
- **Segment C: ruined pillars in a sandstorm** (Ref 3C). Wind whirlwind pushback zones; visibility drops. Ends with the climb up the **Vayu spire**: a vertical gust-platforming section.
- **End event [STORY]:** at the summit, the wind goes still and bows to Ahan as he takes the jewel. `jewel_wind = true`. On the way down, a mural of Mahendra Varma reads "We Will Rebuild Together" (a subtle unease cue: the camera lingers one second).
- **Environment:** Wind clears sand [LATER].

### Level 4: Volcanic Caves

- **Order card:** "The jewels of Indra and Prithvi were taken to the caves under Agnigiri. Recover them."
- **Climate:** black rock, glowing lava, embers, red-orange glow.
- **Teaches:** **Mud** and **Stuck**, lava as an instant-death zone, steam.
- **Roster:** Fire Swordsman (flame sword), Mud Sphere Caster, Fire Archer.
- **Segment A: descending spiral ledges** (Ref 4A). Enemies below; platforming downward.
- **Segment B: narrow obsidian bridge over lava** (Ref 4B). Mud caster at the far end. Stuck lesson with lava nearby.
- **Segment C: the hidden facility [STORY]** (replaces the rocky ledge duel; the mud sphere vs fire arrow steam cloud lesson is kept in the first room). A melted door behind a rockfall leads to a clean steel-and-brass complex. The Parishad's wheel is on the wall. Glass cylinders with still silhouettes, restraint beds, conduits in the five colors. Two brass **facility Sphere Casters** (Mud, Electric) guard the corridor. No gore: the horror is the clean order of it.
- **Facility story beats [STORY]:** (1) an inspectable clerk's list: "Subject / Tolerance / Collapse / Discharged"; (2) the vault, with two jewels in tagged cases; (3) the tag reads "Recovered from raiders", dated **eight days before Ahan's order**. Inspecting the tag sets `read_tag_date` and Ahan reads it three times (a three-beat camera push). Taking the jewels is mandatory. His written report omits the date. `saw_facility`, `jewel_electric`, `jewel_mud` set to true.
- **Environment:** Steam vents on a timer; mud platform over lava [LATER].

### Level 5: Haunted Swamp

- **Order card:** "Proceed through Dalda-van. Do not stop."
- **Climate:** night, dark water, green fireflies, ground fog.
- **Teaches:** **Electric** enemies (only Mud counters them), **wet conduction**, ambush from mud.
- **Roster:** Mud Ambusher, Electric Archer, Water Sphere Caster.
- **Segment A: low boardwalk** (Ref 5A). Mud ambusher rises beside the path. Stuck + melee danger. Story props: a child's toy boat, a woman's comb on a ledge, a lamp that still burns.
- **Segment B: broken rope bridges and floating logs with gaps** (Ref 5B). Electric archer on a distant platform.
- **Segment C: logs over water** (Ref 5C). Lightning arrow hits the water: arcs run along the surface and hit anyone on wet logs within 3 tiles. Stone and dry platforms are safe.
- **Boss [STORY]: the Drowned Warden** on a sinking pier arena. See 9.1.
- **Environment:** conduction [CORE]. Fog lowers visibility.

### Level 6: Stormy Sea Cliffs

- **Order card:** none. Ahan has no order for this place. It is simply on the road. (A deliberate absence.)
- **Opening [STORY]:** Ahan carries the unconscious Warden-man on his shoulders: during Segment A the player moves **slightly slower** (0.9x) and the katar button is disabled, but all rules otherwise apply, and enemies in this segment are reduced to one.
- **Climate:** night storm, crashing waves, sideways rain, lightning.
- **Teaches:** scripted lightning strikes, longer melee reach, using Mud as the electric answer.
- **Roster:** Electric Sphere Caster, Water Urumi Whip-Blade, Electric Archer.
- **Segment A: stone steps up a cliff to a lighthouse** (Ref 6A). Waves splash on the stairs on a timer.
- **Segment B: wrecked ship deck, straight** (Ref 6B). Whip-blade (reach 2.5 tiles) and swinging ropes.
- **Segment C: wet cliff edge** (Ref 6C). Mud wall lesson against an electric enemy.
- **Segment D [STORY]: the lighthouse cottage (no combat).** Meera at the window, the fisherwoman Kamla tells the story as a short dialogue with three still images. The player can walk to the wall and **listen to the conch** (`heard_conch`): Meera's recorded voice says "If they write that I am dead, believe nothing." Arinjay wakes, kneels, and takes Meera's hands. Ahan's face shows a single tear (the first emotion in the game; the vow cracks). Arinjay asks, "Why did you carry me?" and Ahan answers, "The orders said monsters. You were not one." No one dies in this scene.
- **Environment:** everything wet except stone ledges and metal rails.

### Level 7: Autumn Mountain Temple

- **Order card:** "The Sharad Mandir lies on the road. Travellers do not return. Pass through."
- **Climate:** late afternoon gold and red, swirling maple leaves; the last segment is night under a full moon.
- **Teaches:** blade duels, ambush behind paper screens, reading shifting masks.
- **Roster:** Wind Slasher, Fire Swordsman, Water Archer, **Chakra-Mukhya** (one) [LATER].
- **Segment A: stone staircase through red gates** (Ref 7A). Wind slash down the stairs. A thousand diyas line the steps.
- **Segment B: covered wooden corridor** (Ref 7B). Enemy visible only as a **shadow on a paper screen** and strikes through it. Fire burns the screen and reveals or damages him.
- **Segment C: temple courtyard** (Ref 7C). Wind slash clash, leaf vortex, then the **boss: Kaalaketu**. See 9.2.
- **End event [STORY]:** after the fight Kaalaketu is a tired priest, weeping. He tells his story (108 volunteers, the Parishad's "gift"). A prompt appears at a diya stand: **Light a lamp** (optional, `lit_lamp`). Ahan has never done anything unordered; if the player lights it, the camera holds on it. It has no gameplay effect. Kaalaketu points up the mountain road: "He is waiting for you, and he is not what they told you."
- **Environment:** Fire burns paper and wood; leaves hide enemies briefly.

### Level 8: Storm Peaks

- **Order card:** "Vayun has been sighted at the summit. Engage and eliminate." Ahan reads it three times (a repeated UI beat).
- **Climate:** above the clouds, violet-gold sky, constant lightning.
- **Teaches:** precision platforming, gusts, chains that conduct.
- **Roster:** Electric Sphere Caster, Wind Slasher, Electric Archer, Chakra-Mukhya.
- **Segment A: floating rocks on chains** (Ref 8A). Chains energize for 1 s if lightning strikes them.
- **Segment B: narrow cliff-face ledge with iron pegs** (Ref 8B). Wind gusts push the player; telegraphed 1 s before.
- **Segment C: lightning-struck stone platform** (Ref 8C). Strike shockwave; dodge back, then the **scripted duel with Vayun**. See 9.3.
- **Environment:** falling = death. Gusts add drift to projectiles.

### Level 9: Shadow Fortress

- **Order card:** "Proceed to the fortress." (Ahan now moves toward it by choice. The card fades before it completes.)
- **Climate:** night, burning braziers, tattered banners, storm clouds, a blood-red moon.
- **Teaches:** everything together.
- **Roster:** all enemy classes in all five elements, **Dhal Shield Bearer**, Chakra-Mukhya, Bombers. After the first courtyard the Rikta stop attacking and **step aside** (the fortress becomes a walking section with fewer fights, matching the story).
- **Segment A: courtyard with a spiked gate** (Ref 9A). Dhal Shield Bearer blocks the path.
- **Segment B: underground corridor** (Ref 9B). Five glowing pillars (red, blue, green, gold, brown). **Puzzle:** hit each pillar with its matching element, in the order they pulse, to open the sealed door. One guard ambushes from behind a pillar. Behind the door is a hall of stone panels carrying hundreds of names (the people the Parishad took).
- **Segment C: rampart staircase up to the great hall** (Ref 9C). Archers on towers, bombers on the stairs. A checkpoint before the great hall door. The tower peak shows all five elements swirling (foreshadowing).
- **Revelation cutscene [STORY]:** see 9.4. It is the longest cutscene in the game and the emotional center.
- **Environment note:** after the cutscene the level ends; there is no further combat.

### Level 10: Final Boss: Vayun at the Tower (design framework)

- **Arena:** the tower rooftop above the fortress, five pillars (fire, water, wind, lightning, earth) around a dais above the wellspring of the Aadya Shakti. Storm, flames and wind visible. [STORY]
- **Boss:** Vayun. He is **not drawing from the jewels**; he draws all five elements through the tower's pillars, at a visible bodily cost (hair whitening at the roots, blood at the mouth). He wields the **pata** sword-gauntlet.
- **Structure (6 phases, mapped to the story's four-stage fight):**

| Phase | Story stage | Element | What happens |
|---|---|---|---|
| 1 | Stage 1 | **Pata only (Void)** | Swordsman duel. Clashes are Neutral with 0.5 s counter windows |
| 2 | Stage 2 | **Fire** | Platform burns. Mask and blade glow red-orange. All four attack classes in Fire |
| 3 | Stage 2 | **Water** | Platform floods, steams. All four attack classes in Water |
| 4 | Stage 3 | **Wind** | Platform tilts and rises into the storm. Gust zones |
| 5 | Stage 3 | **Electric** | Lightning strike zones, golden glow |
| 6 | Stage 4 | **Mud, then Convergence** | Earth rises as a wall; then the **special weapon** appears |

  - Each element phase: the player must use the **counter element** to open a damage window.
  - Between phases: a pillar lights up, short breather, checkpoint.
- **Special weapon: the Pancha-Pata (decided for the story).** The pata's blade cycles through the five element colors, one per swing, in the fixed order Fire, Water, Wind, Electric, Mud. Constraints from the first design are kept:
  1. Telegraphed (at least 0.6 s).
  2. Countered by exactly one element at a time (the one that counters the **current** swing color).
  3. Visibly changes with the element it carries.
  4. Not lethal in one hit without a clear warning.
- **Boss HP:** 6 bars of 100. Hearts are **not** reset at the start of the boss (default: keep current hearts).
- **Ending of the fight [STORY]:** at 0 HP Vayun falls to his knees. Ahan's katar is driven into the stone beside his throat. There is **no kill prompt and no player input**; the camera shows Ahan holding the blow. Vayun lives (his fate stays open for the sequel).

#### Post-boss sequence [STORY]

1. **Collapse run (Segment D, 30-45 s):** the sky cracks with white light and the tower floor opens. A short platforming escape across falling slabs (pits lethal, as everywhere). No enemies. It ends at the top of the stairs.
2. **Varma's offer (cutscene):** Mahendra Varma arrives with the Parishad guard and says the collapse can be sealed only if all five jewels are placed in the Seal-Engine and "only you can carry them."
3. **The choice:** a single **Offer** prompt (hold to unbuckle the belt). There is **no refuse option**: the story is about Ahan choosing to hand them over knowing the cost. Ahan: "This is not obedience. This is my choice." `surrendered_jewels = true`.
4. **Final cutscene (Ahan not present):** the secret chamber, the machine, the leaders reveal their monster forms. Lines are fixed; see 9.5.

---

### 9.1 Boss: the Drowned Warden (level 5) [STORY]

- **Arena:** a platform of rotten piers that sinks 1 tile every 20 s unless the player stands on a dry plank. Everything else is wet. Hanging chains frame the arena.
- **Element:** Water (his armour and anchor). Counter: Fire, Electric (see warning), Mud. Same: Water. Neutral: Wind.
- **Attacks:**
  1. **Anchor slam:** Sphere class. A held anchor is raised and slammed within 2.5 tiles. Splash 1.5. Pushback 25. Telegraph 0.8 s.
  2. **Chain sweep:** Sword class, reach 2.5 tiles, low. Jump it. 25 + pushback.
  3. **Surge wave:** Bow class. A ground wave across the arena; 25 + pushback; jump or double-stack on a high plank.
- **Chains:** three chains hang from his shoulders. Each is cut by any chakram or katar hit and opens a **4 s damage window** (Neutral-chip rules apply even to counters: 34 per chakram, 50 per katar, so three windows empty one bar).
- **Electric warning:** an Electric chakram damages him but arcs back through the water: the player takes 25 and 0.3 s stun if within 3 tiles and standing on a wet plank. Fire and Mud are the clean answers.
- **End:** at 0 HP the green light goes out and his armour cracks. He becomes a man in a coast-guard coat holding a carved comb. `warden_freed = true`. The next level opens with Ahan carrying him. **No kill.**

### 9.2 Boss: Kaalaketu, the Bell-Priest (level 7) [STORY]

- **Type:** **Void.** All five of his attack types are non-elemental and resolve as Neutral against every element (5.4). The player must dodge.
- **Arena:** the temple courtyard at night, a ring of diyas, hanging bells on stone frames. Falling leaves.
- **Attacks:**
  1. **Bell toll:** a ring-shaped shockwave expands from him along the ground. Jump it. 25 + pushback. Telegraph: the bell swings for 0.6 s.
  2. **Shade hands:** circles flash on the floor; pale hands rise 1 s later. 25 + Stuck 1.0 s (a Stuck + melee hit is still lethal, so this always comes with enough room).
  3. **Ghost-flame scythe:** Sword class, reach 2.5 tiles, 50 (Void). Dodge back.
  4. **Summon shades [phase 3+]:** two weak shades (HP 50, any hit kills).
- **Bells and windows:** he wears chained bells (3, then 4, then 5 per phase). Throwing a chakram of **any** element at a bell shatters it and stuns him for 3 s. While stunned, all hits are Neutral chip: 34 (chakram) or 50 (katar). Four bars of 100.
- **End:** the skull cracks, the horns fall, and he is a weeping priest. He is not killed. Then the **Light a lamp** moment (Level 7 end event).

### 9.3 Scripted duel: Vayun, first meeting (level 8) [STORY]

- **No HP bar.** A "Resonance" ring fills when you land counters. Win condition: land **3 counter-window hits** with the katar. Fail condition: normal hearts.
- **Vayun's attacks:** pata combo (Sword class, 25), dash thrust (telegraph 0.6 s, 50), a storm lightning strike line (1 s telegraph, 50), and a wind gust push. His blade is raw Aadya light and resolves as **Neutral**: every clash gives a 0.5 s counter window.
- **Jewel hum:** each clash makes the belt jewels flash and a single note play (a recurring audio cue).
- **Dialogue (non-interruptible, mid-fight, 3 lines):** he says Ahan's name; he asks where the jewel of Indra was found ("In a vault, of the Parishad."); he asks, "Have you ever wondered why only you can carry five?" Ahan answers "The jewels are only channels." Vayun answers "Yes. That is what I am telling you." `met_vayun = true`.
- **End:** Vayun leaves into the rain. No defeat. Cutscene of Ahan alone on the summit.

### 9.4 Revelation cutscene (level 9) [STORY]

Structure of the cutscene (all in the great hall; Vayun speaks, Ahan mostly listens). Show it as stills with camera motion and minimal animation.

1. Vayun tells the truth in order: his mother Mrinalini discovered the experiments; the highest authorities are monsters in human form; many people were sacrificed; she was hunted and told him everything; the Parishad accused him of murdering her to get the electric jewel; **she is alive and hidden**. `truth_known = true`.
2. A **memory scene** (the night she fled): Mrinalini, young Vayun, the hunters at the door.
3. Ahan accuses him: "You took the jewels. The wells ran dry." Vayun does not deny it. He explains his plan (take the jewels to the tower over the wellspring and unmake the world) and its cost.
4. Vayun tells Ahan the final truth: he is a **human-monster hybrid**, which is why he can carry five jewels. He cuts his palm and hands Ahan the pata. Ahan's blood is dark and shines silver-black in the jewel light; his shadow on the wall is horned. `identity_known = true`.
5. Ahan's reaction (the longest silence in the game): "I do not accept it. I do not accept your plan. I do not forgive what you have done to the villages." Vayun walks toward the tower: "Stop me if you can. And if you cannot, understand why I am doing it."

### 9.5 Final cutscene and ending [STORY]

- Ahan is not in the scene (externally observed, no character's inner thoughts).
- The leaders set the five jewels into the machine, then reveal their true forms (monster designs: tall, hunched, horned, six red eyes).
- Fixed lines (order matters):
  1. **Monster Leader:** "The jewels were never the source of the destruction."
  2. **Another Leader:** "They were only the key."
  3. **Monster Leader:** "Now that we have all five..."
  4. The machine activates.
  5. **Monster Leader:** "Begin the next phase."
- Cut to black. Display: **TO BE CONTINUED.** Do not explain the next phase.
- Note: the original canon line said "bracelets"; in this version it says **jewels**. Change it back only if you restore the bracelets.

---

## 10. Optional: stars and scoring [LATER]

- 3 stars per level: finish, finish without losing a heart, find the hidden item.
- Time and score are not shown during play in version 1.

---

## 11. Audio and feedback hooks [CORE for feel]

- Each element has a distinct sound: crackling fire, splash, whoosh, zap, thick splat.
- Each enemy telegraph plays its element sound.
- Hit-stop (0.05 s) on counters; screen shake on heart loss and bomber explosions.
- [STORY] Audio cues include a chime for jewel pickups, bells for the Autumn Temple and its boss, and a low drone for the council. Each jewel pickup plays its element sound plus the same rising chord, so the belt fills audibly.
- [STORY] The belt hum: a single sustained note on clashes with Vayun (levels 8 and 10).
- [STORY] Ahan has no vocal reactions until level 6 (the first emotional sound is a single breath at the conch).

---
## 12. Balance defaults (JSON-ready)

```json
{
  "hearts": 5,
  "hpPerHeart": 100,
  "damage": {
    "fire": 50, "electric": 50,
    "water": 25, "wind": 25, "mud": 25,
    "void": 25,
    "recoilSame": 25, "backfire": 50
  },
  "stuck": { "seconds": 1.0, "mashReduction": 0.1 },
  "pushbackTiles": 3,
  "invulnerability": { "afterHit": 1.0, "afterRespawn": 2.0 },
  "enemy": { "hp": 100, "shieldHp": 200, "chipChakram": 34, "chipKatar": 50 },
  "chakram": { "cooldown": 0.5, "speedTilesPerSec": 18, "mudCharges": 3, "mudRechargeSec": 8.0 },
  "katar": { "rangeTiles": 1.5, "swingSec": 0.25, "cooldownSec": 0.4, "lungeTiles": 0.5 },
  "arrow": { "speedTilesPerSec": 14 },
  "telegraph": { "minSec": 0.4, "projectileVisibleSec": 0.6 },
  "bomber": { "speedMult": 1.3, "triggerTiles": 3, "fuseSec": 1.5, "blastTiles": 2.5 },
  "sphere": { "lobTiles": 4, "splashTiles": 1.5, "slamTiles": 2.5 },
  "backfireRadiusTiles": 4,
  "recoilRadiusTiles": 2,

  "colors": {
    "fire": "#FF5A1F", "water": "#1F6BFF", "wind": "#8FE8C4",
    "electric": "#FFD21F", "mud": "#C98A45", "void": "#C8A6FF"
  },

  "jewels": {
    "order": ["fire", "water", "wind", "electric", "mud"],
    "carriedAtLevel": { "1": ["fire"], "2": ["fire", "water"], "3": ["fire", "water", "wind"], "4": ["fire", "water", "wind", "electric", "mud"] },
    "empowerment": { "enabled": false, "mudChargesBonus": 1, "mudRechargeSec": 6.0 }
  },

  "bosses": {
    "drowned_warden": {
      "element": "water", "bars": 3, "hpPerBar": 100,
      "chains": 3, "chainWindowSec": 4.0,
      "anchorSlam": { "telegraphSec": 0.8, "slamTiles": 2.5, "splashTiles": 1.5, "damage": 25 },
      "chainSweep": { "reachTiles": 2.5, "damage": 25 },
      "surgeWave": { "damage": 25 },
      "arena": { "sinkTilesPerInterval": 1, "sinkIntervalSec": 20 },
      "electricSelfArcTiles": 3, "electricSelfArcDamage": 25
    },
    "kaalaketu": {
      "element": "void", "bars": 4, "hpPerBar": 100,
      "bellsPerPhase": [3, 4, 5, 5], "bellStunSec": 3.0,
      "bellToll": { "telegraphSec": 0.6, "damage": 25 },
      "shadeHands": { "telegraphSec": 1.0, "damage": 25, "stuckSec": 1.0 },
      "scythe": { "reachTiles": 2.5, "damage": 50 },
      "shades": { "hp": 50, "count": 2 }
    },
    "vayun_duel": {
      "element": "void", "counterWindowsToWin": 3, "counterWindowSec": 0.5,
      "dashThrust": { "telegraphSec": 0.6, "damage": 50 },
      "combo": { "damage": 25 },
      "lightningLine": { "telegraphSec": 1.0, "damage": 50 }
    },
    "vayun_final": {
      "phases": ["void", "fire", "water", "wind", "electric", "mud_convergence"],
      "bars": 6, "hpPerBar": 100,
      "pancha_pata": { "telegraphSec": 0.6, "swingOrder": ["fire", "water", "wind", "electric", "mud"] },
      "keepHeartsAtStart": true, "nonLethalEnding": true
    }
  },

  "story": {
    "flags": ["order_received", "jewel_fire", "jewel_water", "jewel_wind", "jewel_electric", "jewel_mud",
              "saw_facility", "read_tag_date", "warden_freed", "heard_conch", "lit_lamp",
              "met_vayun", "truth_known", "identity_known", "surrendered_jewels"],
    "holdToTakeSec": 1.5,
    "offerHoldSec": 2.0
  }
}
```

---

## 13. Test checklist

**Automated (unit tests):**

- [ ] 25 matrix cells return the expected code.
- [ ] Each of the 5 contests applies the right effect for C, S, N and B (20 cases).
- [ ] Damage table: each element deals the right damage and status.
- [ ] Stuck + melee = lethal. Stuck + chakram still works.
- [ ] Heart HP reaching 0 removes a heart and respawns at the checkpoint.
- [ ] Bomber: counter at range = harmless; inside blast = pushback only.
- [ ] Mud charges: 3 max, recharge, never go negative.

**Automated, story layer [STORY]:**

- [ ] Void attacks resolve as Neutral against all five player elements.
- [ ] A Mud wall absorbs exactly one Void projectile.
- [ ] Every elemental enemy has exactly one element (data validation fails if an enemy lists two).
- [ ] The jewel belt fills in the order fire, water, wind, electric+mud, and never loses a jewel on respawn.
- [ ] No boss can be killed: each boss death path leads to a cutscene, never to a "defeated" state that removes it permanently from the story.
- [ ] The final-fight ending has no kill prompt and accepts no input.
- [ ] Spoiler flags: text containing "monster" or "hybrid" is not shown while `truth_known` is false.
- [ ] Electric chakram in the Warden arena: the arc damage and stun apply only to a player on a wet plank within 3 tiles.
- [ ] Drowned Warden chains: cutting a chain opens exactly one 4 s damage window.

**Manual (playtest):**

- [ ] Every enemy telegraph is readable in under half a second.
- [ ] No death feels unavoidable.
- [ ] Each level can be finished with a different element mix.
- [ ] [STORY] The level 4 facility is unsettling without being gory.
- [ ] [STORY] A first-time player does not guess the reveals before level 9 but, on a replay, finds the clues fair.
- [ ] [STORY] Ahan's lack of emotion reads as a character, not as a missing animation.

---


---

## 14. Assumptions to confirm

1. **Neutral (N) in contest 1:** both pass through and each can still hit its target. Chip damage on a neutral hit to an enemy body is **34** (chakram) and **50** (katar).
2. **Same (S):** the enemy dies and the player takes **25** recoil.
3. **Electric vs Fire / Wind ("no damage"):** treated as **Neutral** (pass through).
4. **Wind bomber:** pushback 25, like water.
5. **Stuck:** the player can still throw chakram, so stuck + katar is counterable.
6. **Sphere:** near to mid range (hold-and-slam, or short lob), not a long-range shot.
7. **Spikes, lava and pits:** lethal (lose a heart).
8. **Backfire:** 50 damage, only if within 4 tiles of the collision.
9. **Mud:** limited to 3 charges to prevent spamming.
10. **Special boss weapon:** left open on purpose.

### Added by the story revision

11. **All five elements from level 1:** the story says everyone has the equal gift, so the player starts with all five. Jewels are goals and an optional later empowerment, not unlocks. If you prefer unlock-by-jewel, level 1 must be rewritten around Fire only.
12. **Electric color:** changed to golden yellow to match the story art. Tell me if you want white back.
13. **Void type:** monsters and Vayun's raw blade resolve as Neutral against everything. This keeps Kaalaketu and the duel fair without new matrix rows.
14. **Vayun's duel (level 8) has no damage bar:** only three counter windows. If you want a health bar, set it to 3 bars and keep the dialogue.
15. **Boss deaths are knockouts:** the Warden becomes Arinjay, Kaalaketu becomes the priest, Vayun kneels. Nobody dies.
16. **Facility enemies:** the level 4 casters in the facility are brass automata, not Parishad soldiers, so Ahan never fights the government he serves.
17. **Single offer prompt:** the surrender has no refuse option. It is deliberate: the choice is the story.
18. **Chakra-Mukhya burns out after 12 s** of fighting to respect the Law of One Current.
19. **Level 6 carry segment:** Ahan moves at 0.9x while carrying Arinjay. Remove if it feels like a chore.
