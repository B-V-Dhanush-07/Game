#pragma once

#include <SDL3/SDL.h>
#include <vector>

#include "Game/Campaign/Chapter.hpp"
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
    void SetAudio(CombatAudio* engine) { audio = engine; }
    bool BossStanding() const;
    bool PillarsSolved() const;
    void RefillMud() { mudCharges = 3; }

private:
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
        float hurtTime = 0.0f;
        float defeatTime = 0.0f;
        bool moving = false;
        bool right = false;
        bool severed = false;
    };
    struct Shot {
        SDL_FRect box;
        float vx;
        float vy;
        std::optional<Element> element;
        int damage;
        bool friendly;
        bool alive = true;
    };

    void UpdateEnemy(Enemy& enemy, float dt, Player& player, const TileMap& map);
    void Attack(Enemy& enemy, Player& player);
    void StepShots(float dt, Player& player, const TileMap& map, float wind);
    void Strike(Player& player);
    void HitEnemy(Enemy& enemy, bool melee, Element element, Player& player);
    void Flash(Outcome outcome, SDL_FPoint at);
    void PlayClash(std::optional<Element> enemy, Element player, Outcome outcome);
    void AddImpact(SDL_FPoint at, Art::ImpactStyle style, SDL_Color color, bool right = true);
    struct Impact {
        SDL_FPoint at;
        SDL_Color color;
        Art::ImpactStyle style;
        bool right;
        float age = 0.0f;
    };

    std::vector<Enemy> enemies;
    std::vector<Shot> shots;
    std::vector<Impact> impacts;
    float visualTime = 0.0f;
    float soundCooldown = 0.0f;
    CombatAudio* audio = nullptr;
    Element selected = Element::Fire;
    int mudCharges = 3;
    int pillar = 5;
    bool throwPressed = false;
    bool strikePressed = false;
    float throwCooldown = 0.0f;
    float strikeCooldown = 0.0f;
    float swing = 0.0f;
    Element swingElement = Element::Fire;
    float outcomeTime = 0.0f;
    Outcome lastOutcome = Outcome::Neutral;
};
