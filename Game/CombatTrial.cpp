#include "Game/CombatTrial.hpp"
#include "Game/Art/Animation.hpp"

#include <algorithm>
#include <cmath>

#include "Engine/Input/Input.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Levels/TileMap.hpp"
#include "Game/Player/Player.hpp"

namespace {
constexpr Element elements[] = {Element::Fire, Element::Water, Element::Wind, Element::Electric, Element::Mud};
constexpr SDL_Keycode selectionKeys[] = {SDLK_1, SDLK_2, SDLK_3, SDLK_4, SDLK_5};
constexpr SDL_Color elementColors[] = {
    {255, 90, 31, 255}, {31, 107, 255, 255}, {143, 232, 196, 255},
    {255, 210, 31, 255}, {201, 138, 69, 255},
};
constexpr SDL_Color outcomeColors[] = {
    {90, 240, 135, 255}, {245, 175, 70, 255}, {180, 190, 220, 255}, {245, 65, 82, 255},
};
constexpr const char* outcomeLabels[] = {"COUNTER", "SAME", "NEUTRAL", "BACKFIRE"};
constexpr float shotSize = 20.0f;

float CenterX(const SDL_FRect& box) { return box.x + box.w * 0.5f; }
float CenterY(const SDL_FRect& box) { return box.y + box.h * 0.5f; }

SDL_FRect ShotBox(const SDL_FRect& origin, float direction) {
    const float edge = direction > 0.0f ? origin.x + origin.w : origin.x - shotSize;
    return {edge, CenterY(origin) - shotSize * 0.5f, shotSize, shotSize};
}

bool WithinTiles(const SDL_FRect& box, float x, float y, float tiles) {
    return std::hypot(CenterX(box) - x, CenterY(box) - y) <= tiles * TileMap::TileSize;
}

void Draw(Renderer& renderer, const SDL_FRect& box, SDL_Color color) {
    renderer.DrawRect(box, color.r, color.g, color.b, color.a);
}

SDL_FRect ScreenBox(SDL_FRect box, const Camera& camera) {
    box.x -= camera.x;
    box.y -= camera.y;
    return box;
}
}

void CombatTrial::ReadInput(const Input& input) {
    for (std::size_t i = 0; i < std::size(elements); ++i) {
        if (input.IsKeyPressed(selectionKeys[i])) {
            selected = elements[i];
        }
    }
    throwRequested |= input.IsKeyPressed(SDLK_J);
    changeTargetRequested |= input.IsKeyPressed(SDLK_TAB);
    resetRequested |= input.IsKeyPressed(SDLK_R);
}

void CombatTrial::Update(float dt, Player& player, const TileMap& map) {
    visualTime += dt;
    if (resetRequested || changeTargetRequested) {
        if (changeTargetRequested) {
            targetElement = elements[(static_cast<std::size_t>(targetElement) + 1) % std::size(elements)];
        }
        targetHp = 100;
        shotTimer = 0.0f;
        targetShotTimer = 1.4f;
        targetRecovery = 0.0f;
        outcomeTimer = 0.0f;
        projectiles.clear();
        contacts.clear();
        if (resetRequested) {
            player.Restart();
        }
        resetRequested = changeTargetRequested = false;
    }

    for (auto& contact : contacts) contact.age += dt;
    std::erase_if(contacts, [](const Contact& contact) {
        return contact.age >= Art::ImpactLifetime(contact.style);
    });
    shotTimer -= dt;
    targetShotTimer -= dt;
    targetRecovery = std::max(0.0f, targetRecovery - dt);
    outcomeTimer -= dt;
    const auto& playerBox = player.GetRect();
    if (const auto release = player.TakeThrow()) {
        const float direction = release->right ? 1.0f : -1.0f;
        projectiles.push_back({{release->hand.x - 10.0f, release->hand.y - 10.0f, 20.0f, 20.0f},
                               720.0f * direction, release->element, true});
    }
    if (throwRequested && shotTimer <= 0.0f && player.BeginThrow(selected)) shotTimer = 0.34f;
    throwRequested = false;

    if (targetHp > 0 && targetShotTimer <= 0.0f && WithinTiles(playerBox, CenterX(target), CenterY(target), 10.0f)) {
        const float direction = CenterX(playerBox) < CenterX(target) ? -1.0f : 1.0f;
        projectiles.push_back({ShotBox(target, direction), 360.0f * direction, targetElement, false});
        targetShotTimer = 1.4f;
        targetRecovery = 0.28f;
    }

    for (auto& projectile : projectiles) {
        projectile.previousBox = projectile.box;
        projectile.box.x += projectile.velocity * dt;
        const bool hitTerrain = map.Touches(projectile.box, Tile::Solid);
        if (hitTerrain)
            contacts.push_back({{CenterX(projectile.box), CenterY(projectile.box)}, projectile.element});
        projectile.alive = !hitTerrain && projectile.box.x >= 0.0f && projectile.box.x < map.PixelWidth();
    }

    ResolveProjectiles(player);
    for (auto& projectile : projectiles) {
        if (projectile.alive) {
            ResolveBodyHit(projectile, player);
        }
    }
    for (auto& projectile : projectiles) projectile.firstStep = false;
    std::erase_if(projectiles, [](const Projectile& projectile) { return !projectile.alive; });
}

void CombatTrial::ResolveProjectiles(Player& player) {
    for (auto& shot : projectiles) {
        if (!shot.fromPlayer || !shot.alive) {
            continue;
        }
        for (auto& incoming : projectiles) {
            if (incoming.fromPlayer || !incoming.alive ||
                !SDL_HasRectIntersectionFloat(&shot.box, &incoming.box)) {
                continue;
            }

            const auto outcome = ResolveElementContest(incoming.element, shot.element);
            if (outcome == Outcome::Neutral && !shot.firstStep && !incoming.firstStep &&
                SDL_HasRectIntersectionFloat(&shot.previousBox, &incoming.previousBox)) continue;
            RecordOutcome(outcome);
            const float x = (CenterX(shot.box) + CenterX(incoming.box)) * 0.5f;
            const float y = (CenterY(shot.box) + CenterY(incoming.box)) * 0.5f;
            const auto style = Art::CombinationStyle(incoming.element, shot.element);
            const bool right = shot.velocity > 0.0f;
            std::optional<Art::OrderedReaction> reaction;
            if (incoming.element)
                reaction = Art::OrderedReaction{shot.element, *incoming.element, right, incoming.velocity > 0.0f};
            contacts.push_back({{x, y}, shot.element, 0.0f, reaction, style, right});
            if (outcome == Outcome::Neutral) continue;

            shot.alive = false;
            incoming.alive = outcome == Outcome::Backfire;
            if (outcome == Outcome::Same && WithinTiles(player.GetRect(), x, y, 2.0f)) {
                player.TakeDamage(25, x);
            } else if (outcome == Outcome::Backfire && WithinTiles(player.GetRect(), x, y, 4.0f)) {
                player.TakeDamage(50, x);
            }
            break;
        }
    }
}

void CombatTrial::ResolveBodyHit(Projectile& projectile, Player& player) {
    if (!projectile.fromPlayer) {
        if (SDL_HasRectIntersectionFloat(&projectile.box, &player.GetRect())) {
            contacts.push_back({{CenterX(projectile.box), CenterY(projectile.box)}, projectile.element});
            player.TakeDamage(50, CenterX(projectile.box));
            projectile.alive = false;
        }
        return;
    }
    if (targetHp <= 0 || !SDL_HasRectIntersectionFloat(&projectile.box, &target)) {
        return;
    }

    projectile.alive = false;
    const auto outcome = ResolveElementContest(targetElement, projectile.element);
    RecordOutcome(outcome);
    contacts.push_back({{CenterX(target), CenterY(target)}, projectile.element});
    switch (outcome) {
        case Outcome::Counter:
            targetHp = 0;
            break;
        case Outcome::Same:
            targetHp = 0;
            player.TakeDamage(25, CenterX(target));
            break;
        case Outcome::Neutral:
            targetHp = std::max(0, targetHp - 34);
            break;
        case Outcome::Backfire:
            player.TakeDamage(50, CenterX(target));
            break;
    }
}

void CombatTrial::RecordOutcome(Outcome outcome) {
    lastOutcome = outcome;
    outcomeTimer = 1.0f;
}

void CombatTrial::Render(Renderer& renderer, const Camera& camera, const Player& player) const {
    if (targetHp > 0) {
        const bool windingUp = targetShotTimer > 0.0f && targetShotTimer < 0.48f;
        const auto motion = targetRecovery > 0.0f ? Art::Motion::BowLoose
            : windingUp ? Art::Motion::BowDraw : Art::Motion::Idle;
        const float progress = 1.0f - (targetRecovery > 0.0f ? targetRecovery / 0.28f : targetShotTimer / 0.48f);
        Art::DrawFigure(renderer, camera, target, Art::Figure::Archer,
                        {motion, visualTime, progress, player.GetRect().x > target.x},
                        elementColors[static_cast<std::size_t>(targetElement)], targetElement);
        Draw(renderer, ScreenBox({target.x, target.y - 12.0f, target.w * targetHp / 100.0f, 5.0f}, camera),
             {245, 130, 145, 255});
    }
    for (const auto& contact : contacts) {
        const auto seed = static_cast<unsigned>(std::max(0.0f, contact.at.x));
        if (contact.reaction)
            Art::DrawOrderedReaction(renderer, camera, contact.at, *contact.reaction, contact.age, seed, effectSprites);
        else
            Art::DrawImpact(renderer, camera, contact.at, contact.style, contact.age,
                            elementColors[static_cast<unsigned>(contact.element)], seed, contact.right, effectSprites);
    }
    for (const auto& shot : projectiles) {
        Art::DrawProjectile(renderer, camera, shot.box, shot.velocity, visualTime, shot.element, shot.fromPlayer, effectSprites, Art::WeaponEffect::Arrow);
    }

    for (std::size_t i = 0; i < std::size(elements); ++i) {
        const float x = 20.0f + static_cast<float>(i) * 32.0f;
        if (elements[i] == selected) {
            Draw(renderer, {x - 3.0f, 17.0f, 30.0f, 30.0f}, {245, 245, 250, 255});
        }
        Draw(renderer, {x, 20.0f, 24.0f, 24.0f}, elementColors[i]);
    }

    const auto& health = player.GetHealth();
    for (int i = 0; i < Health::MaxHearts; ++i) {
        const float x = 20.0f + static_cast<float>(i) * 32.0f;
        Draw(renderer, {x, 55.0f, 24.0f, 8.0f}, {47, 32, 50, 255});
        if (i < health.hearts) {
            const float fill = i == health.hearts - 1 ? health.hp / 100.0f : 1.0f;
            Draw(renderer, {x, 55.0f, 24.0f * fill, 8.0f}, {238, 88, 108, 255});
        }
    }

    SDL_Renderer* raw = renderer.GetSDLRenderer();
    SDL_SetRenderDrawColor(raw, 220, 225, 243, 255);
    SDL_RenderDebugText(raw, 20.0f, 74.0f, "1-5 Element   J Throw   Tab Change target   R Reset");
    if (outcomeTimer > 0.0f) {
        const auto index = static_cast<std::size_t>(lastOutcome);
        const auto color = outcomeColors[index];
        SDL_SetRenderDrawColor(raw, color.r, color.g, color.b, color.a);
        SDL_RenderDebugText(raw, 20.0f, 94.0f, outcomeLabels[index]);
    }
    if (health.IsDead()) {
        SDL_SetRenderDrawColor(raw, 245, 130, 145, 255);
        SDL_RenderDebugText(raw, 20.0f, 114.0f, "Out of hearts. Press R to restart.");
    }
}
