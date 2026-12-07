#include "Game/Campaign/Battle.hpp"

#include <algorithm>
#include <cmath>

#include "Engine/Input/Input.hpp"
#include "Game/Campaign/Draw.hpp"
#include "Game/Campaign/CombatAudio.hpp"
#include "Game/Art/Animation.hpp"
#include "Game/Levels/TileMap.hpp"
#include "Game/Player/Player.hpp"

namespace {
using namespace CampaignDraw;
using enum EnemyKind;

constexpr SDL_FRect Pillar(int index) {
    return {static_cast<float>((30 + index) * TileMap::TileSize + 12), 554.0f, 24.0f, 86.0f};
}

bool IsBoss(EnemyKind kind) { return kind >= Warden; }

float Distance(const SDL_FRect& a, const SDL_FRect& b) {
    return std::hypot(MidX(a) - MidX(b), MidY(a) - MidY(b));
}

SDL_FRect SwingBox(const Player& player) {
    const auto& box = player.GetRect();
    constexpr float reach = 96.0f;
    return {player.IsFacingRight() ? MidX(box) : MidX(box) - reach, box.y + 12.0f, reach, box.h - 24.0f};
}

bool RetributionRange(const SDL_FRect& player, const SDL_FRect& shot, float tiles) {
    return Distance(player, shot) <= tiles * TileMap::TileSize;
}
}

void Battle::Load(std::span<const EnemySpawn> spawns, bool fortress, const Chapter* chapter) {
    pillar = fortress ? 0 : 5;
    enemies.clear();
    shots.clear();
    impacts.clear();
    visualTime = 0.0f;
    soundCooldown = 0.0f;
    mudCharges = 3;
    throwPressed = strikePressed = false;
    throwCooldown = strikeCooldown = swing = outcomeTime = 0.0f;
    for (const auto& spawn : spawns) {
        const float size = IsBoss(spawn.kind) ? 122.0f : 74.0f;
        const float x = spawn.column * TileMap::TileSize + 5.0f;
        const int row = spawn.floor >= 0 ? spawn.floor : chapter ? ChapterSurface(*chapter, spawn.column) : FloorRow;
        Enemy enemy{{x, row * TileMap::TileSize - size, size * 0.68f, size},
                    spawn.kind, spawn.element, x};
        if (spawn.kind == BellPriest) enemy.seals = 3;
        if (spawn.kind == Warden) enemy.seals = 3;
        if (spawn.kind == Duelist) enemy.hp = 3;
        enemies.push_back(enemy);
    }
}

bool Battle::BossStanding() const {
    return std::any_of(enemies.begin(), enemies.end(), [](const Enemy& enemy) {
        return enemy.hp > 0 && IsBoss(enemy.kind);
    });
}

bool Battle::PillarsSolved() const { return pillar >= 5; }

void Battle::ReadInput(const Input& input) {
    constexpr SDL_Keycode keys[] = {SDLK_1, SDLK_2, SDLK_3, SDLK_4, SDLK_5};
    for (unsigned i = 0; i < std::size(keys); ++i) {
        if (input.IsKeyPressed(keys[i])) selected = static_cast<Element>(i);
    }
    throwPressed |= input.IsKeyPressed(SDLK_J);
    strikePressed |= input.IsKeyPressed(SDLK_K);
}

void Battle::Update(float dt, Player& player, const TileMap& map, float wind, bool meleeAllowed) {
    visualTime += dt;
    soundCooldown -= dt;
    for (auto& impact : impacts) impact.age += dt;
    std::erase_if(impacts, [](const Impact& impact) { return impact.age >= Art::ImpactLifetime(impact.style); });
    throwCooldown -= dt;
    strikeCooldown -= dt;
    swing -= dt;
    outcomeTime -= dt;
    if (player.GetHealth().IsDead()) {
        throwPressed = strikePressed = false;
        return;
    }
    if (throwPressed && throwCooldown <= 0.0f && (selected != Element::Mud || mudCharges > 0)) {
        const auto& box = player.GetRect();
        const float dir = player.IsFacingRight() ? 1.0f : -1.0f;
        shots.push_back({{MidX(box) + dir * 30.0f - 10.0f, MidY(box) - 10.0f, 20.0f, 20.0f},
                         690.0f * dir, 0.0f, selected, 0, true});
        if (selected == Element::Mud) --mudCharges;
        throwCooldown = 0.26f;
        player.PlayAttack(Art::Motion::Throw);
        if (audio) audio->Cast(selected, false);
    }
    if (strikePressed && strikeCooldown <= 0.0f && meleeAllowed) {
        Strike(player);
        strikeCooldown = 0.24f;
        swing = 0.23f;
        swingElement = selected;
        player.PlayAttack(Art::Motion::Strike);
        if (audio && soundCooldown <= 0.0f) audio->Cast(selected, false, true);
    }
    throwPressed = strikePressed = false;

    for (auto& enemy : enemies) {
        UpdateEnemy(enemy, dt, player, map);
    }
    StepShots(dt, player, map, wind);
}

void Battle::UpdateEnemy(Enemy& enemy, float dt, Player& player, const TileMap& map) {
    enemy.moving = false;
    enemy.actionTime = std::max(0.0f, enemy.actionTime - dt);
    enemy.hurtTime = std::max(0.0f, enemy.hurtTime - dt);
    if (enemy.hp <= 0) {
        enemy.defeatTime += dt;
        return;
    }
    const auto& target = player.GetRect();
    const float dx = MidX(target) - MidX(enemy.box);
    const float dy = MidY(target) - MidY(enemy.box);
    if (enemy.windup <= 0.0f && enemy.actionTime <= 0.0f) enemy.right = dx > 0.0f;
    if (std::abs(dx) > 700.0f || std::abs(dy) > 350.0f) {
        enemy.windup = 0.0f;
        return;
    }
    if (enemy.opening > 0.0f) {
        enemy.opening -= dt;
        return;
    }
    if (enemy.windup > 0.0f) {
        enemy.windup -= dt;
        if (enemy.windup <= 0.0f) Attack(enemy, player);
        return;
    }
    enemy.cooldown -= dt;
    const bool mover = enemy.kind == Blade || enemy.kind == Bomber || enemy.kind == Shield ||
                       enemy.kind == Duelist || enemy.kind == TowerBoss;
    const bool needsMelee = mover && (enemy.kind != TowerBoss || enemy.phase == 0);
    const float range = enemy.kind == Duelist ? 106.0f : 98.0f;

    if (needsMelee && (std::abs(dx) > range || std::abs(dy) > 94.0f)) {
        const float speed = enemy.kind == Bomber ? 235.0f : 112.0f;
        auto next = enemy.box;
        next.x = std::clamp(next.x + std::copysign(speed * dt, dx), enemy.home - 270.0f, enemy.home + 270.0f);
        const int foot = static_cast<int>(MidX(next) / TileMap::TileSize);
        const int footRow = static_cast<int>(std::lround((next.y + next.h) / TileMap::TileSize));
        if (map.IsSolid(foot, footRow) && !map.Touches(next, Tile::Solid)) {
            enemy.moving = std::abs(next.x - enemy.box.x) > 0.01f;
            enemy.box = next;
        }
    }
    if (enemy.cooldown <= 0.0f && (!needsMelee || (std::abs(dx) <= range && std::abs(dy) < 100.0f))) {
        if (enemy.kind == TowerBoss && enemy.phase == 6)
            enemy.element = static_cast<Element>(enemy.attack % 5);
        enemy.strikeX = MidX(target);
        enemy.windup = IsBoss(enemy.kind) ? 0.8f : 0.46f;
    }
}

void Battle::Attack(Enemy& enemy, Player& player) {
    if (audio) audio->Cast(enemy.element, true, enemy.kind == Blade);
    const auto& target = player.GetRect();
    const float dir = MidX(target) < MidX(enemy.box) ? -1.0f : 1.0f;
    enemy.actionTime = 0.28f;
    enemy.cooldown = IsBoss(enemy.kind) ? 0.7f : 1.45f;
    const int pattern = enemy.attack++ % 3;
    const bool sword = enemy.kind == Blade || enemy.kind == Shield || enemy.kind == Bomber ||
                       enemy.kind == Duelist || (enemy.kind == TowerBoss && enemy.phase == 0);
    if (enemy.kind == Duelist && pattern == 2) {
        const SDL_FRect zone{enemy.strikeX - 36.0f, 280.0f, 72.0f, 360.0f};
        if (SDL_HasRectIntersectionFloat(&zone, &target)) player.TakeDamage(50, MidX(zone));
        return;
    }
    if (sword) {
        if (Distance(enemy.box, target) < 109.0f) {
            player.TakeDamage(enemy.kind == Bomber ? 75 : 25, MidX(enemy.box));
        }
        if (enemy.kind == Bomber) {
            enemy.hp = 0;
            AddImpact({MidX(enemy.box), MidY(enemy.box)}, Art::ImpactStyle::Fire, Color(enemy.element));
        }
        return;
    }

    if (enemy.kind == Warden && pattern == 1) {
        const SDL_FRect sweep{dir < 0.0f ? MidX(enemy.box) - 160.0f : MidX(enemy.box),
                             587.0f, 160.0f, 53.0f};
        if (SDL_HasRectIntersectionFloat(&sweep, &target)) player.TakeDamage(25, MidX(enemy.box));
        return;
    }
    if ((enemy.kind == BellPriest || enemy.kind == TowerBoss || enemy.kind == Warden) &&
        ((enemy.kind != Warden && pattern == 1) || (enemy.kind == Warden && pattern == 2))) {
        const SDL_FRect zone{enemy.strikeX - 40.0f, 270.0f, 80.0f, 370.0f};
        if (SDL_HasRectIntersectionFloat(&zone, &target)) player.TakeDamage(50, MidX(zone));
        return;
    }
    const float x = MidX(enemy.box);
    const float y = IsBoss(enemy.kind) && pattern == 0 ? 606.0f : MidY(enemy.box);
    const float speed = enemy.kind == Caster ? 260.0f : 370.0f;
    const float vy = enemy.kind == Caster
        ? std::clamp((MidY(target) - y) * 1.3f, -250.0f, 250.0f) : 0.0f;
    shots.push_back({{x - 11.0f, y - 11.0f, 22.0f, 22.0f}, dir * speed, vy,
                     enemy.element, IsBoss(enemy.kind) ? 35 : 50, false});
    if (enemy.kind == TowerBoss && enemy.phase >= 5 && pattern == 2) {
        shots.push_back({{x - 11.0f, y - 54.0f, 22.0f, 22.0f}, dir * speed, -80.0f,
                         enemy.element, 35, false});
    }
}

void Battle::StepShots(float dt, Player& player, const TileMap& map, float wind) {
    for (auto& shot : shots) {
        if (!shot.alive) continue;
        shot.box.x += (shot.vx + wind) * dt;
        shot.box.y += shot.vy * dt;
        const bool hitTerrain = map.Touches(shot.box, Tile::Solid);
        if (hitTerrain)
            AddImpact({MidX(shot.box), MidY(shot.box)}, Art::StyleFor(shot.element), Color(shot.element), shot.vx > 0.0f);
        shot.alive = !hitTerrain && shot.box.x >= 0.0f && shot.box.x < map.PixelWidth() &&
                     shot.box.y > -64.0f && shot.box.y < map.PixelHeight();
    }

    for (auto& thrown : shots) {
        if (!thrown.friendly || !thrown.alive) continue;
        for (auto& incoming : shots) {
            if (!incoming.alive || incoming.friendly ||
                !SDL_HasRectIntersectionFloat(&thrown.box, &incoming.box)) continue;
            const auto outcome = ResolveElementContest(incoming.element, thrown.element);
            PlayClash(incoming.element, *thrown.element, outcome);
            Flash(outcome, {MidX(thrown.box), MidY(thrown.box)});
            if (outcome == Outcome::Neutral) continue;
            const bool steam = (incoming.element == Element::Fire && thrown.element == Element::Water) ||
                               (incoming.element == Element::Water && thrown.element == Element::Fire);
            AddImpact({MidX(thrown.box), MidY(thrown.box)}, steam ? Art::ImpactStyle::Steam : Art::StyleFor(thrown.element),
                      Color(thrown.element), thrown.vx > 0.0f);
            thrown.alive = false;
            incoming.alive = outcome == Outcome::Backfire;
            if (outcome == Outcome::Same && RetributionRange(player.GetRect(), thrown.box, 2.0f))
                player.TakeDamage(25, MidX(thrown.box));
            if (outcome == Outcome::Backfire && RetributionRange(player.GetRect(), thrown.box, 4.0f))
                player.TakeDamage(50, MidX(thrown.box));
            break;
        }
    }

    for (auto& shot : shots) {
        if (!shot.alive) continue;
        if (!shot.friendly) {
            if (SDL_HasRectIntersectionFloat(&shot.box, &player.GetRect())) {
                const SDL_FPoint at{MidX(shot.box), MidY(shot.box)};
                AddImpact(at, Art::StyleFor(shot.element), Color(shot.element), shot.vx > 0.0f);
                const auto health = player.GetHealth();
                player.TakeDamage(shot.damage, at.x);
                if (player.GetHealth().hp != health.hp || player.GetHealth().hearts != health.hearts)
                    AddImpact(at, Art::ImpactStyle::Blood, {180, 24, 46, 255}, shot.vx > 0.0f);
                shot.alive = false;
            }
            continue;
        }
        if (!PillarsSolved()) {
            const auto seal = Pillar(pillar);
            if (SDL_HasRectIntersectionFloat(&shot.box, &seal)) {
                const bool match = shot.element == static_cast<Element>(pillar);
                Flash(match ? Outcome::Counter : Outcome::Neutral, {MidX(seal), MidY(seal)});
                shot.alive = false;
                if (match) {
                    ++pillar;
                    mudCharges = 3;
                }
                continue;
            }
        }
        for (auto& enemy : enemies) {
            if (enemy.hp > 0 && SDL_HasRectIntersectionFloat(&shot.box, &enemy.box)) {
                HitEnemy(enemy, false, *shot.element, player);
                shot.alive = false;
                break;
            }
        }
    }
    std::erase_if(shots, [](const Shot& shot) { return !shot.alive; });
}

void Battle::Strike(Player& player) {
    const auto attack = SwingBox(player);
    for (auto& enemy : enemies) {
        if (enemy.hp > 0 && SDL_HasRectIntersectionFloat(&attack, &enemy.box)) {
            HitEnemy(enemy, true, selected, player);
            return;
        }
    }
    for (auto& shot : shots) {
        if (!shot.alive || shot.friendly || !SDL_HasRectIntersectionFloat(&attack, &shot.box)) continue;
        const auto outcome = ResolveElementContest(shot.element, selected);
        PlayClash(shot.element, selected, outcome);
        Flash(outcome, {MidX(shot.box), MidY(shot.box)});
        if (outcome == Outcome::Counter || outcome == Outcome::Same) shot.alive = false;
        if (outcome == Outcome::Same || outcome == Outcome::Backfire)
            player.TakeDamage(outcome == Outcome::Same ? 25 : 50, MidX(shot.box));
        return;
    }
}

void Battle::HitEnemy(Enemy& enemy, bool melee, Element element, Player& player) {
    auto outcome = ResolveElementContest(enemy.element, element);
    const int healthBefore = enemy.hp;
    const SDL_FPoint hit{MidX(enemy.box), MidY(enemy.box)};
    if (enemy.kind != TowerBoss || enemy.phase != 6) PlayClash(enemy.element, element, outcome);
    Flash(outcome, hit);
    if (outcome != Outcome::Backfire) enemy.hurtTime = 0.18f;
    if (enemy.kind == Duelist || (enemy.kind == TowerBoss && enemy.phase == 0)) {
        if (!melee) return;
        if (enemy.windup > 0.0f && !(enemy.kind == Duelist && enemy.attack % 3 == 2)) {
            enemy.windup = 0.0f;
            enemy.opening = 0.5f;
            ++enemy.attack;
            enemy.cooldown = 0.65f;
            return;
        }
        if (enemy.opening > 0.0f) {
            enemy.hp -= enemy.kind == Duelist ? 1 : 34;
            enemy.opening = 0.0f;
        }
    } else if (enemy.kind == BellPriest || enemy.kind == Warden) {
        if (enemy.opening > 0.0f) {
            enemy.hp -= melee ? 50 : 34;
        } else if (enemy.seals > 0 && (enemy.kind == Warden || !melee)) {
            --enemy.seals;
            enemy.opening = enemy.kind == Warden ? 4.0f : 3.0f;
            enemy.windup = 0.0f;
        } else if (enemy.seals == 0) {
            enemy.seals = enemy.kind == Warden ? 3 : 3 + enemy.phase;
        }
    } else if (enemy.kind == TowerBoss) {
        if (enemy.phase == 6) {
            constexpr Element response[] = {Element::Water, Element::Fire, Element::Electric, Element::Mud, Element::Wind};
            outcome = element == response[static_cast<unsigned>(*enemy.element)] ? Outcome::Counter : Outcome::Neutral;
            PlayClash(enemy.element, element, outcome);
            Flash(outcome, hit);
        }
        if (outcome == Outcome::Counter) {
            enemy.hp -= melee ? 50 : 34;
        } else if (outcome == Outcome::Backfire) {
            player.TakeDamage(50, MidX(enemy.box));
        }
    } else if (enemy.kind != Shield || melee || outcome == Outcome::Counter) {
        switch (outcome) {
            case Outcome::Counter: enemy.hp = 0; break;
            case Outcome::Same: enemy.hp = 0; player.TakeDamage(25, MidX(enemy.box)); break;
            case Outcome::Neutral: enemy.hp -= melee ? 50 : 34; break;
            case Outcome::Backfire: player.TakeDamage(50, MidX(enemy.box)); break;
        }
    }
    if (enemy.hp < healthBefore) {
        const bool right = MidX(enemy.box) >= MidX(player.GetRect());
        AddImpact(hit, Art::StyleFor(element), Color(element), right);
        if (!IsBoss(enemy.kind) && (melee || enemy.hp <= 0))
            AddImpact(hit, Art::ImpactStyle::Blood, {180, 24, 46, 255}, right);
        if (!IsBoss(enemy.kind) && melee && enemy.hp <= 0) {
            enemy.severed = true;
            enemy.right = right;
        }
    }
    if (enemy.hp > 0) return;

    if (enemy.kind == TowerBoss && enemy.phase < 6) {
        ++enemy.phase;
        enemy.hp = enemy.phase == 6 ? 100 : (enemy.phase == 5 ? 60 : 100);
        enemy.element = static_cast<Element>(std::min(4, enemy.phase - 1));
        enemy.windup = 0.0f;
        enemy.opening = 1.0f;
        mudCharges = 3;
    } else if (enemy.kind == BellPriest && enemy.phase < 3) {
        ++enemy.phase;
        enemy.hp = 100;
        enemy.seals = 3 + enemy.phase;
        enemy.windup = 0.0f;
        enemy.opening = 0.0f;
        enemy.cooldown = 1.0f;
    }
}

void Battle::AddImpact(SDL_FPoint at, Art::ImpactStyle style, SDL_Color color, bool right) {
    constexpr std::size_t maxEffects = 96;
    if (impacts.size() >= maxEffects) impacts.erase(impacts.begin());
    impacts.push_back({at, color, style, right});
}

void Battle::Flash(Outcome outcome, SDL_FPoint at) {
    constexpr SDL_Color colors[] = {
        {135, 255, 194, 255}, {255, 188, 91, 255}, {166, 178, 218, 255}, {255, 89, 121, 255},
    };
    if (outcome != Outcome::Neutral || lastOutcome != outcome || outcomeTime < 0.82f)
        AddImpact(at, Art::ImpactStyle::Clash, colors[static_cast<unsigned>(outcome)]);
    lastOutcome = outcome;
    outcomeTime = 0.9f;
}

void Battle::PlayClash(std::optional<Element> enemy, Element player, Outcome outcome) {
    if (audio && soundCooldown <= 0.0f) {
        audio->Clash(enemy, player, outcome);
        soundCooldown = 0.115f;
    }
}

void Battle::Render(Renderer& renderer, const Camera& camera, const Player& player, float zoom) const {
    const Enemy* activeBoss = nullptr;
    if (!PillarsSolved()) {
        for (int i = 0; i < 5; ++i) {
            const auto box = Pillar(i);
            World(renderer, camera, box, {39, 35, 62, 255});
            const auto color = i < pillar ? SDL_Color{245, 246, 255, 255} : colors[i];
            World(renderer, camera, {box.x + 3, box.y + 8, 18, i == pillar ? 64.0f : 23.0f}, color);
        }
        if (std::abs(MidX(player.GetRect()) - Pillar(pillar).x) < 420.0f)
            Text(renderer, 420 / zoom, 122 / zoom, "THROW THE MATCHING ELEMENT AT THE LIT PILLAR");
    }
    for (const auto& enemy : enemies) {
        const auto& box = enemy.box;
        if (box.x + box.w < camera.x - 140 || box.x > camera.x + 1420 / zoom) continue;
        const auto color = Color(enemy.element);
        const bool boss = IsBoss(enemy.kind);
        if (enemy.hp > 0 && boss && std::abs(MidX(box) - MidX(player.GetRect())) < 700.0f)
            activeBoss = &enemy;
        constexpr Art::Figure figures[] = {
            Art::Figure::Blade, Art::Figure::Archer, Art::Figure::Caster, Art::Figure::Bomber,
            Art::Figure::Shield, Art::Figure::Warden, Art::Figure::BellPriest,
            Art::Figure::Vayun, Art::Figure::Vayun,
        };
        if (enemy.hp <= 0 && enemy.defeatTime > (boss ? 2.4f : enemy.severed ? 1.3f : 0.75f)) continue;
        Art::Pose pose{Art::Motion::Idle, visualTime + enemy.home * 0.007f, 0.0f, enemy.right};
        if (enemy.hp <= 0) {
            pose.motion = enemy.severed ? Art::Motion::Severed : Art::Motion::Defeated;
            pose.progress = enemy.defeatTime / 0.70f;
        } else if (enemy.windup > 0.0f) {
            pose.motion = Art::Motion::Windup;
            pose.progress = 1.0f - enemy.windup / (boss ? 0.8f : 0.46f);
        } else if (enemy.actionTime > 0.0f) {
            pose.motion = enemy.kind == Archer || enemy.kind == Caster ? Art::Motion::Throw : Art::Motion::Strike;
            pose.progress = 1.0f - enemy.actionTime / 0.28f;
        } else if (enemy.hurtTime > 0.0f || enemy.opening > 0.0f) {
            pose.motion = Art::Motion::Hurt;
            pose.progress = 1.0f - enemy.hurtTime / 0.18f;
        } else if (enemy.moving) {
            pose.motion = Art::Motion::Run;
        }
        if (boss && enemy.hp > 0)
            Art::DrawSigil(renderer, camera, {MidX(box), box.y + box.h - 8}, 22.0f, visualTime, color);
        Art::DrawFigure(renderer, camera, box, figures[static_cast<unsigned>(enemy.kind)], pose, color, enemy.element);
        if (pose.motion == Art::Motion::Strike)
            Art::DrawSlash(renderer, camera, {MidX(box), MidY(box)}, boss ? 83.0f : 47.0f,
                           pose.right, pose.progress, color);
        if (enemy.hp <= 0) continue;
        if (enemy.windup > 0.0f) {
            if (boss)
                Art::DrawSigil(renderer, camera, {MidX(box), box.y + box.h}, 16.0f + 8.0f * pose.progress,
                               visualTime * 2, {255, 196, 98, 255});
            const int pattern = enemy.attack % 3;
            if (((enemy.kind == BellPriest || (enemy.kind == TowerBoss && enemy.phase > 0)) && pattern == 1) ||
                ((enemy.kind == Warden || enemy.kind == Duelist) && pattern == 2))
                World(renderer, camera, {enemy.strikeX - 40.0f, 634.0f, 80.0f, 6.0f}, color);
            if (enemy.kind == Warden && pattern == 1) {
                const float x = MidX(player.GetRect()) < MidX(box) ? MidX(box) - 160.0f : MidX(box);
                World(renderer, camera, {x, 627.0f, 160.0f, 6.0f}, color);
            }
        }
        if (enemy.kind == Warden || enemy.kind == BellPriest) {
            for (int i = 0; i < enemy.seals; ++i)
                World(renderer, camera, {box.x + 8.0f + i * 10.0f, box.y + 39.0f, 6.0f, 9.0f}, color);
        }
    }
    for (const auto& shot : shots)
        Art::DrawProjectile(renderer, camera, shot.box, shot.vx, visualTime, shot.element, shot.friendly);
    for (const auto& impact : impacts)
        Art::DrawImpact(renderer, camera, impact.at, impact.style, impact.age, impact.color,
                        static_cast<unsigned>(std::max(0.0f, impact.at.x)), impact.right);
    if (swing > 0.0f) {
        const auto& box = player.GetRect();
        Art::DrawSlash(renderer, camera, {MidX(box), MidY(box)}, 77.0f, player.IsFacingRight(),
                       1.0f - swing / 0.23f, Color(swingElement));
    }
    if (zoom != 1.0f) SDL_SetRenderScale(renderer.GetSDLRenderer(), 1, 1);
    if (activeBoss) {
        const auto& boss = *activeBoss;
        const char* name = boss.kind == Warden ? "THE DROWNED WARDEN" : boss.kind == BellPriest
            ? "KAALAKETU, THE BELL-PRIEST" : boss.kind == Duelist ? "VAYUN / RESONANCE" : "VAYUN / THE LAST TOWER";
        Text(renderer, 472, 36, name);
        Rect(renderer, {472, 52, 336, 7}, {44, 45, 67, 255});
        const float fill = boss.kind == Duelist ? (3 - boss.hp) / 3.0f : boss.hp / 100.0f;
        Rect(renderer, {472, 52, 336 * fill, 7}, Color(boss.element));
        const char* hint = boss.kind == Warden ? "Break a chain, then strike."
            : boss.kind == BellPriest ? "Throw at the bells. Strike while stunned."
            : boss.kind == Duelist || (boss.kind == TowerBoss && boss.phase == 0)
                ? "K to clash during the flash. K again in the opening."
                : boss.phase == 6 ? "Convergence: Water / Fire / Electric / Mud / Wind."
                : "Match the boss color with its counter.";
        Text(renderer, 472, 69, hint);
    }

    for (unsigned i = 0; i < colors.size(); ++i) {
        const float x = 24.0f + i * 29.0f;
        if (i == static_cast<unsigned>(selected))
            Rect(renderer, {x - 2, 24, 23, 23}, {239, 240, 255, 255});
        Rect(renderer, {x, 26, 19, 19}, colors[i]);
    }
    const auto& health = player.GetHealth();
    for (int i = 0; i < Health::MaxHearts; ++i) {
        const float x = 24.0f + i * 29.0f;
        Rect(renderer, {x, 54, 22, 7}, {58, 36, 66, 255});
        if (i < health.hearts)
            Rect(renderer, {x, 54, 22 * (i == health.hearts - 1 ? health.hp / 100.0f : 1.0f), 7},
                 {237, 89, 116, 255});
    }
    char charges[] = "MUD: 3";
    charges[5] = static_cast<char>('0' + mudCharges);
    Text(renderer, 24, 72, charges);
    if (outcomeTime > 0.0f) {
        constexpr const char* names[] = {"COUNTER", "SAME", "NEUTRAL", "BACKFIRE"};
        Text(renderer, 24, 90, names[static_cast<unsigned>(lastOutcome)]);
    }
}
