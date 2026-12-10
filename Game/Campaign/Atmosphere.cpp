#include "Game/Campaign/Atmosphere.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include "Game/Campaign/Draw.hpp"
#include "Game/Campaign/Chapter.hpp"
#include "Game/Campaign/LevelFile.hpp"
#include "Game/Levels/TileMap.hpp"

namespace {
using namespace CampaignDraw;
struct Palette { SDL_Color high, low, far, near, accent; };
constexpr Palette palettes[] = {
    {{16,24,54,255},{66,116,133,255},{35,62,85,255},{19,39,55,255},{188,239,239,255}},
    {{13,39,45,255},{73,111,84,255},{31,67,58,255},{18,47,42,255},{171,207,150,255}},
    {{75,32,56,255},{239,140,80,255},{123,58,71,255},{71,35,53,255},{254,208,115,255}},
    {{26,14,30,255},{138,43,46,255},{74,27,38,255},{43,19,33,255},{255,106,48,255}},
    {{12,21,36,255},{39,79,61,255},{29,58,54,255},{18,41,39,255},{152,227,127,255}},
    {{13,22,47,255},{67,94,133,255},{37,49,84,255},{22,37,68,255},{150,207,253,255}},
    {{50,25,55,255},{184,104,73,255},{100,49,68,255},{61,33,57,255},{250,179,93,255}},
    {{31,25,71,255},{158,134,166,255},{80,72,117,255},{49,48,82,255},{245,223,154,255}},
    {{19,15,40,255},{96,38,64,255},{49,29,58,255},{28,21,44,255},{251,99,104,255}},
    {{22,17,47,255},{107,56,107,255},{66,39,76,255},{40,28,62,255},{253,188,242,255}},
};

SDL_Color Mix(SDL_Color a, SDL_Color b, float t) {
    const auto channel = [t](Uint8 x, Uint8 y) { return static_cast<Uint8>(x + (y - x) * t); };
    return {channel(a.r,b.r), channel(a.g,b.g), channel(a.b,b.b), 255};
}

void Peak(Renderer& renderer, float x, float base, float width, float height, SDL_Color color, float lean = 0) {
    const SDL_FColor c{color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
    const SDL_Vertex vertices[] = {
        {{x + lean, base - height}, c, {}}, {{x - width * 0.5f, base}, c, {}},
        {{x + width * 0.6f, base}, c, {}},
    };
    SDL_RenderGeometry(renderer.GetSDLRenderer(), nullptr, vertices, 3, nullptr, 0);
}

void Stroke(Renderer& renderer, float x, float y, float dx, float dy, float width, SDL_Color color) {
    const SDL_FColor c{color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
    const SDL_Vertex outline[] = {
        {{x, y}, c, {}}, {{x + width, y}, c, {}}, {{x + dx, y + dy}, c, {}},
        {{x + dx + width * 0.48f, y + dy}, c, {}},
    };
    constexpr int indices[]{0, 1, 2, 2, 1, 3};
    SDL_RenderGeometry(renderer.GetSDLRenderer(), nullptr, outline, 4, indices, 6);
}

void Disc(Renderer& renderer, float x, float y, float radius, SDL_Color color) {
    constexpr int sides = 32;
    constexpr float tau = 2.0f * std::numbers::pi_v<float>;
    const SDL_FColor tint{color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
    std::array<SDL_Vertex, sides + 1> vertices;
    std::array<int, sides * 3> indices;
    vertices[0] = {{x, y}, tint, {}};
    for (int i = 0; i < sides; ++i) {
        const float angle = tau * i / sides;
        vertices[i + 1] = {{x + std::cos(angle) * radius, y + std::sin(angle) * radius}, tint, {}};
        indices[i * 3] = 0;
        indices[i * 3 + 1] = i + 1;
        indices[i * 3 + 2] = (i + 1) % sides + 1;
    }
    SDL_RenderGeometry(renderer.GetSDLRenderer(), nullptr, vertices.data(), static_cast<int>(vertices.size()),
                       indices.data(), static_cast<int>(indices.size()));
}

void Detail(Renderer& renderer, const Texture& atlas, int cell, SDL_FRect dest, double sway = 0) {
    constexpr float size = 256;
    const SDL_FRect source{cell % 4 * size, cell / 4 * size, size, size};
    const SDL_FPoint pivot{dest.w * 0.5f, dest.h * 0.96f};
    SDL_RenderTextureRotated(renderer.GetSDLRenderer(), atlas.Get(), &source, &dest,
                             sway, &pivot, SDL_FLIP_NONE);
}

float Wrap(float x, float span) {
    return std::fmod(std::fmod(x, span) + span, span);
}
bool Rain(int chapter) { return chapter == 1 || chapter == 5 || chapter == 7 || chapter == 9; }

float Gust(float time) {
    return 0.55f + 0.29f * std::sin(time * 0.83f) + 0.16f * std::sin(time * 1.7f + 0.6f);
}

float Noise(unsigned seed) {
    seed = (seed ^ (seed >> 16)) * 0x7feb352du;
    seed = (seed ^ (seed >> 15)) * 0x846ca68bu;
    return static_cast<float>((seed ^ (seed >> 16)) & 0xffffu) / 65535.0f;
}

class WeatherBatch {
public:
    explicit WeatherBatch(Renderer& renderer) : raw(renderer.GetSDLRenderer()) {}
    ~WeatherBatch() { Flush(); }

    void Streak(SDL_FPoint head, SDL_FPoint tail, float width, SDL_Color color) {
        const float length = std::hypot(head.x - tail.x, head.y - tail.y);
        if (length < 0.01f) return;
        const SDL_FPoint edge{(tail.y - head.y) * width / length, (head.x - tail.x) * width / length};
        const SDL_FPoint a{head.x + edge.x, head.y + edge.y};
        const SDL_FPoint b{head.x - edge.x, head.y - edge.y};
        const SDL_Color transparent{color.r, color.g, color.b, 0};
        Triangle(a, b, tail, color, color, transparent);
    }

    void Soft(SDL_FPoint center, float rx, float ry, SDL_Color color) {
        constexpr int sides = 8;
        const SDL_Color transparent{color.r, color.g, color.b, 0};
        const auto edge = [&](int i) {
            const float a = i * 2.0f * std::numbers::pi_v<float> / sides;
            return SDL_FPoint{center.x + std::cos(a) * rx, center.y + std::sin(a) * ry};
        };
        for (int i = 0; i < sides; ++i)
            Triangle(center, edge(i), edge(i + 1), color, transparent, transparent);
    }

private:
    void Triangle(SDL_FPoint a, SDL_FPoint b, SDL_FPoint c, SDL_Color ca, SDL_Color cb, SDL_Color cc) {
        if (count + 3 > vertices.size()) Flush();
        const auto vertex = [](SDL_FPoint point, SDL_Color color) {
            return SDL_Vertex{point, {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f}, {}};
        };
        vertices[count++] = vertex(a, ca);
        vertices[count++] = vertex(b, cb);
        vertices[count++] = vertex(c, cc);
    }

    void Flush() {
        if (count) SDL_RenderGeometry(raw, nullptr, vertices.data(), static_cast<int>(count), nullptr, 0);
        count = 0;
    }

    SDL_Renderer* raw;
    std::array<SDL_Vertex, 2304> vertices;
    std::size_t count = 0;
};

}

void PaintedBackgrounds::Load(Renderer& renderer) {
    depths.Load(renderer.GetSDLRenderer(), "Assets/Scenery/FrozenDepths.png");
    forestArt.Load(renderer.GetSDLRenderer(), "Assets/Scenery/FrozenForest.png");
    north.Load(renderer.GetSDLRenderer(), "Assets/Backgrounds/NorthernRegions.png");
    south.Load(renderer.GetSDLRenderer(), "Assets/Backgrounds/SouthernRegions.png");
    scenery.Load(renderer.GetSDLRenderer(), "Assets/Scenery/WorldDetails.png");
    terrainEdges.Load(renderer.GetSDLRenderer(), "Assets/Terrain/TerrainEdges.png");
}

void PaintedBackgrounds::Shutdown() {
    depths.Destroy();
    forestArt.Destroy();
    north.Destroy();
    south.Destroy();
    scenery.Destroy();
    terrainEdges.Destroy();
}

bool PaintedBackgrounds::Draw(Renderer& renderer, const Camera& camera, int chapter, float time) const {
    const bool northern = chapter < 4;
    const Texture& atlas = northern ? north : south;
    if (!atlas.Get()) return false;
    constexpr float width = 1280.0f, height = 720.0f;
    constexpr float aspect = width / height;
    const int columns = northern ? 2 : 3;
    const int panel = northern ? chapter : chapter - 4;
    const float panelWidth = static_cast<float>(atlas.GetWidth()) / columns;
    const float panelHeight = atlas.GetHeight() * 0.5f;
    // Keep panel borders and their filtering pixels outside the sampled area.
    constexpr float padding = 10.0f;
    const float artWidth = panelWidth - 2.0f * padding;
    const float artHeight = panelHeight - 2.0f * padding;
    const float cropWidth = std::min(artWidth, artHeight * aspect) * 0.86f;
    const float cropHeight = cropWidth / aspect;
    const float x = std::clamp(0.18f + camera.x * 0.65f / 2560.0f + std::sin(time * 0.32f) * 0.065f, 0.0f, 1.0f);
    const float y = std::clamp(0.45f + camera.y / 900.0f + std::sin(time * 0.26f) * 0.045f, 0.0f, 1.0f);
    const SDL_FRect source{
        (panel % columns) * panelWidth + padding + (artWidth - cropWidth) * x,
        (panel / columns) * panelHeight + padding + (artHeight - cropHeight) * y,
        cropWidth, cropHeight,
    };
    const SDL_FRect viewport{0, 0, width, height};
    renderer.DrawTexture(atlas, viewport, &source);
    renderer.DrawRect(viewport, 12, 16, 31, 34);
    return true;
}

void DrawClimate(Renderer& renderer, const Camera& camera, int chapter, float time, bool painted) {
    const auto& palette = palettes[chapter];
    if (!painted) for (int y = 0; y < 720; y += 8)
        Rect(renderer, {0, static_cast<float>(y), 1280, 8}, Mix(palette.high, palette.low, y / 720.0f));
    const float horizon = 535.0f - camera.y * 0.25f;
    const float moonX = 982.0f - camera.x * 0.035f;
    if (!painted && chapter != 3)
        Disc(renderer, moonX, 165, chapter == 8 ? 53.0f : 39.0f, Mix(palette.accent, palette.low, 0.24f));

    if (!painted) for (int i = 0; i < 9; ++i) {
        const float x = Wrap(i * 224.0f - camera.x * 0.16f, 2016.0f) - 320.0f;
        Peak(renderer, x, horizon + 40.0f, 380.0f, 124.0f + (i * 79) % 185, palette.far);
    }
    for (int i = 0; i < 18; ++i) {
        if (painted && (i % 3 != 0 || (chapter != 0 && chapter != 1 && chapter != 4 && chapter != 6)))
            continue;
        const float x = Wrap(i * 114.0f - camera.x * (painted ? 0.53f : 0.35f), 2052.0f) - 110.0f;
        const float h = 78.0f + (i * 61) % 174;
        if (chapter == 0 || chapter == 4 || chapter == 6) {
            const float sway = std::sin(time * 1.38f + i * 0.66f) * (h * 0.076f)
                             + std::sin(time * 2.75f + i) * 3.1f;
            Stroke(renderer, x - 5, horizon + 60, sway, -h - 60, 11, palette.near);
            for (int branch = 0; branch < 4; ++branch) {
                const float bend = sway * (1.0f - branch * 0.19f);
                const float y = horizon - h + 28 + branch * 32;
                if (chapter == 4) {
                    Stroke(renderer, x + bend, y + 38, (branch % 2 ? 1 : -1) * (36 + bend), -42, 9, palette.near);
                } else if (chapter == 6) {
                    const auto foliage = Mix(palette.near, palette.accent, branch % 2 ? 0.25f : 0.38f);
                    Peak(renderer, x + bend + (branch % 2 ? 16 : -18), y + 20, 91 - branch * 5.0f,
                         53, foliage, bend * 0.7f);
                } else {
                    Peak(renderer, x + bend, y + 21, 48 + branch * 19.0f, 72, palette.near, bend * 0.62f);
                    Peak(renderer, x + bend * 1.1f, y - 6, 24 + branch * 9.0f, 41,
                         Mix(palette.near, palette.accent, 0.16f), bend * 0.62f);
                }
            }
        } else if (chapter == 1) {
            const float bend = 21.0f * std::sin(time * 1.73f + i * 0.45f) - 9.0f;
            Stroke(renderer, x, horizon + 60, bend, -h - 124, 8, palette.near);
            for (int leaf = 0; leaf < 5; ++leaf) {
                const float y = horizon - h - leaf * 17;
                const float direction = leaf % 2 ? 1.0f : -1.0f;
                Stroke(renderer, x + bend * 0.82f, y, direction * 41 + bend * 0.36f, -10 - leaf * 2,
                       7, Mix(palette.near, palette.accent, 0.20f));
            }
        } else if (chapter == 8 || chapter == 9 || (chapter == 5 && i % 5 == 0)) {
            Rect(renderer, {x, horizon - h, 58, h + 65}, palette.near);
            Peak(renderer, x + 30, horizon - h + 2, 75, 56, palette.near);
            Rect(renderer, {x + 26, horizon - h + 20, 6, 18}, palette.accent);
        } else if (chapter == 2 || chapter == 3 || chapter == 7) {
            Peak(renderer, x, horizon + 91, 214, h + 86, palette.near);
            if (chapter == 3) Peak(renderer, x - 20, 122, 207, 106, palette.near);
        } else {
            Rect(renderer, {x, horizon + 24, 127, 6}, Mix(palette.near, palette.accent, 0.22f));
            Rect(renderer, {x + 22, horizon + 42, 85, 3}, palette.far);
        }
    }
    if (!painted && chapter == 0) {
        const float tower = 730 - camera.x * 0.24f;
        Rect(renderer, {tower, horizon - 122, 40, 144}, palette.near);
        Peak(renderer, tower + 20, horizon - 120, 52, 37, palette.near);
        Rect(renderer, {tower + 15, horizon - 96, 9, 15}, {251, 175, 99, 255});
    }
    if (!painted) Rect(renderer, {0, horizon + 48, 1280, 156}, palette.near);
    if (chapter == 5 || chapter == 7) {
        auto haze = Mix(palette.low, palette.accent, chapter == 2 ? 0.25f : 0.05f);
        for (int i = 0; i < 15; ++i) {
            const float speed = chapter == 2 ? 91.0f : chapter == 5 ? 60.0f : 28.0f;
            const float x = Wrap(i * 231.73f + time * speed - camera.x * 0.22f, 2100.0f) - 420.0f;
            const float y = horizon - 110 + i * 8.0f + 13.0f * std::sin(time * 0.8f + i);
            haze.a = static_cast<Uint8>(22 + (i % 5) * 9);
            for (int j = 0; j < 4; ++j)
                Peak(renderer, x + j * 91, y + j * 3, 220, 17 + (i % 4) * 9.0f, haze, -30);
        }
    }
    if (chapter == 3 || chapter == 5 || chapter == 4) {
        auto surface = Mix(palette.low, palette.accent, chapter == 3 ? 0.65f : 0.22f);
        for (int i = 0; i < 22; ++i) {
            const float x = Wrap(i * 163.9f - camera.x * 0.5f + time * 42, 1610.0f) - 140.0f;
            const float y = horizon + 54.0f + (i % 7) * 15 + std::sin(time * 3.7f + i) * 7;
            surface.a = static_cast<Uint8>(38 + i % 4 * 32);
            Stroke(renderer, x, y, 30 + i % 4 * 7.0f, -3, 31, surface);
        }
    }
}

namespace {
int ScenerySupport(const TileMap& map, int col, int firstRow = 0) {
    for (int row = firstRow; row < map.PixelHeight() / TileMap::TileSize; ++row)
        if (map.HasSupport(col, row)) return row;
    return -1;
}
}

void DrawRouteStructures(Renderer& renderer, const Camera& camera, int chapter, float time, const Texture* details,
                         const LevelFile* level, const TileMap* map) {
    const auto& region = GetChapter(chapter);
    const auto& palette = palettes[chapter];
    const auto masonry = Mix(palette.near, palette.low, 0.15f);
    const auto beam = Mix(palette.near, palette.accent, 0.28f);
    const auto lantern = Mix(palette.accent, {255, 178, 83, 255}, 0.70f);
    for (const auto& route : level ? std::span<const RouteStructure>(level->structures) : region.structures) {
        const float left = route.start * TileMap::TileSize - camera.x;
        const float right = (route.end + 1) * TileMap::TileSize - camera.x;
        const float roof = route.row * TileMap::TileSize - camera.y;
        const float beamY = roof + TileMap::TileSize - 14.0f;
        if (left > 1280 || right < 0) continue;
        const bool stone = route.kind != StructureKind::Footbridge;
        const float step = stone ? 105.0f : 84.0f;
        for (float x = left + 8; x < right - 8; x += step) {
            const int width = map ? static_cast<int>(map->PixelWidth() / TileMap::TileSize) : SegmentWidth * 3;
            const int col = std::clamp(static_cast<int>((x + camera.x) / TileMap::TileSize), 0, width - 1);
            const int row = map ? ScenerySupport(*map, col, route.row + 1) : ChapterSurface(region, col);
            const float ground = (row < 0 ? (map ? map->PixelHeight() : 13 * TileMap::TileSize)
                                          : row * TileMap::TileSize) - camera.y;
            Stroke(renderer, x, ground, stone ? 0.0f : 17.0f, beamY - ground, stone ? 26.0f : 13.0f, masonry);
            if (details) {
                Detail(renderer, *details, stone ? 7 : 6,
                       {x - 11, stone ? beamY - 28 : roof - 53, step + 17, stone ? 112.0f : 88.0f});
            } else if (stone) {
                const float radius = std::min(step * 0.55f, right - x);
                Peak(renderer, x + radius * 0.68f, beamY + 26.0f, radius * 2, 48, masonry);
            } else {
                const float width = std::min(step - 9.0f, right - x - 4);
                Stroke(renderer, x + 4, ground - 12, width, beamY - ground + 22, 9, beam);
            }
            if (ground - beamY > 85) {
                const float y = beamY + 35.0f;
                auto glow = lantern;
                glow.a = 49;
                Disc(renderer, x + 26, y, 14.0f + 2.0f * std::sin(time * 10 + x * 0.021f), glow);
                Rect(renderer, {x + 23, y - 5, 6, 10}, lantern);
            }
        }
        if (route.kind == StructureKind::Gatehouse) {
            // The eaves sit behind the collision deck. The open center remains readable.
            if (details)
                Detail(renderer, *details, 1, {left - 24, roof - 126, right - left + 48, 148});
            else
                Peak(renderer, (left + right) * 0.5f, roof + 11.0f, right - left + 42.0f, 56.0f, masonry);
            Rect(renderer, {left - 8, roof + 8, right - left + 16, 5}, beam);
            for (float x : {left + 45, right - 45}) {
                Stroke(renderer, x, roof - 35, 0, 66, 4, beam);
                const float sway = std::sin(time * 4.1f + x * 0.019f) * 6.0f;
                Peak(renderer, x + 15, roof - 11 + sway, 37, 18, palette.accent, -10);
            }
        }
    }
}

void DrawLandmarks(Renderer& renderer, const Camera& camera, int chapter, float time, const Texture* details,
                         const LevelFile* level, const TileMap* map) {
    enum class Building { Watchtower, Shelter, Ruin, Foundry, Pier, Lighthouse, Hall, Relay, Keep, Spire };
    struct Landmark { int column; Building kind; float scale; };
    using enum Building;
    constexpr Landmark layouts[][3] = {
        {{5, Watchtower, 0.8f}, {24, Shelter, 0.9f}, {55, Ruin, 0.8f}},
        {{7, Shelter, 0.8f}, {23, Hall, 0.62f}, {53, Shelter, 1.05f}},
        {{8, Ruin, 1.15f}, {28, Ruin, 0.83f}, {53, Spire, 0.58f}},
        {{8, Foundry, 0.9f}, {21, Foundry, 0.8f}, {51, Foundry, 1.3f}},
        {{5, Pier, 0.86f}, {25, Pier, 1.15f}, {47, Watchtower, 0.57f}},
        {{8, Watchtower, 0.75f}, {27, Pier, 1.05f}, {54, Lighthouse, 1.0f}},
        {{8, Hall, 0.83f}, {27, Hall, 1.08f}, {54, Ruin, 1.0f}},
        {{7, Relay, 0.85f}, {26, Relay, 1.15f}, {51, Watchtower, 0.72f}},
        {{6, Keep, 0.95f}, {29, Keep, 1.18f}, {54, Hall, 0.9f}},
        {{11, Spire, 1.35f}, {29, Keep, 0.91f}, {52, Spire, 0.7f}},
    };
    const auto& palette = palettes[chapter];
    const auto silhouette = Mix(palette.near, palette.far, 0.27f);
    const auto trim = Mix(palette.near, palette.accent, 0.23f);
    const auto lamp = Mix(palette.accent, {255, 185, 102, 255}, 0.72f);
    const int columns = map ? static_cast<int>(map->PixelWidth() / TileMap::TileSize) : SegmentWidth * 3;
    const auto landmarkColumn = [&](int col) {
        return level ? std::clamp(static_cast<int>(static_cast<float>(col) / (SegmentWidth * 3) * columns), 0, columns - 1) : col;
    };
    if (details) {
        constexpr int assets[] = {0, 1, 2, 3, 0, 5, 1, 0, 4, 5};
        const bool wooded = chapter == 0 || chapter == 1 || chapter == 4 || chapter == 6 || chapter == 7;
        const auto& region = GetChapter(chapter);
        for (int column = 3; column < (level ? columns : ExitColumn); column += 2) {
            const float x = (column + 0.65f) * TileMap::TileSize - camera.x;
            if (x < -220 || x > 1490) continue;
            const int row = map ? ScenerySupport(*map, column) : ChapterSurface(region, column);
            if (row < 0) continue;
            const float bottom = row * TileMap::TileSize - camera.y + 7;
            const bool tree = wooded && column % 4 == 3;
            const float height = tree ? 138.0f + (column * 47 % 94) : 98.0f;
            const float width = tree ? height : 102.0f;
            const float gust = std::sin(time * 1.9f + column * 0.45f) + 0.35f * std::sin(time * 4.5f + column);
            Detail(renderer, *details, tree ? (chapter == 0 || chapter == 7 ? 8 : 9) : (wooded ? 10 : 11),
                   {x - width * 0.5f, bottom - height, width, height}, tree ? 2.1f * gust + (Rain(chapter) ? -10.0f : 4.5f) * Gust(time) : 0.0f);
        }
        for (const auto& landmark : layouts[chapter]) {
            const int column = landmarkColumn(landmark.column);
            const float x = (column + 0.5f) * TileMap::TileSize - camera.x;
            if (x < -220 || x > 1490) continue;
            const int row = map ? ScenerySupport(*map, column) :
                std::max(FloorRow - 1, ChapterSurface(region, column));
            if (row < 0) continue;
            const float bottom = row * TileMap::TileSize - camera.y + 8;
            const float height = 264 * landmark.scale;
            const float width = height * (landmark.kind == Pier ? 1.3f : 1.0f);
            const int cell = assets[static_cast<int>(landmark.kind)];
            Detail(renderer, *details, cell, {x - width * 0.5f, bottom - height, width, height});
            if (landmark.kind != Ruin) {
                SDL_Color glow = lamp;
                glow.a = static_cast<Uint8>(30 + 12 * std::sin(time * 7 + landmark.column));
                const float lightHeight = cell == 0 ? 0.63f : cell == 1 ? 0.34f : 0.41f;
                Disc(renderer, x - (cell == 1 ? width * 0.18f : 0.0f), bottom - height * lightHeight,
                     14 * landmark.scale, glow);
            }
        }
        return;
    }
    for (const auto& landmark : layouts[chapter]) {
        const int column = landmarkColumn(landmark.column);
        const float x = column * TileMap::TileSize + 32 - camera.x;
        if (x < -210 || x > 1490) continue;
        const int floor = map ? ScenerySupport(*map, column) :
            std::max(FloorRow - 1, ChapterSurface(GetChapter(chapter), column));
        if (floor < 0) continue;
        const float base = floor * TileMap::TileSize - camera.y + 5;
        const float s = landmark.scale;
        const auto panel = [&](float left, float y, float width, float height, SDL_Color color) {
            Rect(renderer, {x + left * s, base + y * s, width * s, height * s}, color);
        };
        const auto roof = [&](float y, float width, float height) {
            Peak(renderer, x, base + y * s, width * s, height * s, silhouette);
            panel(-width * 0.49f, y, width, 4, trim);
        };
        const auto beam = [&](float left, float y, float dx, float dy, float width) {
            Stroke(renderer, x + left * s, base + y * s, dx * s, dy * s, width * s, trim);
        };
        const auto lantern = [&](float offset, float y, int phase) {
            const float flicker = std::sin(time * 10 + phase) * 2;
            auto glow = lamp;
            glow.a = 48;
            Disc(renderer, x + offset * s, base + y * s, (15 + flicker) * s, glow);
            panel(offset - 3, y - 5, 6, 10, lamp);
        };
        switch (landmark.kind) {
            case Watchtower:
            case Relay:
                panel(-42, -194, 84, 58, silhouette);
                roof(-194, 120, landmark.kind == Relay ? 58.0f : 36.0f);
                beam(-37, 0, 6, -141, 10);
                beam(30, 0, 3, -141, 10);
                beam(-31, -20, 61, -98, 7);
                beam(28, -18, -55, -95, 7);
                lantern(0, -166, 0);
                break;
            case Shelter:
            case Hall:
                panel(-84, -123, 168, 123, silhouette);
                roof(-134, 209, landmark.kind == Hall ? 58.0f : 39.0f);
                panel(-92, -126, 184, 7, trim);
                panel(-21, -91, 42, 91, palette.near);
                for (float column : {-63.f, 63.f}) {
                    panel(column - 4, -114, 8, 110, trim);
                    lantern(column * 0.71f, -79, static_cast<int>(column));
                }
                break;
            case Ruin:
                for (int i = 0; i < 4; ++i) {
                    const float left = -83 + i * 48.0f;
                    const float height = 80 + (i * 53) % 90;
                    panel(left, -height, 24, height, silhouette);
                    panel(left - 5, -height - 7, 34, 11, trim);
                }
                panel(-87, -90, 102, 9, silhouette);
                break;
            case Foundry:
                panel(-99, -100, 198, 100, silhouette);
                roof(-102, 212, 23);
                panel(-64, -160, 26, 90, silhouette);
                panel(49, -145, 22, 74, silhouette);
                beam(-60, -118, 105, 0, 6);
                for (int i = -1; i <= 1; ++i) {
                    panel(i * 48 - 14, -69, 28, 26, palette.near);
                    lantern(i * 48.0f, -57, i);
                }
                break;
            case Pier:
                panel(-112, -87, 224, 15, silhouette);
                beam(-88, 0, 12, -74, 13);
                beam(79, 0, -3, -74, 13);
                beam(-78, -12, 152, -58, 7);
                panel(-39, -139, 78, 55, silhouette);
                roof(-140, 104, 29);
                lantern(0, -114, 3);
                break;
            case Lighthouse:
            case Keep:
            case Spire: {
                const bool tower = landmark.kind != Keep;
                const float height = tower ? 252.0f : 183.0f;
                const float width = tower ? 67.0f : 144.0f;
                panel(-width * 0.5f, -height, width, height, silhouette);
                if (tower) roof(-height, width * 1.25f, 52);
                else {
                    for (int i = 0; i < 5; ++i) panel(-72 + i * 31.0f, -height - 25, 20, 26, silhouette);
                }
                for (int i = 0; i < 3; ++i) {
                    panel(-width * 0.5f, -height + 32 + i * 51.0f, width, 5, trim);
                    lantern(0, -height + 17 + i * 51.0f, i);
                }
                const float sway = std::sin(time * 3.8f) * 8.0f;
                beam(0, -height - 14, 0, -41, 4);
                Peak(renderer, x + 16 * s, base - (height + 36 + sway) * s, 42 * s, 17 * s, trim, -13 * s);
                if (landmark.kind == Lighthouse) {
                    auto beamColor = lamp;
                    beamColor.a = 37;
                    Stroke(renderer, x, base - (height - 17) * s, std::cos(time * 0.8f) * 540, -80, 32, beamColor);
                }
                break;
            }
        }
    }
}

void DrawWeather(Renderer& renderer, int chapter, float time, bool foreground) {
    const auto& palette = palettes[chapter];
    const bool rain = Rain(chapter);
    const bool snow = chapter == 0;
    const bool sand = chapter == 2;
    const bool leaves = chapter == 6;
    const float gust = Gust(time);
    const float drift = time * 90.0f - 32.0f * std::cos(time * 0.83f) - 9.0f * std::cos(time * 1.7f + 0.6f);
    const int count = rain ? (foreground ? 105 : 172) : snow ? (foreground ? 54 : 132)
        : sand ? (foreground ? 65 : 104) : (foreground ? 32 : 64);
    WeatherBatch batch(renderer);

    if (sand || (!foreground && chapter == 4)) {
        const unsigned clouds = foreground ? 8 : 21;
        for (unsigned i = 0; i < clouds; ++i) {
            const float seed = Noise(i + 410);
            const float x = Wrap(151.0f * i + (foreground ? 280.0f : 0.0f) + drift * (sand ? 1.9f : 0.31f), 1820) - 270;
            const float y = (sand ? (foreground ? 390.0f : 315.0f) : 520.0f) + 170 * seed + std::sin(time * 2 + i) * 28;
            auto tint = sand ? SDL_Color{206, 139, 80, 0} : SDL_Color{117, 171, 149, 0};
            tint.a = static_cast<Uint8>((sand ? (foreground ? 29 + gust * 29 : 64 + gust * 52) : 40) * (0.55f + seed * 0.45f));
            batch.Soft({x, y}, 120 + 190 * seed, (sand ? 49.0f : 24.0f) + 59 * Noise(i + 560), tint);
        }
    }

    for (int i = 0; i < count; ++i) {
        const unsigned seed = static_cast<unsigned>(i + (foreground ? 800 : 0));
        const float near = Noise(seed * 11 + 29);
        const float depth = foreground ? 1.05f + near * 0.66f : 0.32f + near * 0.67f;
        const float x0 = Noise(seed * 7 + 3) * 1450;
        const float y0 = Noise(seed * 17 + 1) * 820;
        const float flutter = std::sin(time * (1.3f + near * 2.8f) + seed) * (5 + near * 16);
        const float fall = rain ? 560.0f : snow ? 41.0f : leaves ? 49.0f : -36.0f;
        const float strength = rain ? -2.0f : sand ? 2.2f : snow ? 0.71f : 0.62f;
        const float x = Wrap(x0 + drift * depth * strength + flutter, 1450) - 85;
        const float y = sand ? 383 + Wrap(y0 + time * 12, 350) + flutter * 2
            : Wrap(y0 + time * fall * depth, 820) - 50;

        if (rain) {
            const float streak = 18 + 29 * depth;
            const SDL_Color tint{153, 208, 237, static_cast<Uint8>((foreground ? 101 : 126) * depth)};
            batch.Streak({x, y}, {x + streak * (0.20f + gust * 0.49f), y - streak},
                         0.45f + 0.54f * depth, tint);
        } else if (snow) {
            const float size = 0.9f + 2.9f * depth;
            batch.Soft({x, y}, size, size * (0.72f + near * 0.33f),
                       {223, 241, 255, static_cast<Uint8>(94 + 61 * depth)});
        } else if (sand) {
            batch.Streak({x, y}, {x - (12 + 27 * gust) * depth, y + flutter * 0.18f},
                         0.8f + depth, {239, 178, 111, static_cast<Uint8>(64 + gust * 60)});
        } else if (leaves) {
            const float spin = std::sin(time * 5.7f + seed);
            batch.Streak({x + spin * 5, y}, {x - spin * 5, y - 3 * depth}, 2.1f * depth,
                         {216, static_cast<Uint8>(91 + 71 * near), 54, 158});
        } else {
            const auto tint = Mix(palette.accent, {255, 130, 61, 255}, near);
            batch.Soft({x, y}, 2.9f * depth, 3.8f * depth, {tint.r, tint.g, tint.b, 147});
        }
    }

    if (!foreground && (chapter == 5 || chapter == 7 || chapter == 9)) {
        const float cycle = std::fmod(time, 5.8f);
        if (cycle < 0.14f) {
            const float x = 750 + 195 * std::sin(std::floor(time / 5.8f));
            const SDL_Color flash{213, 229, 255, static_cast<Uint8>(163 * (1 - cycle / 0.14f))};
            batch.Streak({x - 49, 114}, {x, -20}, 2.3f, flash);
            batch.Streak({x - 18, 129}, {x - 49, 114}, 2.0f, flash);
            batch.Streak({x - 78, 282}, {x - 18, 129}, 1.7f, flash);
            batch.Streak({x + 21, 214}, {x - 18, 129}, 1.1f, flash);
        }
    }
}

void DrawGroundWeather(Renderer& renderer, const Camera& camera, const TileMap& map,
                       int chapter, float time, float viewWidth) {
    if (!Rain(chapter)) return;
    WeatherBatch batch(renderer);
    constexpr int tile = TileMap::TileSize;
    const int first = std::max(0, static_cast<int>(camera.x / tile));
    const int last = std::min(static_cast<int>(map.PixelWidth() / tile) - 1,
                              static_cast<int>((camera.x + viewWidth) / tile));
    for (int col = first; col <= last; ++col) {
        for (int row = std::max(0, static_cast<int>(camera.y / tile)); row < map.PixelHeight() / tile; ++row) {
            const auto surface = map.GetTile(col, row);
            if (!map.IsSolid(col, row) && surface != Tile::RampUp && surface != Tile::RampDown) continue;
            // The first solid surface shelters the terrain beneath it.
            for (int i = 0; i < 3; ++i) {
                const unsigned seed = col * 73u + row * 107u + i * 199u;
                const float local = 6 + 52 * Noise(seed);
                const float ground = row * tile + (surface == Tile::RampUp ? tile - local : surface == Tile::RampDown ? local : 0);
                const float phase = std::fmod(time * (1.7f + Noise(seed + 1)) + Noise(seed + 2), 1.0f);
                const float x = col * tile + local - camera.x;
                const float y = ground - camera.y;
                const float spread = 2 + phase * 12;
                const float rise = std::sin(phase * std::numbers::pi_v<float>) * 8;
                const SDL_Color tint{171, 225, 247, static_cast<Uint8>(190 * (1 - phase))};
                batch.Streak({x - spread, y - rise}, {x, y}, 0.75f, tint);
                batch.Streak({x + spread, y - rise * 0.65f}, {x, y}, 0.75f, tint);
                batch.Soft({x, y + 0.3f}, spread + 4, 1.8f, tint);
            }
            break;
        }
    }
}

CampaignMusic::~CampaignMusic() { Stop(); }

void CampaignMusic::Stop() {
    if (stream) SDL_DestroyAudioStream(stream);
    stream = nullptr;
}

void CampaignMusic::Start(int chapter, bool finale) {
    constexpr int rate = 24000;
    if (!stream) {
        const SDL_AudioSpec spec{SDL_AUDIO_F32, 1, rate};
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!stream) return;
        SDL_SetAudioStreamGain(stream, Volume() / 100.0f);
        SDL_ResumeAudioStreamDevice(stream);
    }
    SDL_ClearAudioStream(stream);

    constexpr int roots[] = {45, 50, 43, 40, 42, 47, 48, 44, 41, 38};
    constexpr int motif[] = {0, 7, 3, 10, 12, 7, 5, 3, 0, 7, 15, 12, 10, 7, 3, 5};
    constexpr double tau = 2.0 * std::numbers::pi;
    const int beat = rate * (finale ? 31 : 44 + chapter % 4 * 4) / 100;
    const auto frequency = [](int midi) { return 440.0 * std::exp2((midi - 69) / 12.0); };
    loop.resize(beat * 16);
    for (int note = 0; note < 16; ++note) {
        const double melody = frequency(roots[chapter] + motif[note] + 12);
        const double bass = frequency(roots[chapter] + (note >= 8 ? 3 : 0) - 12);
        for (int i = 0; i < beat; ++i) {
            const double t = static_cast<double>(i) / rate;
            const double envelope = std::min(1.0, i / 250.0) * std::min(1.0, (beat - i) / 600.0);
            const double pulse = note % 4 == 0 ? std::sin(tau * 55.0 * t) * std::exp(-t * 23.0) : 0.0;
            loop[note * beat + i] = static_cast<float>(envelope *
                (0.062 * std::sin(tau * melody * t) * std::exp(-t * 4.0) +
                 0.041 * std::sin(tau * bass * t) + 0.055 * pulse));
        }
    }
    Update();
}

void CampaignMusic::Update() {
    if (stream && !loop.empty() && SDL_GetAudioStreamQueued(stream) < 48000)
        SDL_PutAudioStreamData(stream, loop.data(), static_cast<int>(loop.size() * sizeof(float)));
}

void CampaignMusic::ToggleMute() {
    muted = !muted;
    if (stream) SDL_SetAudioStreamGain(stream, Volume() / 100.0f);
}

void CampaignMusic::SetVolume(int value) {
    volume = std::clamp(value, 0, 100);
    muted = false;
    if (stream) SDL_SetAudioStreamGain(stream, Volume() / 100.0f);
}
