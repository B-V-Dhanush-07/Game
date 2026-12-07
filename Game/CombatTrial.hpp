#pragma once

#include <SDL3/SDL.h>
#include <vector>

#include "Game/Elements.hpp"

class Camera;
class Input;
class Player;
class Renderer;
class TileMap;

class CombatTrial {
public:
    void ReadInput(const Input& input);
    void Update(float dt, Player& player, const TileMap& map);
    void Render(Renderer& renderer, const Camera& camera, const Player& player) const;

private:
    struct Projectile {
        SDL_FRect box;
        float velocity;
        Element element;
        bool fromPlayer;
        bool alive = true;
    };

    void ResolveProjectiles(Player& player);
    void ResolveBodyHit(Projectile& projectile, Player& player);
    void RecordOutcome(Outcome outcome);

    static constexpr SDL_FRect target{464.0f, 550.0f, 46.0f, 90.0f};
    std::vector<Projectile> projectiles;
    Element selected = Element::Fire;
    Element targetElement = Element::Fire;
    int targetHp = 100;
    float visualTime = 0.0f;
    float shotTimer = 0.0f;
    float targetShotTimer = 1.4f;
    float outcomeTimer = 0.0f;
    Outcome lastOutcome = Outcome::Neutral;
    bool throwRequested = false;
    bool changeTargetRequested = false;
    bool resetRequested = false;
};
