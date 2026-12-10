#include "Game/Campaign/Campaign.hpp"
#include "Game/Art/ForestSprite.hpp"
#include "Game/Campaign/ForestObjects.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string_view>

#include "Engine/Input/Input.hpp"
#include "Game/Campaign/Draw.hpp"
#include "Game/Art/Animation.hpp"
#include "Game/Player/Player.hpp"

namespace {
using namespace CampaignDraw;
constexpr float legacyExitX = ExitColumn * TileMap::TileSize + 32.0f;
constexpr float legacyExitY = FloorRow * TileMap::TileSize;
constexpr std::string_view offerLines[] = {
    "Varma: Only the Seal-Engine can close the breach. It needs all five jewels.",
    "Varma: Only you can carry them.",
};
constexpr std::string_view endingLines[] = {
    "Ahan: This is not obedience. This is my choice.",
    "Below the tower, the leaders set the five jewels into the machine.",
    "Their shadows rise, horned and hunched. Six red eyes open in the dark.",
    "Leader: The jewels were never the source of the destruction.",
    "Another leader: They were only the key.",
    "Leader: Now that we have all five...",
    "The machine activates.",
    "Leader: Begin the next phase.",
};

void DrawChamber(Renderer& renderer, std::size_t line, float clock) {
    Rect(renderer, {0, 0, 1280, 720}, {13, 11, 25, 255});
    const auto wall = SDL_Color{35, 29, 51, 255};
    for (int column = 0; column < 9; ++column) {
        const float x = 52.0f + column * 149.0f;
        Rect(renderer, {x, 48, 39, 436}, wall);
        Rect(renderer, {x - 9, 55, 57, 27}, {48, 39, 68, 255});
    }
    const bool active = line >= 6;
    const float glow = active ? (std::sin(clock * 4.0f) + 1.0f) * 10.0f : 0.0f;
    Rect(renderer, {493, 330, 294, 91}, {47, 40, 65, 255});
    Rect(renderer, {535, 278, 210, 73}, {71, 55, 87, 255});
    for (unsigned i = 0; i < colors.size(); ++i) {
        const float x = 558.0f + i * 39.0f;
        Rect(renderer, {x - glow * 0.35f, 304 - glow, 12 + glow * 0.7f, 19 + glow * 2}, colors[i]);
    }
    if (line < 2) return;
    for (float x : {399.0f, 824.0f}) {
        Rect(renderer, {x, 252, 60, 161}, {8, 7, 17, 255});
        Rect(renderer, {x + 8, 212, 44, 64}, {8, 7, 17, 255});
        Rect(renderer, {x + 8, 199, 9, 38}, {8, 7, 17, 255});
        Rect(renderer, {x + 43, 199, 9, 38}, {8, 7, 17, 255});
        for (int eye = 0; eye < 6; ++eye) {
            Rect(renderer, {x + 19 + (eye % 2) * 16.0f, 228 + (eye / 2) * 7.0f, 5, 4},
                 {236, 71, 95, 255});
        }
    }
}

struct CampaignSave {
    int chapter;
    unsigned jewels;
    bool complete;
};

std::string ProgressPath() {
    char* directory = SDL_GetPrefPath("ShadowWorld", "CampaignPlaytest");
    if (!directory) return {};
    const std::string path = std::string(directory) + "progress.txt";
    SDL_free(directory);
    return path;
}

std::optional<CampaignSave> ReadProgress(const std::string& path) {
    if (path.empty()) return std::nullopt;
    std::ifstream file(path);
    std::string version;
    CampaignSave save{};
    if (!(file >> version >> save.chapter >> save.jewels >> save.complete) ||
        version != "ShadowWorld1" || save.chapter < 0 || save.chapter >= ChapterCount ||
        save.jewels > 31 || (save.complete && save.chapter != ChapterCount - 1)) return std::nullopt;
    return save;
}

bool NearExit(const Player& player, float x, float floorY) {
    return std::abs(MidX(player.GetRect()) - x) <= 94.0f &&
           std::abs(player.GetRect().y + player.GetRect().h - floorY) < 112.0f;
}
}

void Campaign::Start(Player& player, bool newGame) {
    savePath = ProgressPath();
    chapter = 0;
    jewels = 0;
    offered = false;
    if (!newGame) LoadSave();
    LoadChapter(player, true);
    if (offered) scene = Scene::Complete;
}

std::optional<int> Campaign::SavedChapter() const {
    const auto save = ReadProgress(savePath.empty() ? ProgressPath() : savePath);
    return save ? std::optional<int>{save->chapter} : std::nullopt;
}

void Campaign::RenderTitleBackdrop(Renderer& renderer, float time) const {
    const Camera camera{200, 0};
    if (!backgrounds.Draw(renderer, camera, 0, time))
        DrawClimate(renderer, camera, 0, time);
    DrawWeather(renderer, 0, time);
}

void Campaign::LoadBackgrounds(Renderer& renderer) { backgrounds.Load(renderer); }

void Campaign::StartCombatAudio() {
    combatAudio.Start();
    battle.SetAudio(&combatAudio);
    sideBattle.SetAudio(&combatAudio);
}

const TileMap& Campaign::Map() const {
    if (!sideRoute) return map;
    return *sideRoute == RouteKind::Secret ? secretMap : sideMap;
}

int Campaign::NearbyRoute(const Player& player) const {
    if (scene != Scene::Play || escaping || sideRoute || player.GetHealth().IsDead()) return -1;
    const auto& p = player.GetRect();
    if (authored) {
        const auto& portals = authored->routeCheckpoints;
        for (int i = 0; i < static_cast<int>(portals.size()); ++i) {
            const auto point = portals[i];
            if (NearExit(player, (point.col + 0.5f) * TileMap::TileSize, point.row * TileMap::TileSize))
                return i;
        }
        return -1;
    }
    for (int segment = 0; segment < 3; ++segment) {
        const int col = segment * SegmentWidth + 2;
        const float x = (col + 0.5f) * TileMap::TileSize;
        if (std::abs(MidX(p) - x) < 100 && std::abs(p.y + p.h - FloorRow * 64.0f) < 90) return segment;
    }
    return -1;
}

void Campaign::EnterRoute(Player& player, int segment, RouteKind kind) {
    routeSegment = segment;
    sideRoute = kind;
    sideMap.LoadFromStrings(BuildSideRoute(kind, chapter, segment));
    secretMap.LoadFromStrings(BuildSideRoute(RouteKind::Secret, chapter, segment));
    secretFound = false;
    authoredReturn.reset();
    if (authored) {
        const auto& portals = authored->routeCheckpoints;
        authoredReturn = segment + 1 < static_cast<int>(portals.size()) ? portals[segment + 1] : authored->exit;
    } else {
        const int start = segment * SegmentWidth;
        returnColumn = segment < 2 ? (segment + 1) * SegmentWidth + 2 : ExitColumn - 2;
        for (const auto& enemy : GetChapter(chapter).enemies) {
            if (enemy.kind >= EnemyKind::Warden && enemy.column > start + 3 && enemy.column < returnColumn)
                returnColumn = std::max(start + 5, enemy.column - 3);
        }
    }
    const Element element = static_cast<Element>((chapter + segment + (kind == RouteKind::Sky ? 2 : 1)) % 5);
    const std::array<EnemySpawn, 2> guards{{
        {9, kind == RouteKind::Sky ? EnemyKind::Archer : EnemyKind::Caster, element, FloorRow},
        {19, EnemyKind::Shield, static_cast<Element>((static_cast<int>(element) + 2) % 5), FloorRow},
    }};
    sideBattle.Load(guards);
    player.PlaceAt(2.5f * TileMap::TileSize, FloorRow * TileMap::TileSize);
    routeInteract = false;
    hold = 0.0f;
}

void Campaign::LeaveRoute(Player& player) {
    if (authoredReturn) {
        const auto point = *authoredReturn;
        player.PlaceAt((point.col + 0.5f) * TileMap::TileSize, point.row * TileMap::TileSize);
    } else {
        const auto landing = [&](int col) {
            if (col < 2 || col > ExitColumn) return false;
            return map.IsSolid(col, FloorRow) && map.GetTile(col, FloorRow - 1) != Tile::Spike &&
                   map.GetTile(col, FloorRow - 1) != Tile::Hazard && !map.IsSolid(col, FloorRow - 1) &&
                   !map.IsSolid(col, FloorRow - 2) && map.IsSolid(col - 1, FloorRow) &&
                   map.IsSolid(col + 1, FloorRow);
        };
        int column = returnColumn;
        while (column > 2 && !landing(column)) --column;
        player.PlaceAt((column + 0.5f) * TileMap::TileSize, FloorRow * TileMap::TileSize);
    }
    authoredReturn.reset();
    sideRoute.reset();
    routeInteract = false;
    hold = 0.0f;
}

void Campaign::UpdateRoute(float dt, Player& player) {
    const auto kind = *sideRoute;
    player.Update(dt, Map(), kind == RouteKind::Underwater ? 0.77f : 1.0f,
                  kind == RouteKind::Sky ? std::sin(clock) * 25.0f : 0.0f, kind == RouteKind::Underwater);
    if (kind != RouteKind::Secret) sideBattle.Update(dt, player, Map());
    if (!routeInteract) return;
    routeInteract = false;
    if (player.GetHealth().IsDead()) return;
    const float x = MidX(player.GetRect());
    if (kind == RouteKind::Underwater && !secretFound &&
        std::abs(x - (SecretDoor + 0.5f) * 64) < 75 && player.GetRect().y > 468) {
        secretFound = true;
        sideRoute = RouteKind::Secret;
        player.PlaceAt(2.5f * 64, FloorRow * 64.0f);
    } else if (std::abs(x - (SideRouteExit + 0.5f) * 64) < 95) {
        if (kind == RouteKind::Secret) {
            sideRoute = RouteKind::Underwater;
            sideBattle.RefillMud();
            player.PlaceAt((SecretDoor + 0.5f) * 64, FloorRow * 64.0f);
        } else {
            LeaveRoute(player);
        }
    }
}

void Campaign::Shutdown() {
    backgrounds.Shutdown();
    music.Stop();
    combatAudio.Stop();
}

void Campaign::LoadChapter(Player& player, bool resetHealth) {
    const auto& current = GetChapter(chapter);
    sideRoute.reset();
    authored.reset();
    exitX = legacyExitX;
    exitY = legacyExitY;
    player.StartSection(resetHealth);
    if (chapter == 0) {
        std::filesystem::path path = "Levels/chapter01.txt";
        if (!std::filesystem::exists(path)) {
            if (const char* base = SDL_GetBasePath()) path = std::filesystem::path(base) / path;
        }
        authored = LoadLevelFile(path);
        map.LoadFromStrings(authored->tiles, true);
        battle.Load(authored->enemies);
        battle.ScatterCrates(authored->crateSites);
        exitX = (authored->exit.col + 0.5f) * TileMap::TileSize;
        exitY = authored->exit.row * TileMap::TileSize;
        player.PlaceAt((authored->spawn.col + 0.5f) * TileMap::TileSize, authored->spawn.row * TileMap::TileSize);
    } else {
        map.LoadFromStrings(BuildChapterMap(current));
        std::vector<EnemySpawn> roster(current.enemies.begin(), current.enemies.end());
        if (current.dungeon) roster.push_back({current.dungeon->guard, EnemyKind::Caster,
                                              current.dungeon->element, DungeonFloor});
        battle.Load(roster, chapter == 8, &current);
    }
    music.Start(chapter, chapter == 9);
    if (authored) UpdateForestObjects(*authored, map, player.GetRect(), 0, false);
    scene = Scene::Opening;
    line = 0;
    clock = hold = offerClock = 0.0f;
    escaping = mapVisible = interact = lampLit = false;
}

void Campaign::BeginEscape(Player& player) {
    map.LoadFromStrings(BuildChapterMap(GetChapter(chapter), true));
    battle.Load({});
    player.StartSection(false);
    escaping = true;
    scene = Scene::Play;
    hold = 0.0f;
}

void Campaign::ReadInput(const Input& input, Player& player) {
    if (input.IsKeyPressed(SDLK_M)) music.ToggleMute();
    if (input.IsKeyPressed(SDLK_TAB) && scene == Scene::Play) mapVisible = !mapVisible;
    if (scene == Scene::Play && input.IsKeyPressed(SDLK_R)) {
        LoadChapter(player, true);
        return;
    }
    if (scene == Scene::Complete && input.IsKeyPressed(SDLK_N)) {
        chapter = 0;
        jewels = 0;
        offered = false;
        Save();
        LoadChapter(player, true);
        return;
    }
    if (input.IsKeyPressed(SDLK_RETURN) && scene != Scene::Play) Confirm(player);
    interact = input.IsKeyDown(SDLK_E);
    if (scene == Scene::Play && !mapVisible) {
        if (sideRoute) {
            routeInteract |= input.IsKeyPressed(SDLK_E);
            player.ReadInput(input);
            if (*sideRoute != RouteKind::Secret) sideBattle.ReadInput(input);
        } else {
            const bool upper = input.IsKeyPressed(SDLK_U);
            const bool lower = input.IsKeyPressed(SDLK_I);
            if (upper || lower) {
                const int segment = NearbyRoute(player);
                if (segment >= 0) {
                    EnterRoute(player, segment, upper ? RouteKind::Sky : RouteKind::Underwater);
                    return;
                }
            }
            player.ReadInput(input);
            battle.ReadInput(input);
        }
    }
}

void Campaign::Confirm(Player& player) {
    const auto& current = GetChapter(chapter);
    switch (scene) {
        case Scene::Opening:
            if (++line >= current.opening.size()) scene = Scene::Play;
            break;
        case Scene::Closing:
            if (++line >= current.closing.size()) {
                if (chapter == ChapterCount - 1) BeginEscape(player);
                else {
                    ++chapter;
                    Save();
                    LoadChapter(player, true);
                }
            }
            break;
        case Scene::Offer:
            if (line < std::size(offerLines)) ++line;
            break;
        case Scene::Ending:
            if (++line >= std::size(endingLines)) {
                scene = Scene::Complete;
                Save();
            }
            break;
        default: break;
    }
}

void Campaign::ReachExit() {
    hold = 0.0f;
    line = 0;
    if (escaping) {
        scene = Scene::Offer;
    } else {
        jewels |= GetChapter(chapter).jewels;
        scene = Scene::Closing;
    }
}

void Campaign::Update(float dt, Player& player) {
    music.Update();
    clock += dt;
    if (scene == Scene::Offer && line == std::size(offerLines)) {
        offerClock = interact ? offerClock + dt : 0.0f;
        if (offerClock >= 2.0f) {
            offered = true;
            jewels = 0;
            scene = Scene::Ending;
            line = 0;
        }
        return;
    }
    if (scene != Scene::Play || mapVisible) return;
    if (sideRoute) {
        UpdateRoute(dt, player);
        return;
    }

    if (authored) UpdateForestObjects(*authored, map, player.GetRect(), clock, interact);
    const bool carrying = chapter == 5 && player.GetRect().x < SegmentWidth * TileMap::TileSize;
    const float gust = authored ? CanopyWind(player.GetRect(), clock) : chapter == 2 || chapter == 7 ? std::max(0.0f, std::sin(clock * 0.83f)) * 85.0f : 0.0f;
    int oldCol, oldRow;
    player.GetCheckPointTile(oldCol, oldRow);
    player.Update(dt, map, carrying ? 0.9f : 1.0f, gust * 0.4f);
    int col, row;
    player.GetCheckPointTile(col, row);
    if (col != oldCol || row != oldRow) battle.RefillMud();
    if (authored) ApplyTraps(authored->traps, player, clock);
    battle.Update(dt, player, map, gust, !carrying);
    if ((authored ? authored->lightning.has_value() : chapter == 5 || chapter == 7) &&
        std::fmod(clock, 6.0f) > 5.8f) {
        const float lightningX = (authored ? authored->lightning->col + 0.5f : 42.0f) * TileMap::TileSize;
        const auto& body = player.GetRect();
        const bool inColumn = !authored || (body.y + body.h > 40 &&
                              body.y < authored->lightning->row * TileMap::TileSize);
        if (inColumn && std::abs(MidX(body) - lightningX) < 44.0f)
            player.TakeDamage(50, lightningX);
    }
    if (chapter == 6 && !battle.BossStanding() && interact && NearExit(player, exitX - 210.0f, exitY))
        lampLit = true;
    if (!player.GetHealth().IsDead() && !battle.BossStanding() && battle.PillarsSolved() && NearExit(player, exitX, exitY) && interact) {
        hold += dt;
        if (hold >= 1.5f) ReachExit();
    } else {
        hold = 0.0f;
    }
}

void Campaign::DrawMap(Renderer& renderer, const Player& player) const {
    constexpr float left = 120, top = 155;
    const auto& region = GetChapter(chapter);
    const int mapRows = static_cast<int>(map.PixelHeight() / TileMap::TileSize);
    const int mapCols = static_cast<int>(map.PixelWidth() / TileMap::TileSize);
    int drawnCols = mapCols;
    if (authored) {
        drawnCols = 1;
        for (const auto& row : authored->tiles) {
            const auto end = row.find_last_not_of('.');
            if (end != std::string::npos) drawnCols = std::max(drawnCols, static_cast<int>(end) + 1);
        }
    }
    const float tile = authored ? std::min(1020.0f / drawnCols, 475.0f / mapRows) : 17.0f;
    const float origin = authored ? left + (1020 - drawnCols * tile) / 2 : left;
    const float scale = tile / 17.0f;
    const float legend = top + mapRows * tile + 11;
    Rect(renderer, {88, 112, 1104, legend - 51}, {15, 18, 35, 255});
    Text(renderer, left, 131, region.title.data());
    Text(renderer, 1008, 131, "TAB  CLOSE MAP");
    for (int row = 0; row < mapRows; ++row) {
        for (int col = 0; col < drawnCols; ++col) {
            const float x = origin + col * tile, y = top + row * tile;
            const auto cell = [&](SDL_FRect r, SDL_Color c) {
                Rect(renderer, {x + (r.x - x) * scale, y + (r.y - y) * scale, r.w * scale, r.h * scale}, c);
            };
            switch (map.GetTile(col, row)) {
                case Tile::Ladder: cell({x + 5, y, 6, 17}, {174, 139, 95, 255}); break;
                case Tile::OneWay: cell({x, y, 16, 4}, {163, 139, 112, 255}); break;
                case Tile::Deck: cell({x, y + 2, 16, 13}, {143, 113, 159, 255}); break;
                case Tile::RampUp:
                case Tile::RampDown:
                    for (int step = 0; step < 4; ++step) {
                        const bool up = map.GetTile(col, row) == Tile::RampUp;
                        const float height = (up ? step + 1 : 4 - step) * 4.0f;
                        cell({x + step * 4.0f, y + 16.0f - height, 4, height},
                             {112, 147, 172, 255});
                    }
                    break;
                case Tile::Solid: cell({x, y, 16, 16}, {77, 91, 123, 255}); break;
                case Tile::Checkpoint: cell({x + 5, y + 3, 6, 12}, {110, 234, 190, 255}); break;
                case Tile::Spike:
                    cell({x + 2, y + 12, 12, 3}, {242, 92, 119, 255});
                    cell({x + 4, y + 8, 8, 4}, {242, 92, 119, 255});
                    cell({x + 7, y + 4, 2, 5}, {242, 92, 119, 255});
                    break;
                case Tile::Hazard:
                    cell({x + 4, y + 10, 9, 5}, {255, 121, 66, 255});
                    cell({x + 7, y + 5, 4, 8}, {255, 182, 90, 255});
                    break;
                case Tile::Empty: break;
            }
        }
    }
    for (const auto& spawn : authored ? std::span<const EnemySpawn>(authored->enemies) : region.enemies) {
        if (!escaping && (spawn.kind < EnemyKind::Warden || battle.BossStanding()))
            Rect(renderer, {origin + spawn.column * tile + 4 * scale, top + ((spawn.floor >= 0 ? spawn.floor : ChapterSurface(region, spawn.column)) - 2) * tile + 9 * scale,
                            8 * scale, 8 * scale},
                 Color(spawn.element));
    }
    const auto& box = player.GetRect();
    Rect(renderer, {origin + MidX(box) / TileMap::TileSize * tile - 3,
                    top + MidY(box) / TileMap::TileSize * tile - 3, 7, 7}, {248, 249, 255, 255});
    Rect(renderer, {origin + exitX / TileMap::TileSize * tile - 3.5f * scale, top + (exitY / TileMap::TileSize - 2) * tile, 8 * scale, 17 * scale}, {248, 210, 100, 255});
    if (!authored && region.dungeon && !escaping) {
        const auto& dungeon = *region.dungeon;
        Rect(renderer, {left + dungeon.guard * tile + 4, top + (DungeonFloor - 2) * tile + 9, 8, 8},
             Color(dungeon.element));
    }
    Text(renderer, left, legend, "WHITE  YOU     GREEN  CHECKPOINT     COLORED DOT  ENEMY START     GOLD  EXIT");
    Text(renderer, left, legend + 18, "PINK TEETH  SPIKES     ORANGE FLAME  FIRE     VIOLET  ROOFS AND BRIDGES");
    if (!escaping)
        Text(renderer, left, legend + 36, authored
             ? "W/S LADDER   S+SPACE DROP   U SKY CROSSING   I UNDERWATER PASSAGE"
             : "AT A SURFACE CHECKPOINT  U  SKY CROSSING    I  UNDERWATER PASSAGE");
}

void Campaign::DrawStory(Renderer& renderer) const {
    if (scene == Scene::Play) return;
    if (scene == Scene::Complete) {
        Rect(renderer, {0, 0, 1280, 720}, {10, 10, 22, 255});
        SDL_SetRenderScale(renderer.GetSDLRenderer(), 3, 3);
        Text(renderer, 146, 104, "TO BE CONTINUED.");
        SDL_SetRenderScale(renderer.GetSDLRenderer(), 1, 1);
        Text(renderer, 501, 391, "N  NEW CAMPAIGN     ESC  QUIT");
        return;
    }

    if (scene == Scene::Ending && line > 0) DrawChamber(renderer, line, clock);
    const auto& current = GetChapter(chapter);
    const bool readyToOffer = scene == Scene::Offer && line >= std::size(offerLines);
    const char* heading = scene == Scene::Opening ? current.title.data()
        : scene == Scene::Closing ? "CHAPTER EPILOGUE"
        : scene == Scene::Offer ? "THE SEAL-ENGINE" : "THE SECRET CHAMBER";
    const char* caption = readyToOffer ? "Offer the five jewels."
        : scene == Scene::Offer ? offerLines[line].data()
        : scene == Scene::Opening ? current.opening[line].data()
        : scene == Scene::Closing ? current.closing[line].data() : endingLines[line].data();
    Rect(renderer, {100, 495, 1080, 166}, {14, 17, 32, 255});
    Rect(renderer, {100, 495, 1080, 3}, {179, 146, 214, 255});
    Text(renderer, 128, 518, heading, {222, 183, 248, 255});
    Text(renderer, 128, 552, caption);
    if (readyToOffer) {
        Text(renderer, 128, 590, "HOLD E  OFFER");
        Rect(renderer, {128, 610, 200 * std::min(1.0f, offerClock / 2.0f), 5}, {238, 208, 134, 255});
    } else {
        Text(renderer, 128, 608, "ENTER  CONTINUE", {177, 185, 214, 255});
    }
}

void Campaign::DrawRoute(Renderer& renderer, const Camera& camera, Player& player, const Texture* materials) {
    const auto kind = *sideRoute;
    const int landscape = kind == RouteKind::Sky ? 7 : kind == RouteKind::Underwater ? 5 : 4;
    DrawClimate(renderer, camera, landscape, clock, backgrounds.Draw(renderer, camera, landscape, clock));
    if (kind == RouteKind::Underwater) {
        Rect(renderer, {0, 0, 1280, 720}, {6, 56, 91, 146});
        for (int i = 0; i < 44; ++i) {
            const float x = std::fmod(i * 137.17f + clock * (15 + i % 7), 1280.0f);
            const float y = 720 - std::fmod(i * 43.0f + clock * (25 + i % 11), 720.0f);
            Rect(renderer, {x, y, 2.0f + i % 3, 2.0f + i % 3}, {145, 222, 255, 135});
        }
    } else {
        DrawWeather(renderer, landscape, clock);
    }
    SDL_SetRenderScale(renderer.GetSDLRenderer(), WorldZoom, WorldZoom);
    int col, row;
    player.GetCheckPointTile(col, row);
    Map().Render(renderer, camera, static_cast<int>(1280 / WorldZoom), static_cast<int>(720 / WorldZoom),
                 col, row, landscape, clock, materials, backgrounds.TerrainEdges());
    const float exit = (SideRouteExit + 0.5f) * 64;
    Art::DrawSigil(renderer, camera, {exit, (FloorRow - 1) * 64.0f}, 30, clock, {240, 207, 151, 255});
    if (kind == RouteKind::Underwater && !secretFound)
        Art::DrawSigil(renderer, camera, {(SecretDoor + 0.5f) * 64, (FloorRow - 1) * 64.0f},
                       12, clock, {126, 242, 210, 166});
    if (kind != RouteKind::Underwater) {
        DrawGroundWeather(renderer, camera, Map(), landscape, clock, 1280 / WorldZoom);
        SDL_SetRenderScale(renderer.GetSDLRenderer(), 1, 1);
        DrawWeather(renderer, landscape, clock, true);
        SDL_SetRenderScale(renderer.GetSDLRenderer(), WorldZoom, WorldZoom);
    }
    player.Render(renderer, camera);
    if (kind != RouteKind::Secret) sideBattle.Render(renderer, camera, player, WorldZoom);
    SDL_SetRenderScale(renderer.GetSDLRenderer(), 1, 1);
    const char* name = kind == RouteKind::Sky ? "SKY ISLANDS" : kind == RouteKind::Underwater
        ? "SUBMERGED PASSAGE" : "SECRET LAND / THE QUIET HOLLOW";
    Text(renderer, 854, 26, name);
    const float x = MidX(player.GetRect());
    if (player.GetHealth().IsDead()) Text(renderer, 483, 552, "OUT OF HEARTS   /   R RESTART CHAPTER");
    else if (std::abs(x - exit) < 95)
        Text(renderer, 472, 550, kind == RouteKind::Secret ? "E  RETURN TO THE PASSAGE" : "E  RETURN TO THE SURFACE");
    else if (kind == RouteKind::Underwater && !secretFound &&
             std::abs(x - (SecretDoor + 0.5f) * 64) < 75 && player.GetRect().y > 468)
        Text(renderer, 472, 550, "E  ENTER THE HIDDEN ARCH");
    Text(renderer, 24, 693, kind == RouteKind::Underwater
        ? "A/F SWIM   HOLD SPACE RISE   RELEASE SPACE SINK   J THROW   K BLADE"
        : "SPACE JUMP   J THROW   K BLADE   E INTERACT");
    if (mapVisible) {
        constexpr float scale = 34.0f;
        Rect(renderer, {187, 75, 906, 549}, {15, 18, 35, 250});
        Text(renderer, 211, 96, "ROUTE MAP  /  TAB TO CLOSE");
        for (int r = 0; r < 13; ++r) for (int c = 0; c < SideRouteColumns; ++c) {
            const auto tile = Map().GetTile(c, r);
            if (tile == Tile::Empty) continue;
            Rect(renderer, {211 + c * scale, 133 + r * scale, scale - 1, scale - 1},
                 tile == Tile::Checkpoint ? SDL_Color{90, 206, 168, 255} :
                 (tile == Tile::Spike || tile == Tile::Hazard) ? SDL_Color{219, 95, 90, 255} :
                 SDL_Color{80, 99, 130, 255});
        }
        Rect(renderer, {211 + x / 64 * scale, 133 + MidY(player.GetRect()) / 64 * scale, 7, 7}, {255, 255, 255, 255});
        Rect(renderer, {211 + exit / 64 * scale, 133 + (FloorRow - 1) * scale, 6, 23}, {245, 204, 104, 255});
    }
}

void Campaign::Render(Renderer& renderer, const Camera& camera, Player& player, const Texture* materials) {
    if (sideRoute) {
        DrawRoute(renderer, camera, player, materials);
        return;
    }
    const bool painted = backgrounds.Draw(renderer, camera, chapter, clock);
    DrawClimate(renderer, camera, chapter, clock, painted);
    const bool outdoors = !authored || player.GetRect().y + player.GetRect().h < 30 * TileMap::TileSize;
    if (outdoors) DrawWeather(renderer, chapter, clock);
    SDL_SetRenderScale(renderer.GetSDLRenderer(), WorldZoom, WorldZoom);
    if (authored && backgrounds.Depths().Get()) {
        for (int tier = 0; tier < 7; ++tier) {
            if (tier == 3) continue; // The painted forest is the ground layer.
            const int row = tier < 3 ? (tier == 0 ? 0 : 2 + tier * 7) : 30 + (tier - 4) * 7;
            const int panel = tier < 3 ? tier + 3 : tier - 4;
            const float height = tier == 6 ? 768.0f : tier == 0 ? 576.0f : 448.0f;
            if (row * 64 - camera.y > 720 / WorldZoom || row * 64 + height < camera.y) continue;
            const SDL_FRect source{0, panel * 256.0f, 512, 256};
            const float x = -std::fmod(camera.x * (tier < 3 ? 0.24f + tier * 0.08f : 0.4f), 896.0f);
            for (int n = 0; n < 4; ++n)
                renderer.DrawTexture(backgrounds.Depths(), {x + n * 896, row * 64 - camera.y,
                                     896, height}, &source);
        }
    }
    DrawLandmarks(renderer, camera, chapter, clock, backgrounds.Details(),
                   authored ? &*authored : nullptr, authored ? &map : nullptr);
    if (!escaping) DrawRouteStructures(renderer, camera, chapter, clock, backgrounds.Details(),
                   authored ? &*authored : nullptr, authored ? &map : nullptr);
    int col, row;
    player.GetCheckPointTile(col, row);
    if (const auto& dungeon = GetChapter(chapter).dungeon; !authored && dungeon && !escaping) {
        const float x = dungeon->first * TileMap::TileSize;
        const float w = (dungeon->last - dungeon->first + 1) * TileMap::TileSize;
        World(renderer, camera, {x, FloorRow * 64.0f, w, (DungeonFloor - FloorRow) * 64.0f},
              {14, 11, 24, 255});
        for (int col = dungeon->first; col <= dungeon->last; ++col) {
            const float px = col * 64.0f;
            const float y = (DungeonFloor - 3) * 64.0f;
            World(renderer, camera, {px + 8, y, 8, 192}, {31, 25, 49, 255});
            if ((col - dungeon->first) % 4 == 2) {
                const float pulse = std::sin(clock * 9.0f + col) * 4.0f;
                Art::DrawSigil(renderer, camera, {px + 20, y + 66}, 12.0f + pulse, clock,
                               {237, 137, 74, 230});
                World(renderer, camera, {px + 18, y + 69, 5, 15}, {195, 108, 55, 255});
            }
        }
    }
    map.Render(renderer, camera, static_cast<int>(1280 / WorldZoom), static_cast<int>(720 / WorldZoom),
               col, row, chapter, clock, materials, backgrounds.TerrainEdges(), authored ? &backgrounds.ForestArt() : nullptr);
    if (authored && backgrounds.ForestArt().Get()) {
        const auto& atlas = backgrounds.ForestArt();
        for (const auto& crate : battle.Crates()) {
            SDL_FRect box = crate.box;
            box.x -= camera.x;
            box.y -= camera.y;
            if (crate.brokenAt < 0) ForestArt::Draw(renderer, atlas, ForestArt::Crate, box);
            else if (const float age = battle.Time() - crate.brokenAt; age < 1.2f) {
                box.y -= 40 * std::sin(age * 2.5f);
                ForestArt::Draw(renderer, atlas, ForestArt::Coin, {box.x+10, box.y, 32, 32});
                Text(renderer, box.x+37, box.y+6, ("+" + std::to_string(crate.reward)).c_str());
            }
        }
        for (const auto& trap : authored->traps) {
            const auto pulse = SampleTrap(trap, clock);
            const float x = pulse.source.x-camera.x, y = pulse.source.y-camera.y;
            const double angle = trap.dx < 0 ? 180 : trap.dy < 0 ? -90 : trap.dy > 0 ? 90 : 0;
            const auto draw = [&](int frame, SDL_FRect dest) {
                SDL_FRect src{float(frame%6*128), float(frame/6*128), 128, 128};
                SDL_RenderTextureRotated(renderer.GetSDLRenderer(), atlas.Get(), &src, &dest, angle, nullptr, SDL_FLIP_NONE);
            };
            draw(ForestArt::Nozzle,{x-24,y-24,48,48});
            const auto color = Color(trap.element);
            if (pulse.phase >= 2.5f && pulse.phase < 3.6f) {
                for (float d = 15 + std::fmod(clock*48,24.0f); d < trap.length*64; d+=24) {
                    const float xx=x+trap.dx*d, yy=y+trap.dy*d;
                    Rect(renderer,{xx-2,yy-2,5,5},color);
                }
            } else if (pulse.phase >= 3.6f && pulse.phase < 4.5f) {
                const float reach = trap.dx ? pulse.hit.w : pulse.hit.h;
                const int frame = ForestArt::FirstJet + static_cast<int>(trap.element)*4 + int(clock*14)%4;
                for (float d=0; d<reach; d+=64) {
                    const float w=std::min(64.0f,reach-d), center=d+w/2;
                    draw(frame,{x+trap.dx*center-w/2,y+trap.dy*center-48,w,96});
                }
            }
        }
        for (const auto& obj : authored->objects) {
            const auto [column, floor] = obj.at;
            SDL_FRect dest{column * 64 - camera.x, floor * 64 - camera.y - 64, 64, 64};
            if (obj.kind == ForestKind::Gate) {
                const float height = obj.active ? 16.0f : 192.0f;
                ForestArt::Draw(renderer, backgrounds.ForestArt(), ForestArt::Grille,
                                {dest.x, dest.y - 128, 64, height});
                continue;
            }
            ForestArt::Frame frame = ForestArt::Scroll;
            if (obj.kind == ForestKind::Scroll) {
                if (obj.active) continue;
                dest.y += 4 * std::sin(clock * 3 + column);
            } else if (obj.kind == ForestKind::Lever) {
                frame = obj.active ? ForestArt::PulledLever : ForestArt::Lever;
                if (!obj.active && std::abs(MidX(player.GetRect()) - (column + 0.5f)*64) < 100 &&
                    std::abs(player.GetRect().y + player.GetRect().h - floor*64) < 100)
                    Text(renderer, dest.x-9, dest.y-7, "E  PULL");
            } else {
                const float phase = VentPhase(clock, column);
                frame = phase >= 3 ? ForestArt::Flame : phase > 2 ? ForestArt::HotVent : ForestArt::ColdVent;
            }
            ForestArt::Draw(renderer, backgrounds.ForestArt(), frame, dest);
        }
    }
    if (authored) {
        for (const auto point : authored->routeCheckpoints) {
            const float x = (point.col + 0.5f) * TileMap::TileSize;
            const float y = point.row * TileMap::TileSize;
            Art::DrawSigil(renderer, camera, {x + 47, y - 128}, 13, clock, {204, 202, 255, 255});
            Art::DrawSigil(renderer, camera, {x + 47, y - 64}, 13, -clock, {87, 193, 222, 255});
        }
    } else if (!escaping) for (int segment = 0; segment < 3; ++segment) {
        const float x = (segment * SegmentWidth + 2.5f) * 64;
        Art::DrawSigil(renderer, camera, {x + 47, (FloorRow - 2) * 64.0f}, 13, clock, {204, 202, 255, 255});
        Art::DrawSigil(renderer, camera, {x + 47, (FloorRow - 1) * 64.0f}, 13, -clock, {87, 193, 222, 255});
    }
    const SDL_Color exitColor = (battle.BossStanding() || !battle.PillarsSolved()) ? SDL_Color{232, 97, 116, 255} : SDL_Color{246, 217, 128, 255};
    if (authored && backgrounds.ForestArt().Get()) {
        ForestArt::Draw(renderer, backgrounds.ForestArt(), ForestArt::Exit,
                        {exitX-camera.x-80,exitY-camera.y-154,160,154});
    } else {
        World(renderer, camera, {exitX - 38, exitY - 100, 10, 100}, {71, 67, 95, 255});
        World(renderer, camera, {exitX + 28, exitY - 100, 10, 100}, {71, 67, 95, 255});
        World(renderer, camera, {exitX - 30, exitY - 102, 60, 8}, exitColor);
        for (int i = 0; i < 4; ++i)
            World(renderer, camera, {exitX - 29 + i * 3.0f, exitY - 107 - i * 5.0f, 58 - i * 6.0f, 6}, {78, 73, 103, 255});
    }
    Art::DrawSigil(renderer, camera, {exitX, exitY - 67}, 22, clock, exitColor);
    if (chapter == 6 && !battle.BossStanding())
        World(renderer, camera, {exitX - 218, exitY - 42, 16, 38}, lampLit ? exitColor : SDL_Color{99, 86, 105, 255});
    if (GetChapter(chapter).jewels && scene != Scene::Closing) {
        const auto element = chapter == 3 ? Element::Electric : static_cast<Element>(chapter);
        const float bob = std::sin(clock * 3.3f) * 7.0f;
        Art::DrawProjectile(renderer, camera, {exitX - 10, exitY - 77 + bob, 20, 20},
                            1, clock * 0.5f, element, true);
    }
    if (authored ? authored->lightning.has_value() : chapter == 5 || chapter == 7) {
        const float cycle = std::fmod(clock, 6.0f);
        if (cycle > 4.8f) {
            const float lightningX = (authored ? authored->lightning->col + 0.5f : 42.0f) * TileMap::TileSize;
            const float floor = authored ? authored->lightning->row * TileMap::TileSize : exitY;
            World(renderer, camera, {lightningX - 24, floor - 7, 48, 7}, {255, 215, 98, 255});
            if (cycle > 5.8f) World(renderer, camera, {lightningX - 3, 40, 6, floor - 40}, {250, 243, 213, 255});
        }
    }
    DrawGroundWeather(renderer, camera, map, chapter, clock, 1280 / WorldZoom);
    SDL_SetRenderScale(renderer.GetSDLRenderer(), 1, 1);
    if (outdoors) DrawWeather(renderer, chapter, clock, true);
    SDL_SetRenderScale(renderer.GetSDLRenderer(), WorldZoom, WorldZoom);
    player.Render(renderer, camera);
    battle.Render(renderer, camera, player, WorldZoom);
    const auto& current = GetChapter(chapter);
    const std::string label = std::to_string(chapter + 1) + " / " + std::string(current.title);
    Text(renderer, 881, 26, label.c_str());
    if (authored && scene == Scene::Play) {
        const int tier = std::clamp(static_cast<int>((player.GetRect().y + player.GetRect().h) / 64 - 2) / 7, 0, 6);
        constexpr std::array names{"SKY RUINS", "HIGH CANOPY", "BRANCHES", "FOREST FLOOR",
                                   "ROOT TUNNELS", "ICE CAVES", "BURIED TEMPLE"};
        int count = 0, total = 0;
        for (const auto& obj : authored->objects) if (obj.kind == ForestKind::Scroll) {
            ++total;
            if (obj.active) ++count;
        }
        const std::string status = std::string(names[tier]) + "   SCROLLS " +
                                   std::to_string(count) + "/" + std::to_string(total) + "   COINS " + std::to_string(battle.Coins());
        Text(renderer, 881, 87, status.c_str());
    }
    Text(renderer, 881, 45, current.climate.data(), {212, 208, 230, 255});
    if (scene == Scene::Play)
        Text(renderer, 24, 693, "1-5 ELEMENT   J THROW   K BLADE   TAB MAP   M MUSIC");
    for (unsigned i = 0; i < colors.size(); ++i)
        Rect(renderer, {881.0f + i * 23, 64, 14, 14}, (jewels & (1u << i)) ? colors[i] : SDL_Color{70, 66, 92, 255});
    if (scene == Scene::Play && !mapVisible) {
        if (player.GetHealth().IsDead()) Text(renderer, 480, 475, "OUT OF HEARTS   /   R RESTART CHAPTER");
        else if (NearbyRoute(player) >= 0)
            Text(renderer, 328, 548, authored
                 ? "W  CANOPY   /   F  SAWMILL   /   S + SPACE  ROOTS      U OR I  SIDE ROUTES"
                 : "U  SKY ISLANDS   /   I  SUBMERGED PASSAGE   /   WALK  SURFACE");
        else if (NearExit(player, exitX, exitY)) {
            const char* prompt = battle.BossStanding() ? "DEFEAT THE BOSS TO CONTINUE"
                : !battle.PillarsSolved() ? "ACTIVATE THE FIVE PILLARS"
                : chapter == 3 ? "HOLD E  INSPECT AND TAKE THE JEWELS"
                : current.jewels ? "HOLD E  TAKE THE JEWEL"
                : chapter == 5 ? "HOLD E  LISTEN AT THE LIGHTHOUSE" : "HOLD E  CONTINUE";
            Text(renderer, 497, 550, prompt);
            if (hold > 0.0f) Rect(renderer, {497, 570, 150 * hold / 1.5f, 6}, exitColor);
        } else if (chapter == 6 && !battle.BossStanding() && NearExit(player, exitX - 210.0f, exitY)) {
            Text(renderer, 497, 550, lampLit ? "THE LAMP IS LIT" : "E  LIGHT A LAMP");
        }
    }
    if (mapVisible) DrawMap(renderer, player);
    DrawStory(renderer);
}

void Campaign::Save() const {
    if (savePath.empty()) return;
    const auto temporary = savePath + ".tmp";
    std::ofstream file(temporary, std::ios::trunc);
    file << "ShadowWorld1 " << chapter << ' ' << jewels << ' ' << offered << '\n';
    file.close();
    if (!file) return;
    std::error_code error;
    std::filesystem::rename(temporary, savePath, error);
    if (error) SDL_Log("Could not save campaign progress: %s", error.message().c_str());
}

void Campaign::LoadSave() {
    if (const auto save = ReadProgress(savePath)) {
        chapter = save->chapter;
        jewels = save->jewels;
        offered = save->complete;
    }
}
