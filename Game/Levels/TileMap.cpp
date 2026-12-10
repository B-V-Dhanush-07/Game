#include "TileMap.hpp"
#include "Game/Art/ForestSprite.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include "Game/Art/Animation.hpp"

namespace {
    Tile CharToTile(char c){
        switch(c){
            case 'H' : return Tile::Ladder;
            case '-' : return Tile::OneWay;
            case '#' : return Tile::Solid;
            case '/' : return Tile::RampUp;
            case '\\': return Tile::RampDown;
            case '=' : return Tile::Deck;
            case '^' : return Tile::Spike;
            case '!' : return Tile::Hazard;
            case 'C' : return Tile::Checkpoint;
            default : return Tile::Empty;
        }
    }

    //The area of tile that damages
    SDL_FRect HitRect(int col,int row,Tile type){
        const float ts = static_cast<float>(TileMap::TileSize);
        SDL_FRect r {col*ts,row*ts,ts,ts};
        if(type == Tile::Spike){
            //Narrower, and only the lower 60 percent : the tips are forgiving
            r.x += 8.0f;
            r.w -= 16.0f;
            r.y += ts*0.4f;
            r.h = ts*0.6f;
        } else if (type == Tile::Hazard) {
            r.x += 5.0f;
            r.w -= 10.0f;
            r.y += 29.0f;
            r.h -= 29.0f;
        }
        return r;
    }

    bool Overlap(const SDL_FRect& a,const SDL_FRect& b){
        return a.x < b.x+b.w && a.x+a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
    }

    struct TerrainPalette { SDL_Color body, seam, cap; };
    constexpr TerrainPalette terrain[] = {
        {{35,47,64,255},{53,71,90,255},{176,218,232,255}},
        {{31,48,45,255},{52,73,61,255},{116,153,114,255}},
        {{78,48,58,255},{116,72,65,255},{217,151,92,255}},
        {{51,31,48,255},{77,48,62,255},{185,84,64,255}},
        {{32,46,44,255},{49,71,58,255},{114,149,100,255}},
        {{40,48,70,255},{56,74,98,255},{138,169,196,255}},
        {{64,40,51,255},{86,55,70,255},{176,117,91,255}},
        {{54,49,76,255},{75,69,104,255},{164,151,197,255}},
        {{48,38,62,255},{72,57,82,255},{160,115,144,255}},
        {{45,35,64,255},{71,55,92,255},{167,128,194,255}},
    };
    void Rect(Renderer& r, SDL_FRect box, SDL_Color c) {
        r.DrawRect(box, c.r, c.g, c.b, c.a);
    }
    void Triangle(Renderer& r, SDL_FPoint a, SDL_FPoint b, SDL_FPoint c, SDL_Color color) {
        const SDL_FColor tint{color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
        const SDL_Vertex vertices[] = {{a, tint, {}}, {b, tint, {}}, {c, tint, {}}};
        SDL_RenderGeometry(r.GetSDLRenderer(), nullptr, vertices, 3, nullptr, 0);
    }
    // Mirror the atlas patch over several tiles. Shared vertices sample the same
    // texel, so adjacent ground tiles read as a continuous layer of rock.
    float MaterialCoord(float index, float span) {
        const float folded = std::fmod(index, span * 2.0f);
        return std::min(folded, span * 2.0f - folded) / span;
    }
    float SurfaceSlope(Tile tile) {
        return tile == Tile::RampUp ? -1.0f : tile == Tile::RampDown ? 1.0f : 0.0f;
    }

    struct GroundProfile {
        Tile shape;
        std::optional<float> left;
        std::optional<float> right;

        float Surface(float x) const {
            constexpr float size = TileMap::TileSize;
            constexpr float radius = 12.0f;
            const float slope = SurfaceSlope(shape);
            const auto ease = [](float distance) {
                const float remaining = std::max(0.0f, 1.0f - distance / radius);
                return remaining * remaining * radius * 0.25f;
            };
            const float begin = shape == Tile::RampUp ? size : 0.0f;
            const float startRound = left ? slope - *left : 1.25f;
            const float endRound = right ? *right - slope : 1.25f;
            return std::min(size, begin + slope * x + startRound * ease(x) + endRound * ease(size - x));
        }
    };

    GroundProfile SurfaceProfile(const TileMap& map, int col, int row, Tile shape) {
        const auto neighbor = [&](int adjacent, bool left) -> std::optional<float> {
            const int level = row + (left ? shape == Tile::RampUp : shape == Tile::RampDown);
            for (int r = level - 1; r <= level; ++r) {
                const auto tile = map.GetTile(adjacent, r);
                if (tile == Tile::RampUp || tile == Tile::RampDown) {
                    const int edge = r + (left ? tile == Tile::RampDown : tile == Tile::RampUp);
                    if (edge == level) return SurfaceSlope(tile);
                }
            }
            if (map.GetTile(adjacent, level) == Tile::Solid) return 0.0f;
            return std::nullopt;
        };
        return {shape, neighbor(col - 1, true), neighbor(col + 1, false)};
    }

    void DrawMaterial(Renderer& renderer, const Texture& atlas, float x, float y, int col, int row,
                      int chapter, bool exposed, const GroundProfile* profile = nullptr) {
        const float panelWidth = atlas.GetWidth() / 5.0f;
        const float panelHeight = atlas.GetHeight() / 2.0f;
        constexpr float padding = 5.0f;
        const float left = (chapter % 5) * panelWidth + padding;
        const float top = (chapter / 5) * panelHeight + padding;
        const auto uv = [&](float sampleCol, float sampleRow) {
            const float horizontal = MaterialCoord(sampleCol + sampleRow * 0.27f + chapter * 0.63f, 8.0f);
            const float vertical = MaterialCoord(sampleRow + sampleCol * 0.11f + 1.25f, 5.0f);
            return SDL_FPoint{
                (left + (panelWidth - 2 * padding) * horizontal) / atlas.GetWidth(),
                (top + (panelHeight - 2 * padding) * vertical) / atlas.GetHeight(),
            };
        };
        const float light = exposed ? 1.0f : 0.79f;
        const SDL_FColor sun{light, light, light, 1.0f};
        const SDL_FColor shade{0.79f, 0.79f, 0.81f, 1.0f};
        constexpr float size = TileMap::TileSize;
        constexpr int segments = 16;
        std::array<SDL_Vertex, (segments + 1) * 2> vertices;
        std::array<int, segments * 6> indices;
        for (int sample = 0; sample <= segments; ++sample) {
            const float progress = size * sample / segments;
            const float height = profile ? profile->Surface(progress) : 0.0f;
            vertices[sample * 2] = {{x + progress, y + height}, sun, uv(col + progress / size, row + height / size)};
            vertices[sample * 2 + 1] = {{x + progress, y + size}, shade, uv(col + progress / size, row + 1)};
            if (sample == segments) break;
            const int k = sample * 2;
            const int t = sample * 6;
            indices[t] = k;
            indices[t + 1] = k + 2;
            indices[t + 2] = k + 1;
            indices[t + 3] = k + 2;
            indices[t + 4] = k + 3;
            indices[t + 5] = k + 1;
        }
        SDL_RenderGeometry(renderer.GetSDLRenderer(), atlas.Get(), vertices.data(), vertices.size(),
                           indices.data(), indices.size());
    }

    void DrawEdgeArt(Renderer& renderer, const Texture& atlas, float x, float y, int col, int panel,
                     const GroundProfile& profile) {
        constexpr int segments = 8;
        constexpr float size = TileMap::TileSize;
        constexpr float imageHeight = 80;
        constexpr float stride = 84;
        constexpr SDL_FColor tint{1, 1, 1, 1};
        std::array<SDL_Vertex, (segments + 1) * 2> vertices;
        std::array<int, segments * 6> indices;
        for (int i = 0; i <= segments; ++i) {
            const float offset = size * i / segments;
            const float u = (2.5f + 255 * MaterialCoord(col + offset / size, 4.0f)) / atlas.GetWidth();
            const float top = (panel * stride + 2.5f) / atlas.GetHeight();
            const float bottom = (panel * stride + imageHeight + 1.5f) / atlas.GetHeight();
            const float surface = y + profile.Surface(offset);
            vertices[2 * i] = {{x + offset, surface - 13}, tint, {u, top}};
            vertices[2 * i + 1] = {{x + offset, surface + 31}, tint, {u, bottom}};
            if (i == segments) break;
            const int k = i * 2;
            const int triangles[]{k, k + 2, k + 1, k + 2, k + 3, k + 1};
            std::copy(std::begin(triangles), std::end(triangles), indices.begin() + i * 6);
        }
        SDL_RenderGeometry(renderer.GetSDLRenderer(), atlas.Get(), vertices.data(), vertices.size(),
                           indices.data(), indices.size());
    }

    Uint32 TerrainSeed(int x, int y) {
        return static_cast<Uint32>(x * 71 + y * 173) * 2654435761u;
    }

    void DrawNaturalEdge(Renderer& renderer, float x, float y, int col, int row, int chapter,
                         const TerrainPalette& palette, float time, const GroundProfile& profile) {
        const auto surface = [&](float progress) { return y + profile.Surface(progress); };
        const bool frozen = chapter == 0 || chapter == 7;
        const bool vegetated = chapter == 1 || chapter == 4 || chapter == 6;
        const auto seed = TerrainSeed(col, row);
        const float offset = static_cast<float>((seed >> 24) % 9);
        SDL_Color crust = palette.cap;
        crust.a = frozen ? 221 : 160;
        auto bank = palette.seam;
        bank.a = 158;
        constexpr int segments = 16;
        std::array<SDL_Vertex, (segments + 1) * 3> vertices;
        std::array<int, segments * 12> indices;
        const SDL_FColor tint{crust.r / 255.0f, crust.g / 255.0f, crust.b / 255.0f, crust.a / 255.0f};
        const float worldPhase = static_cast<float>(chapter) * 0.8f;
        for (int i = 0; i <= segments; ++i) {
            const float progress = i * 4.0f;
            const float world = col * TileMap::TileSize + progress;
            const float variation = (std::sin(world * 0.081f + worldPhase) + std::sin(world * 0.025f)) * 0.55f;
            const float depth = (frozen ? 4.0f : 2.5f) + variation;
            const float edge = surface(progress);
            vertices[i * 3] = {{x + progress, edge - depth}, {tint.r, tint.g, tint.b, 0.0f}, {}};
            vertices[i * 3 + 1] = {{x + progress, edge + 0.6f}, tint, {}};
            vertices[i * 3 + 2] = {{x + progress, edge + depth + 4.0f}, {tint.r, tint.g, tint.b, 0.0f}, {}};
            if (i == segments) break;
            const int k = i * 3;
            const int triangles[] = {k, k + 3, k + 1, k + 3, k + 4, k + 1,
                                     k + 1, k + 4, k + 2, k + 4, k + 5, k + 2};
            std::copy(std::begin(triangles), std::end(triangles), indices.begin() + i * 12);
        }
        SDL_RenderGeometry(renderer.GetSDLRenderer(), nullptr, vertices.data(), vertices.size(),
                           indices.data(), indices.size());
        if ((vegetated || chapter == 0 || chapter == 2) && (seed >> 20) % 4 != 0) {
            const float bladeHeight = vegetated ? 14.0f : 7.0f;
            for (int i = 0; i < 3; ++i) {
                const float root = 6.0f + ((seed >> 11) % 34) + i * 4.0f;
                const float yRoot = surface(root);
                const float sway = std::sin(time * 3.6f + col * 0.72f + i * 0.5f) * (vegetated ? 5 : 3);
                const float height = bladeHeight + (seed >> (i * 6 + 5) & 7);
                SDL_Color leaf = i == 1 ? crust : bank;
                Triangle(renderer, {x + root - 3, yRoot + 2}, {x + root + sway + i * 2 - 4, yRoot - height},
                         {x + root + 2, yRoot + 1}, leaf);
            }
        } else if (chapter == 3 || chapter == 9) {
            const float phase = time * 2.0f + col * 0.93f;
            const float start = offset * 4.0f + 9.0f;
            const float lift = 4.0f + 3.0f * std::sin(phase);
            const auto opacity = static_cast<Uint8>(116 + 60 * std::sin(phase));
            Rect(renderer, {x + start, surface(start) - lift, 2, 2},
                 {crust.r, crust.g, crust.b, opacity});
        }
    }

    void DrawSolid(Renderer& r, float x, float y, int col, int row, bool top,
                   const TerrainPalette& palette, int chapter) {
        constexpr float size = TileMap::TileSize;
        Rect(r, {x, y, size, size}, palette.body);
        const unsigned pattern = static_cast<unsigned>(col * 71 + row * 173) * 2654435761u;
        const float seed = static_cast<float>((pattern >> 19) % 27);
        const float seam = size - 8 - seed * 0.6f;
        if (chapter >= 8 || chapter == 6 || chapter == 5) {
            Rect(r, {x, y + 25, size, 2}, palette.seam);
            Rect(r, {x + seam, y + 27, 2, 36}, palette.seam);
            Rect(r, {x + 4 + seed, y + 2, 2, 23}, palette.seam);
        } else if ((pattern >> 12) % 3 != 0) {
            auto grain = palette.seam;
            grain.a = 92;
            const float layer = 9 + (pattern >> 25) % 37;
            Triangle(r, {x + seed, y + layer}, {x + size, y + layer + 4},
                     {x + 14 + seed, y + layer + 8}, grain);
            if (top)
                Triangle(r, {x, y + 38}, {x + seam, y + 31}, {x + seam - 6, y + 44}, grain);
        }
        if (top) {
            Rect(r, {x, y, size, 4}, palette.cap);
            Triangle(r, {x + 7, y + 3}, {x + 21 + seed, y + 3}, {x + 17, y + 8 + seed * 0.19f}, palette.cap);
        }
    }
    void DrawSpikes(Renderer& r, float x, float y) {
        for (int i = 0; i < 4; ++i) {
            const float left = x + i * 16;
            Triangle(r, {left, y + 64}, {left + 9, y + 19 + (i % 2) * 6.0f},
                     {left + 16, y + 64}, {116, 103, 138, 255});
            Triangle(r, {left + 5, y + 43}, {left + 9, y + 19 + (i % 2) * 6.0f},
                     {left + 12, y + 41}, {231, 107, 136, 255});
        }
    }
    void DrawHazard(Renderer& r, float x, float y, float time) {
        Rect(r, {x + 2, y + 54, 60, 10}, {127, 43, 54, 255});
        for (int i = 0; i < 5; ++i) {
            const float px = x + 6 + i * 11;
            const float sway = std::sin(time * 11 + i) * 5.0f;
            Triangle(r, {px - 4, y + 61}, {px + sway, y + 25 + sway * 2},
                     {px + 9, y + 61}, {240, 100, 55, 215});
            Triangle(r, {px, y + 61}, {px + sway * 0.5f, y + 43}, {px + 6, y + 61},
                     {255, 206, 122, 245});
        }
    }
    void DrawCheckpoint(Renderer& r, const Camera& camera, float wx, float wy, bool active, float time) {
        const SDL_Color color = active ? SDL_Color{130, 244, 211, 255} : SDL_Color{236, 185, 122, 255};
        const float x = wx - camera.x;
        const float y = wy - camera.y;
        Rect(r, {x + 28, y + 24, 7, 40}, {76, 76, 103, 255});
        Triangle(r, {x + 23, y + 24}, {x + 31, y + 11}, {x + 41, y + 24}, color);
        const float flutter = std::sin(time * 5.2f + wx * 0.02f) * 4;
        Triangle(r, {x + 31, y + 28}, {x + 54, y + 28 + flutter}, {x + 33, y + 42}, color);
        if (active) Art::DrawSigil(r, camera, {wx + 32, wy + 18}, 14, time, color);
    }
}

void TileMap::LoadFromStrings(const std::vector<std::string>& rows, bool ceiling){
    closedCeiling = ceiling;
    tiles = rows;
    height = static_cast<int>(tiles.size());
    width = 0;
    for(const  std::string& row : tiles){
        width = std::max(width,static_cast<int>(row.size()));
    }
    for(std::string& row : tiles){
        row.resize(width,'.'); //pad short rows
    }
}

Tile TileMap::GetTile(int col,int row) const{
    if(col < 0 || col >= width || row < 0 || row >= height){
        return Tile::Empty;
    }
    return CharToTile(tiles[row][col]);
}

bool TileMap::IsSolid(int col,int row) const{
    if(col < 0 || col >= width){
        return true;
    }
    if (row < 0) return closedCeiling;
    if(row >= height){
        return false;
    }
    const auto tile = GetTile(col, row);
    return tile == Tile::Solid || tile == Tile::Deck;
}

bool TileMap::HasSupport(int col, int row) const {
    return col >= 0 && col < width && (IsSolid(col, row) || GetTile(col, row) == Tile::OneWay);
}

std::optional<float> TileMap::OneWayFloor(const SDL_FRect& box, float previousFeet, float nextFeet,
                                         std::optional<float> ignored) const {
    if (nextFeet < previousFeet) return std::nullopt;
    constexpr float epsilon = 0.01f;
    const int left = std::max(0, static_cast<int>(std::floor(box.x / TileSize)));
    const int right = std::min(width - 1, static_cast<int>(std::floor((box.x + box.w - epsilon) / TileSize)));
    for (int row = std::max(0, static_cast<int>(std::ceil((previousFeet - epsilon) / TileSize)));
         row < height && row * TileSize <= nextFeet + epsilon; ++row) {
        const float top = row * TileSize;
        if (ignored && top == *ignored) continue;
        for (int col = left; col <= right; ++col)
            if (GetTile(col, row) == Tile::OneWay) return top;
    }
    return std::nullopt;
}

std::optional<float> TileMap::RampFloor(const SDL_FRect& box, float minY, float maxY) const {
    std::optional<float> floor;
    constexpr float epsilon = 0.01f;
    const auto colAt = [](float point) { return static_cast<int>(std::floor(point / TileSize)); };
    for (int row = colAt(minY) - 1; row <= colAt(maxY); ++row) {
        for (int col = colAt(box.x); col <= colAt(box.x + box.w - epsilon); ++col) {
            const auto tile = GetTile(col, row);
            if (tile != Tile::RampUp && tile != Tile::RampDown) continue;
            const float left = std::max(box.x, static_cast<float>(col * TileSize));
            const float right = std::min(box.x + box.w, static_cast<float>((col + 1) * TileSize));
            const float rise = tile == Tile::RampUp ? right - col * TileSize : (col + 1) * TileSize - left;
            const float y = (row + 1) * TileSize - rise;
            if (y >= minY - epsilon && y <= maxY + epsilon && (!floor || y < *floor)) floor = y;
        }
    }
    return floor;
}

bool TileMap::Touches(const SDL_FRect& box,Tile type,int *outCol,int * outRow) const{
    const int ts = TileSize;
    const int left = static_cast<int>(std::floor(box.x/ts));
    const int right = static_cast<int>(std::floor ((box.x+box.w)/ts));
    const int top = static_cast<int>(std::floor(box.y/ts));
    const int bottom = static_cast<int>(std::floor(box.y+box.h)/ts);

    for(int row = top;row <= bottom;row++){
        for(int col = left;col <= right;col++){
            const auto tile = GetTile(col, row);
            if (type == Tile::Solid && (tile == Tile::RampUp || tile == Tile::RampDown)) {
                const auto bounds = HitRect(col, row, tile);
                const float highest = tile == Tile::RampUp
                    ? bounds.y + bounds.x + bounds.w - std::min(bounds.x + bounds.w, box.x + box.w)
                    : bounds.y + std::max(bounds.x, box.x) - bounds.x;
                if (Overlap(box, bounds) && box.y + box.h > highest) {
                    if (outCol) *outCol = col;
                    if (outRow) *outRow = row;
                    return true;
                }
                continue;
            }
            if (tile != type && !(type == Tile::Solid && tile == Tile::Deck)) continue;
            if(Overlap(box,HitRect(col,row,type))){
                if(outCol){
                    *outCol = col;
                }
                if(outRow){
                    *outRow = row;
                }
                return true;
            }
        }
    }
    return false;
}

void TileMap::Render(Renderer& renderer,const Camera& camera,int viewW,int viewH,int activeCpCol,int activeCpRow, int chapter, float time,
                     const Texture* materials, const Texture* edges, const Texture* forest) const{
    const float camX = std::round(camera.x);
    const float camY = std::round(camera.y);

    int firstCol = static_cast<int>(std::floor(camX/TileSize));
    int lastCol = static_cast<int>(std::floor(camX+viewW)/TileSize);
    int firstRow = static_cast<int>(std::floor(camY/TileSize));
    int lastRow = static_cast<int>(std::floor(camY+viewH)/TileSize);

    firstCol = std::max(firstCol,0);
    firstRow = std::max(firstRow,0);
    lastCol = std::min(lastCol,width-1);
    lastRow = std::min(lastRow,height-1);

    for(int row = firstRow; row <= lastRow ; ++row){
        for(int col = firstCol; col <= lastCol;++ col){
            const float x = col*TileSize - camX;
            const float y = row*TileSize - camY;
            const auto tile = GetTile(col, row);
            const auto over = GetTile(col, row - 1);
            const bool exposed = over != Tile::Solid && over != Tile::RampUp && over != Tile::RampDown && over != Tile::Deck;
            const bool textured = materials && materials->Get();
            if (forest && forest->Get()) {
                const SDL_FRect box{x,y,TileSize,TileSize};
                if (tile == Tile::Ladder || tile == Tile::OneWay || tile == Tile::Spike) {
                    ForestArt::Draw(renderer, *forest, tile == Tile::Ladder ? ForestArt::Ladder :
                        tile == Tile::OneWay ? ForestArt::Plank : ForestArt::Spikes, box);
                    continue;
                }
                if (tile == Tile::Checkpoint) {
                    ForestArt::Draw(renderer, *forest, col == activeCpCol && row == activeCpRow ?
                        ForestArt::LitShrine : ForestArt::UnlitShrine, {x-47,y-96,158,160});
                    continue;
                }
            }
            const int material = forest ? (row < 9 ? 5 : row < 16 ? 0 : row < 23 ? 4 :
                                           row < 30 ? 0 : row < 37 ? 1 : row < 44 ? 7 : 9) : chapter;
            switch(tile){
                case Tile::Solid:
                    if (textured) {
                        const auto profile = SurfaceProfile(*this, col, row, tile);
                        DrawMaterial(renderer, *materials, x, y, col, row, material, exposed, exposed ? &profile : nullptr);
                        if (exposed) {
                            if (edges && edges->Get()) DrawEdgeArt(renderer, *edges, x, y, col, material, profile);
                            DrawNaturalEdge(renderer, x, y, col, row, material, terrain[material], time, profile);
                        }
                    } else {
                        DrawSolid(renderer, x, y, col, row, exposed, terrain[material], chapter);
                    }
                    if (forest && forest->Get() && GetTile(col,row+1) == Tile::Empty) {
                        const auto fringe = row < 15 || (row >= 36 && row < 44) ? ForestArt::Icicles :
                                            row < 44 ? ForestArt::Roots : ForestArt::Crystals;
                        ForestArt::Draw(renderer, *forest, fringe, {x,y+TileSize-1,64,52});
                    }
                    break;
                case Tile::RampUp:
                case Tile::RampDown: {
                    if (textured) {
                        const auto profile = SurfaceProfile(*this, col, row, tile);
                        DrawMaterial(renderer, *materials, x, y, col, row, material, true, &profile);
                        if (edges && edges->Get()) DrawEdgeArt(renderer, *edges, x, y, col, material, profile);
                        DrawNaturalEdge(renderer, x, y, col, row, material, terrain[material], time, profile);
                        break;
                    }
                    const bool up = tile == Tile::RampUp;
                    const float low = y + TileSize;
                    const auto& palette = terrain[material];
                    Triangle(renderer, {x, low}, {x + TileSize, low}, {up ? x + TileSize : x, y}, palette.body);
                    if (up)
                        Triangle(renderer, {x, low}, {x + TileSize, y}, {x + TileSize, y + 5}, palette.cap);
                    else
                        Triangle(renderer, {x, y}, {x + TileSize, low}, {x, y + 5}, palette.cap);
                    break;
                }
                case Tile::Deck: {
                    const auto& palette = terrain[material];
                    if (textured) DrawMaterial(renderer, *materials, x, y, col, row, material, true);
                    else Rect(renderer, {x, y, TileSize, TileSize}, palette.body);
                    if (edges && edges->Get())
                        DrawEdgeArt(renderer, *edges, x, y, col, 10, {Tile::Deck, 0.0f, 0.0f});
                    else
                        Rect(renderer, {x, y, TileSize, 4}, palette.cap);
                    auto beam = palette.seam;
                    if (textured) beam.a = 165;
                    Rect(renderer, {x, y + 18, TileSize, 4}, beam);
                    Rect(renderer, {x + 11, y + 22, 6, 37}, beam);
                    Rect(renderer, {x + 46, y + 22, 6, 37}, beam);
                    Rect(renderer, {x, y + TileSize - 6, TileSize, 6}, beam);
                    break;
                }
                case Tile::Ladder:
                    for (float rail : {18.0f, 43.0f})
                        Rect(renderer, {x + rail, y, 5, TileSize}, {138, 100, 70, 255});
                    for (int rung = 8; rung < TileSize; rung += 16)
                        Rect(renderer, {x + 18, y + rung, 30, 5}, {177, 136, 93, 255});
                    break;
                case Tile::OneWay:
                    Rect(renderer, {x, y + 3, TileSize, 9}, {107, 76, 57, 255});
                    Rect(renderer, {x, y, TileSize, 4}, {192, 149, 103, 255});
                    break;
                case Tile::Spike :  DrawSpikes(renderer,x,y); break;
                case Tile::Hazard : DrawHazard(renderer,x,y,time); break;
                case Tile::Checkpoint : DrawCheckpoint(renderer,camera,col * TileSize,row * TileSize,col == activeCpCol && row == activeCpRow,time); break;
                case Tile::Empty : break;
            }
        }
    }
}