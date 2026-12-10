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

enum class BossHazard { None, Sweep, Column };

BossHazard HazardFor(EnemyKind kind, int phase, int pattern) {
    if (kind == Warden && pattern == 1) return BossHazard::Sweep;
    if (((kind == BellPriest || (kind == TowerBoss && phase > 0)) && pattern == 1) ||
        ((kind == Warden || kind == Duelist) && pattern == 2)) return BossHazard::Column;
    return BossHazard::None;
}

SDL_FRect HazardBounds(BossHazard hazard, const SDL_FRect& boss, float targetX, bool right) {
    const float floor = boss.y + boss.h;
    if (hazard == BossHazard::Sweep)
        return {MidX(boss) - (right ? 0.0f : 160.0f), floor - 53, 160, 53};
    return {targetX - 40, floor - 360, 80, 360};
}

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
    spills.clear();
    crates.clear();
    coins = 0;
    arcs.clear();
    visualTime = 0.0f;
    soundCooldown = 0.0f;
    mudCharges = 3;
    throwPressed = strikePressed = false;
    throwCooldown = strikeCooldown = outcomeTime = 0.0f;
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

void Battle::ScatterCrates(const std::vector<LevelPoint>& sites) {
    auto shuffled = sites;
    for (int i = static_cast<int>(shuffled.size()); i > 1; --i)
        std::swap(shuffled[i-1], shuffled[SDL_rand(i)]);
    for (size_t i = 0; i < (shuffled.size()+1)/2; ++i) {
        auto [col,row] = shuffled[i];
        crates.push_back({{col*64.0f+3,row*64.0f-62,58,62}, 1+SDL_rand(5)});
    }
}

bool Battle::BreakCrate(const SDL_FRect& attack) {
    for (auto& crate : crates) {
        if (crate.brokenAt >= 0 || !SDL_HasRectIntersectionFloat(&attack,&crate.box)) continue;
        crate.brokenAt = visualTime;
        coins += crate.reward;
        return true;
    }
    return false;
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
    for (auto& spill : spills) {
        spill.remaining -= dt;
        const auto& feet = player.GetRect();
        if (spill.remaining > 0.0f && spill.element == Element::Mud && !spill.friendly &&
            std::abs(MidX(feet) - spill.floor.x) <= 75.0f && std::abs(feet.y + feet.h - spill.floor.y) < 18.0f)
            player.ApplyMud(0.24f);
    }
    std::erase_if(spills, [](const Spill& spill) { return spill.remaining <= 0.0f; });
    for (auto& arc : arcs) arc.remaining -= dt;
    std::erase_if(arcs, [](const Arc& arc) { return arc.remaining <= 0.0f; });
    throwCooldown -= dt;
    strikeCooldown -= dt;
    outcomeTime -= dt;
    if (player.GetHealth().IsDead()) {
        throwPressed = strikePressed = false;
        return;
    }
    if (const auto release = player.TakeThrow()) {
        const float direction = release->right ? 1.0f : -1.0f;
        shots.push_back({{release->hand.x - 10.0f, release->hand.y - 10.0f, 20.0f, 20.0f},
                         690.0f * direction, 0.0f, release->element, 0, true});
        if (release->element == Element::Mud) --mudCharges;
        if (audio) audio->Cast(release->element, false);
    }
    if (throwPressed && throwCooldown <= 0.0f && (selected != Element::Mud || mudCharges > 0) &&
        player.BeginThrow(selected)) {
        throwCooldown = 0.34f;
    }
    if (const auto blade = player.TakeStrike()) {
        Strike(player, *blade, map);
        if (audio && soundCooldown <= 0.0f) audio->Cast(*blade, false, true);
    }
    if (strikePressed && strikeCooldown <= 0.0f && meleeAllowed && player.BeginStrike(selected))
        strikeCooldown = 0.32f;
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
    StepEnemyStatus(enemy, dt, map);
    if (enemy.hp <= 0) {
        enemy.defeatTime += dt;
        return;
    }
    if (enemy.stunTime > 0.0f || enemy.displaced) return;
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
        if (enemy.windup <= 0.0f) Attack(enemy, player, map);
        return;
    }
    enemy.cooldown -= dt;
    const bool mover = enemy.kind == Blade || enemy.kind == Bomber || enemy.kind == Shield ||
                       enemy.kind == Duelist || enemy.kind == TowerBoss;
    const bool needsMelee = mover && (enemy.kind != TowerBoss || enemy.phase == 0);
    const float range = enemy.kind == Duelist ? 106.0f : 98.0f;

    if (needsMelee && (std::abs(dx) > range || std::abs(dy) > 94.0f)) {
        const float speed = (enemy.kind == Bomber ? 235.0f : 112.0f) * (enemy.mudTime > 0 ? 0.25f : 1.0f);
        auto next = enemy.box;
        next.x = std::clamp(next.x + std::copysign(speed * dt, dx), enemy.home - 270.0f, enemy.home + 270.0f);
        const int foot = static_cast<int>(MidX(next) / TileMap::TileSize);
        const int footRow = static_cast<int>(std::lround((next.y + next.h) / TileMap::TileSize));
        if (map.HasSupport(foot, footRow) && !map.Touches(next, Tile::Solid)) {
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

void Battle::Attack(Enemy& enemy, Player& player, const TileMap& map) {
    if (audio) audio->Cast(enemy.element, true, enemy.kind == Blade);
    const auto& target = player.GetRect();
    const float dir = MidX(target) < MidX(enemy.box) ? -1.0f : 1.0f;
    enemy.actionTime = 0.28f;
    enemy.actionArt = enemy.kind == Archer ? Art::WeaponEffect::Arrow : Art::WeaponEffect::Orb;
    enemy.cooldown = IsBoss(enemy.kind) ? 0.7f : 1.45f;
    const int pattern = enemy.attack++ % 3;
    const bool sword = enemy.kind == Blade || enemy.kind == Shield || enemy.kind == Bomber ||
                       enemy.kind == Duelist || (enemy.kind == TowerBoss && enemy.phase == 0);
    const auto hazard = HazardFor(enemy.kind, enemy.phase, pattern);
    if (hazard != BossHazard::None) {
        const auto bounds = HazardBounds(hazard, enemy.box, enemy.strikeX, enemy.right);
        const SDL_FPoint impact{MidX(bounds), bounds.y + bounds.h - 6};
        const auto effect = enemy.element.value_or(Element::Electric);
        AddImpact(impact, Art::StyleFor(effect), Color(effect), enemy.right);
        if (hazard == BossHazard::Sweep) {
            enemy.actionArt = Art::WeaponEffect::Slash;
            if (SDL_HasRectIntersectionFloat(&bounds, &target))
                HitPlayer(player, 25, {MidX(enemy.box), MidY(enemy.box)}, enemy.element, map);
        } else if (SDL_HasRectIntersectionFloat(&bounds, &target)) {
            player.TakeDamage(50, MidX(bounds));
        }
        enemy.cooldown = hazard == BossHazard::Sweep ? 0.85f : 1.05f;
        return;
    }
    if (sword) {
        enemy.actionArt = Art::WeaponEffect::Slash;
        if (Distance(enemy.box, target) < 109.0f) {
            HitPlayer(player, enemy.kind == Bomber ? 75 : 25, {MidX(enemy.box), MidY(enemy.box)}, enemy.element, map);
        }
        if (enemy.kind == Bomber) {
            enemy.hp = 0;
            AddImpact({MidX(enemy.box), MidY(enemy.box)}, enemy.element ? Art::StyleFor(enemy.element)
                      : Art::ImpactStyle::Fire, Color(enemy.element), enemy.right, enemy.element);
        }
        return;
    }

    SDL_FPoint origin{MidX(enemy.box), IsBoss(enemy.kind) && pattern == 0 ? 606.0f : MidY(enemy.box)};
    if (enemy.kind == Archer || enemy.kind == Caster) {
        const bool bow = enemy.kind == Archer;
        origin = Art::AttackOrigin(enemy.box, bow ? Art::Figure::Archer : Art::Figure::Caster,
                                   {bow ? Art::Motion::BowLoose : Art::Motion::CastRelease, visualTime, 0, dir > 0});
    }
    const auto [x, y] = origin;
    const float speed = enemy.kind == Caster ? 260.0f : 370.0f;
    const float vy = enemy.kind == Caster
        ? std::clamp((MidY(target) - y) * 1.3f, -250.0f, 250.0f) : 0.0f;
    shots.push_back({{x - 11.0f, y - 11.0f, 22.0f, 22.0f}, dir * speed, vy,
                     enemy.element, IsBoss(enemy.kind) ? 35 : 50, false, true, enemy.actionArt});
    if (enemy.kind == TowerBoss && enemy.phase >= 5 && pattern == 2) {
        shots.push_back({{x - 11.0f, y - 54.0f, 22.0f, 22.0f}, dir * speed, -80.0f,
                         enemy.element, 35, false});
    }
}

void Battle::StepShots(float dt, Player& player, const TileMap& map, float wind) {
    for (auto& shot : shots) {
        if (!shot.alive) continue;
        shot.previousBox = shot.box;
        shot.box.x += (shot.vx + wind) * dt;
        shot.box.y += shot.vy * dt;
        const bool hitTerrain = map.Touches(shot.box, Tile::Solid);
        if (hitTerrain) {
            const SDL_FPoint at{MidX(shot.box), MidY(shot.box)};
            AddImpact(at, Art::StyleFor(shot.element), Color(shot.element), shot.vx > 0.0f);
            if (shot.element) AddSpill(at, *shot.element, shot.friendly, map);
        }
        shot.alive = !hitTerrain && shot.box.x >= 0.0f && shot.box.x < map.PixelWidth() &&
                     shot.box.y > -64.0f && shot.box.y < map.PixelHeight();
    }

    for (auto& thrown : shots) {
        if (!thrown.friendly || !thrown.alive) continue;
        for (auto& incoming : shots) {
            if (!incoming.alive || incoming.friendly ||
                !SDL_HasRectIntersectionFloat(&thrown.box, &incoming.box)) continue;
            const auto outcome = ResolveElementContest(incoming.element, thrown.element);
            // A neutral contact keeps both shots alive. Emit the cue only on entry.
            if (outcome == Outcome::Neutral && !thrown.firstStep && !incoming.firstStep &&
                SDL_HasRectIntersectionFloat(&thrown.previousBox, &incoming.previousBox)) continue;
            const SDL_FPoint at{(MidX(thrown.box) + MidX(incoming.box)) * 0.5f,
                                (MidY(thrown.box) + MidY(incoming.box)) * 0.5f};
            PlayClash(incoming.element, *thrown.element, outcome);
            if (outcome == Outcome::Neutral && incoming.element) {
                lastOutcome = outcome;
                outcomeTime = 0.9f;
            } else {
                Flash(outcome, at);
            }
            if (incoming.element) {
                const Art::OrderedReaction reaction{*thrown.element, *incoming.element,
                                                    thrown.vx > 0.0f, incoming.vx > 0.0f};
                AddImpact(at, reaction.Core(), Color(thrown.element), reaction.playerRight, std::nullopt, reaction);
            }
            if (outcome == Outcome::Neutral) continue;
            AddSpill(at, *thrown.element, true, map);
            if (incoming.element &&
                !(incoming.element == Element::Fire && outcome == Outcome::Counter))
                AddSpill(at, *incoming.element, false, map);
            if ((thrown.element == Element::Wind || incoming.element == Element::Wind) &&
                RetributionRange(player.GetRect(), thrown.box, 2.0f))
                player.ElementImpulse(std::copysign(340.0f, MidX(player.GetRect()) - at.x), -120.0f);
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
                // Use the incoming direction even if the projectile center already crossed the player.
                HitPlayer(player, shot.damage, {MidX(player.GetRect()) - std::copysign(20.0f, shot.vx), at.y},
                          shot.element, map);
                shot.alive = false;
            }
            continue;
        }
        if (BreakCrate(shot.box)) { shot.alive = false; continue; }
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
                HitEnemy(enemy, false, *shot.element, player, map);
                shot.alive = false;
                break;
            }
        }
    }
    for (auto& shot : shots) shot.firstStep = false;
    std::erase_if(shots, [](const Shot& shot) { return !shot.alive; });
}

void Battle::Strike(Player& player, Element element, const TileMap& map) {
    const auto attack = SwingBox(player);
    if (BreakCrate(attack)) return;
    for (auto& enemy : enemies) {
        if (enemy.hp > 0 && SDL_HasRectIntersectionFloat(&attack, &enemy.box)) {
            HitEnemy(enemy, true, element, player, map);
            return;
        }
    }
    for (auto& shot : shots) {
        if (!shot.alive || shot.friendly || !SDL_HasRectIntersectionFloat(&attack, &shot.box)) continue;
        const auto outcome = ResolveElementContest(shot.element, element);
        PlayClash(shot.element, element, outcome);
        const SDL_FPoint at{MidX(shot.box), MidY(shot.box)};
        Flash(outcome, at);
        if (shot.element) {
            const Art::OrderedReaction reaction{element, *shot.element, player.IsFacingRight(), shot.vx > 0.0f};
            AddImpact(at, reaction.Core(), Color(element), reaction.playerRight, std::nullopt, reaction);
        }
        if (outcome == Outcome::Counter || outcome == Outcome::Same) shot.alive = false;
        if (outcome == Outcome::Same || outcome == Outcome::Backfire)
            player.TakeDamage(outcome == Outcome::Same ? 25 : 50, MidX(shot.box));
        return;
    }
}

void Battle::HitEnemy(Enemy& enemy, bool melee, Element element, Player& player, const TileMap& map) {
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
            case Outcome::Counter:
            case Outcome::Same: {
                const int remaining = !melee && element == Element::Fire ? 30 :
                                      !melee && element == Element::Mud ? 46 : 0;
                enemy.hp = std::max(0, enemy.hp - (100 - remaining));
                if (outcome == Outcome::Same) player.TakeDamage(25, MidX(enemy.box));
                break;
            }
            case Outcome::Neutral: enemy.hp -= melee ? 50 : 34; break;
            case Outcome::Backfire: player.TakeDamage(50, MidX(enemy.box)); break;
        }
    }
    if (enemy.hp < healthBefore) {
        const bool right = MidX(enemy.box) >= MidX(player.GetRect());
        AddImpact(hit, Art::StyleFor(element), Color(element), right);
        AddSpill(hit, element, true, map);
        if (!IsBoss(enemy.kind)) {
            if (element == Element::Fire && enemy.hp > 0 && enemy.burnTicks == 0) {
                enemy.burnTicks = 3;
                enemy.nextBurn = 0.34f;
            }
            if (element == Element::Water) enemy.burnTicks = 0;
            if (element == Element::Mud && enemy.hp > 0) enemy.mudTime = 1.25f;
            if (element == Element::Water || element == Element::Wind) {
                enemy.pushX = (right ? 1.0f : -1.0f) * (element == Element::Wind ? 610.0f : 160.0f);
                enemy.pushY = element == Element::Water ? -490.0f : -170.0f;
                enemy.displaced = true;
                enemy.windup = 0.0f;
            }
        }
        if (element == Element::Electric) ArcFrom(enemy, map);
        if (element == Element::Wind)
            player.ElementImpulse(right ? -315.0f : 315.0f, -110.0f);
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

void Battle::HitPlayer(Player& player, int damage, SDL_FPoint source, std::optional<Element> element,
                       const TileMap& map) {
    if (element) AddSpill(source, *element, false, map);
    if (!player.TakeDamage(damage, source.x)) return;
    const bool right = MidX(player.GetRect()) >= source.x;
    const float direction = right ? 1.0f : -1.0f;
    if (element == Element::Water) player.ElementImpulse(direction * 180.0f, -535.0f);
    if (element == Element::Wind) player.ElementImpulse(direction * 690.0f, -170.0f);
    if (element == Element::Mud) player.ApplyMud(1.20f);
    AddImpact(source, Art::ImpactStyle::Blood, {180, 24, 46, 255}, right);
}

void Battle::StepEnemyStatus(Enemy& enemy, float dt, const TileMap& map) {
    enemy.mudTime = std::max(0.0f, enemy.mudTime - dt);
    enemy.stunTime = std::max(0.0f, enemy.stunTime - dt);
    if (enemy.hp > 0 && !IsBoss(enemy.kind)) {
        for (const auto& spill : spills) {
            if (spill.friendly && spill.element == Element::Mud &&
                std::abs(spill.floor.x - MidX(enemy.box)) <= 75.0f &&
                std::abs(spill.floor.y - enemy.box.y - enemy.box.h) < 18.0f)
                enemy.mudTime = std::max(enemy.mudTime, 0.24f);
        }
        if (enemy.burnTicks > 0 && (enemy.nextBurn -= dt) <= 0.0f) {
            enemy.hp -= 10;
            --enemy.burnTicks;
            enemy.nextBurn += 0.34f;
            enemy.hurtTime = 0.12f;
            AddImpact({MidX(enemy.box), MidY(enemy.box)}, Art::ImpactStyle::Fire, Color(Element::Fire));
        }
    }
    if (!enemy.displaced) return;
    enemy.pushY += 1900.0f * dt;
    enemy.pushX *= std::exp(-3.6f * dt);
    auto next = enemy.box;
    next.x = std::clamp(next.x + enemy.pushX * dt, 0.0f, map.PixelWidth() - next.w);
    if (!map.Touches(next, Tile::Solid)) enemy.box.x = next.x;
    else enemy.pushX = 0.0f;

    next = enemy.box;
    next.y += enemy.pushY * dt;
    if (const auto floor = map.OneWayFloor(next, enemy.box.y + enemy.box.h, next.y + next.h)) {
        enemy.box.y = *floor - enemy.box.h;
        enemy.pushY = 0.0f;
        if (std::abs(enemy.pushX) < 85.0f) {
            enemy.displaced = false;
            enemy.home = enemy.box.x;
        }
    } else if (!map.Touches(next, Tile::Solid)) {
        enemy.box.y = next.y;
    } else {
        // Move to the last clear point along this step, including on diagonal ground.
        float clear = 0.0f, blocked = 1.0f;
        for (int i = 0; i < 9; ++i) {
            const float half = (clear + blocked) * 0.5f;
            next.y = enemy.box.y + enemy.pushY * dt * half;
            if (map.Touches(next, Tile::Solid)) blocked = half;
            else clear = half;
        }
        enemy.box.y += enemy.pushY * dt * clear;
        if (enemy.pushY > 0.0f && std::abs(enemy.pushX) < 85.0f) {
            enemy.displaced = false;
            enemy.home = enemy.box.x;
        }
        enemy.pushY = 0.0f;
    }
    if (enemy.box.y > map.PixelHeight() + 128.0f) {
        enemy.hp = 0;
        enemy.displaced = false;
    }
}

void Battle::AddSpill(SDL_FPoint at, Element element, bool friendly, const TileMap& map) {
    if (element != Element::Water && element != Element::Mud) return;
    for (int depth = 0; depth <= 112; depth += 2) {
        const float y = at.y + depth;
        if (!map.Touches({at.x - 2, y, 4, 2}, Tile::Solid)) continue;
        const float life = element == Element::Mud ? 2.4f : 1.35f;
        for (auto& spill : spills) {
            if (spill.element == element && spill.friendly == friendly &&
                std::abs(spill.floor.x - at.x) < 35.0f && std::abs(spill.floor.y - y) < 12.0f) {
                spill.remaining = life;
                return;
            }
        }
        if (spills.size() == 24) spills.erase(spills.begin());
        spills.push_back({{at.x, y}, element, friendly, life});
        return;
    }
}

void Battle::ArcFrom(Enemy& source, const TileMap& map) {
    Enemy* closest = nullptr;
    float best = 3 * TileMap::TileSize;
    const SDL_FPoint start{MidX(source.box), MidY(source.box)};
    for (auto& target : enemies) {
        if (&target == &source || target.hp <= 0 || IsBoss(target.kind)) continue;
        const float distance = Distance(source.box, target.box);
        if (distance >= best) continue;
        bool clear = true;
        for (int step = 1; step < 12; ++step) {
            const float t = step / 12.0f;
            const float x = std::lerp(start.x, MidX(target.box), t);
            const float y = std::lerp(start.y, MidY(target.box), t);
            if (map.Touches({x - 1, y - 1, 2, 2}, Tile::Solid)) {
                clear = false;
                break;
            }
        }
        if (clear) {
            closest = &target;
            best = distance;
        }
    }
    if (!closest) return;
    closest->hp -= 22;
    closest->stunTime = 0.36f;
    closest->windup = 0.0f;
    closest->hurtTime = 0.22f;
    const SDL_FPoint end{MidX(closest->box), MidY(closest->box)};
    arcs.push_back({start, end, 0.28f});
    AddImpact(end, Art::ImpactStyle::Electric, Color(Element::Electric));
}

void Battle::AddImpact(SDL_FPoint at, Art::ImpactStyle style, SDL_Color color, bool right,
                       std::optional<Element> bombElement, std::optional<Art::OrderedReaction> reaction) {
    constexpr std::size_t maxEffects = 96;
    if (impacts.size() >= maxEffects) impacts.erase(impacts.begin());
    impacts.push_back({at, color, style, right, 0.0f, bombElement, reaction});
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
    for (const auto& spill : spills)
        Art::DrawResidue(renderer, camera, spill.floor, spill.element, visualTime,
                         std::min(1.0f, spill.remaining * 2.0f), 1.0f);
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
            pose.motion = enemy.kind == Archer ? Art::Motion::BowDraw
                                              : enemy.kind == Caster ? Art::Motion::CastGather : Art::Motion::Windup;
            pose.progress = 1.0f - enemy.windup / (boss ? 0.8f : 0.46f);
        } else if (enemy.actionTime > 0.0f) {
            const float recovery = 1.0f - enemy.actionTime / 0.28f;
            pose.motion = enemy.actionArt == Art::WeaponEffect::Arrow ? Art::Motion::BowLoose
                : enemy.actionArt == Art::WeaponEffect::Orb ? Art::Motion::CastRelease : Art::Motion::Strike;
            pose.progress = pose.motion == Art::Motion::Strike ? std::lerp(Art::BladeContact, 1.0f, recovery) : recovery;
        } else if (enemy.hurtTime > 0.0f || enemy.opening > 0.0f) {
            pose.motion = Art::Motion::Hurt;
            pose.progress = 1.0f - enemy.hurtTime / 0.18f;
        } else if (enemy.moving) {
            pose.motion = Art::Motion::Run;
        }
        if (boss && enemy.hp > 0)
            Art::DrawSigil(renderer, camera, {MidX(box), box.y + box.h - 8}, 22.0f, visualTime, color);
        Art::DrawFigure(renderer, camera, box, figures[static_cast<unsigned>(enemy.kind)], pose, color, enemy.element);
        if (enemy.burnTicks > 0 && enemy.hp > 0)
            Art::DrawResidue(renderer, camera, {MidX(box), MidY(box)}, Element::Fire, visualTime, 0.94f, 0.88f);
        if (enemy.mudTime > 0.0f && enemy.hp > 0)
            Art::DrawResidue(renderer, camera, {MidX(box), box.y + box.h - 3.0f}, Element::Mud,
                             visualTime, std::min(1.0f, enemy.mudTime * 3.0f), 0.56f);
        if (enemy.hp <= 0) continue;
        if (enemy.windup > 0.0f) {
            if (boss)
                Art::DrawSigil(renderer, camera, {MidX(box), box.y + box.h}, 16.0f + 8.0f * pose.progress,
                               visualTime * 2, {255, 196, 98, 255});
            const auto hazard = HazardFor(enemy.kind, enemy.phase, enemy.attack % 3);
            if (hazard != BossHazard::None) {
                const auto bounds = HazardBounds(hazard, box, enemy.strikeX, enemy.right);
                const SDL_Color marker = enemy.element ? color : SDL_Color{228, 171, 253, 255};
                const float charge = std::clamp(pose.progress, 0.0f, 1.0f);
                const float base = bounds.y + bounds.h;
                World(renderer, camera, bounds, {marker.r, marker.g, marker.b,
                      static_cast<Uint8>(18 + 38 * charge)});
                World(renderer, camera, {bounds.x, base - 5, bounds.w, 5}, marker);
                World(renderer, camera, {bounds.x, bounds.y, 2, bounds.h}, marker);
                World(renderer, camera, {bounds.x + bounds.w - 2, bounds.y, 2, bounds.h}, marker);
                for (int i = 0; i < 3; ++i)
                    Art::DrawSigil(renderer, camera, {bounds.x + bounds.w * (i + 1) / 4.0f, base - 4},
                                   6 + 7 * charge, visualTime * 3, marker);
            }
        }
        if (boss && enemy.actionTime > 0 && enemy.attack > 0 &&
            HazardFor(enemy.kind, enemy.phase, (enemy.attack - 1) % 3) == BossHazard::Column) {
            const auto bounds = HazardBounds(BossHazard::Column, box, enemy.strikeX, enemy.right);
            const float flash = std::clamp((enemy.actionTime - 0.14f) / 0.14f, 0.0f, 1.0f);
            const float width = 4 + 24 * flash;
            const auto alpha = static_cast<Uint8>(160 * flash);
            if (alpha > 0)
                World(renderer, camera, {MidX(bounds) - width * 0.5f, bounds.y, width, bounds.h},
                      {color.r, color.g, color.b, alpha});
        }
        if (enemy.kind == Warden || enemy.kind == BellPriest) {
            for (int i = 0; i < enemy.seals; ++i)
                World(renderer, camera, {box.x + 8.0f + i * 10.0f, box.y + 39.0f, 6.0f, 9.0f}, color);
        }
    }
    for (const auto& arc : arcs)
        Art::DrawChain(renderer, camera, arc.from, arc.to, visualTime, arc.remaining / 0.28f);
    for (const auto& shot : shots)
        Art::DrawProjectile(renderer, camera, shot.box, shot.vx, visualTime, shot.element, shot.friendly,
                            shot.weapon, shot.vy);
    for (const auto& impact : impacts) {
        if (impact.bombElement)
            Art::DrawEnemyBlast(renderer, camera, impact.at, impact.age, impact.right, impact.bombElement,
                                impact.color, effectSprites);
        else if (impact.reaction)
            Art::DrawOrderedReaction(renderer, camera, impact.at, *impact.reaction, impact.age,
                                     static_cast<unsigned>(std::max(0.0f, impact.at.x)), effectSprites);
        else
            Art::DrawImpact(renderer, camera, impact.at, impact.style, impact.age, impact.color,
                            static_cast<unsigned>(std::max(0.0f, impact.at.x)), impact.right, effectSprites);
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
