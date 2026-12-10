#pragma once

#include <SDL3/SDL.h>
#include <vector>

#include "Game/Campaign/LevelFile.hpp"
#include "Game/Art/Animation.hpp"

class Camera;
class CombatAudio;
class Input;
class Player;
class Renderer;
class TileMap;

class Battle {
public:
    void Load(std::span<const EnemySpawn> spawns, bool fortress = false, const Chapter* chapter = nullptr);
    void ReadInput(const Input& input);
    void Update(float dt, Player& player, const TileMap& map, float wind = 0.0f,
                bool meleeAllowed = true);
    void Render(Renderer& renderer, const Camera& camera, const Player& player, float zoom = 1.0f) const;
    void SetEffectSprites(const Art::EffectSprites* set) { effectSprites = set; }
    void SetAudio(CombatAudio* engine) { audio = engine; }
    bool BossStanding() const;
    bool PillarsSolved() const;
    struct Crate { SDL_FRect box; int reward; float brokenAt = -1; };
    void ScatterCrates(const std::vector<LevelPoint>& sites);
    const std::vector<Crate>& Crates() const { return crates; }
    int Coins() const { return coins; }
    float Time() const { return visualTime; }
    void RefillMud() { mudCharges = 3; }

private:
    bool BreakCrate(const SDL_FRect& attack);
    std::vector<Crate> crates;
    int coins = 0;
    struct Enemy {
        SDL_FRect box;
        EnemyKind kind;
        std::optional<Element> element;
        float home;
        int hp = 100;
        int phase = 0;
        int attack = 0;
        float cooldown = 0.8f;
        float windup = 0.0f;
        float opening = 0.0f;
        float strikeX = 0.0f;
        int seals = 0;
        float actionTime = 0.0f;
        Art::WeaponEffect actionArt = Art::WeaponEffect::Orb;
        float hurtTime = 0.0f;
        float defeatTime = 0.0f;
        bool moving = false;
        bool right = false;
        bool severed = false;
        int burnTicks = 0;
        float nextBurn = 0.0f;
        float mudTime = 0.0f;
        float stunTime = 0.0f;
        float pushX = 0.0f;
        float pushY = 0.0f;
        bool displaced = false;
    };
    struct Shot {
        SDL_FRect box;
        float vx;
        float vy;
        std::optional<Element> element;
        int damage;
        bool friendly;
        bool alive = true;
        Art::WeaponEffect weapon = Art::WeaponEffect::Orb;
        SDL_FRect previousBox{};
        bool firstStep = true;
    };

    void UpdateEnemy(Enemy& enemy, float dt, Player& player, const TileMap& map);
    void Attack(Enemy& enemy, Player& player, const TileMap& map);
    void StepShots(float dt, Player& player, const TileMap& map, float wind);
    void Strike(Player& player, Element element, const TileMap& map);
    void HitEnemy(Enemy& enemy, bool melee, Element element, Player& player, const TileMap& map);
    void StepEnemyStatus(Enemy& enemy, float dt, const TileMap& map);
    void HitPlayer(Player& player, int damage, SDL_FPoint source, std::optional<Element> element, const TileMap& map);
    void AddSpill(SDL_FPoint at, Element element, bool friendly, const TileMap& map);
    void ArcFrom(Enemy& source, const TileMap& map);
    void Flash(Outcome outcome, SDL_FPoint at);
    void PlayClash(std::optional<Element> enemy, Element player, Outcome outcome);
    void AddImpact(SDL_FPoint at, Art::ImpactStyle style, SDL_Color color, bool right = true,
                   std::optional<Element> bombElement = std::nullopt,
                   std::optional<Art::OrderedReaction> reaction = std::nullopt);
    struct Impact {
        SDL_FPoint at;
        SDL_Color color;
        Art::ImpactStyle style;
        bool right;
        float age = 0.0f;
        std::optional<Element> bombElement;
        std::optional<Art::OrderedReaction> reaction;
    };

    std::vector<Enemy> enemies;
    std::vector<Shot> shots;
    std::vector<Impact> impacts;
    struct Spill { SDL_FPoint floor; Element element; bool friendly; float remaining; };
    struct Arc { SDL_FPoint from, to; float remaining; };
    std::vector<Spill> spills;
    std::vector<Arc> arcs;
    float visualTime = 0.0f;
    float soundCooldown = 0.0f;
    const Art::EffectSprites* effectSprites = nullptr;
    CombatAudio* audio = nullptr;
    Element selected = Element::Fire;
    int mudCharges = 3;
    int pillar = 5;
    bool throwPressed = false;
    bool strikePressed = false;
    float throwCooldown = 0.0f;
    float strikeCooldown = 0.0f;
    float outcomeTime = 0.0f;
    Outcome lastOutcome = Outcome::Neutral;
};
