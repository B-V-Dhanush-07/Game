#pragma once

#include <SDL3/SDL.h>
#include <optional>
#include <string>
#include <vector>
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Renderer/Camera.hpp"

enum class Tile {
    Empty, // '.'
    RampUp, RampDown, // diagonal floor tiles
    Ladder, OneWay,
    Deck, // traversable building roof or bridge
    Solid, // '#' -> blocks 
    Spike, // '^' -> spikes (loses a whole heart)
    Hazard, // '!' -> 25 damages + pushback
    Checkpoint, //'C' sets the respawn point
};

class TileMap{
    public :
        static constexpr int TileSize = 64;

        void LoadFromStrings(const std::vector<std::string>& rows, bool ceiling = false);

        void SetTile(int col, int row, char tile) { tiles.at(row).at(col) = tile; }
        Tile GetTile(int col, int row) const;
        bool HasSupport(int col, int row) const;
        std::optional<float> OneWayFloor(const SDL_FRect& box, float previousFeet, float nextFeet,
                                         std::optional<float> ignored = std::nullopt) const;
        bool IsSolid(int col,int row) const;
        std::optional<float> RampFloor(const SDL_FRect& box, float minY, float maxY) const;

        // Does `box` overlap any tile of this type? Spikes use a smaller hit area than their drawing so the game feels fair. If a tile is found, its column and row are written to outCol / outRow.
        bool Touches(const SDL_FRect& box, Tile type, int* outCol = nullptr, int* outRow = nullptr) const;
        
        float PixelWidth() const {
            return static_cast<float>(width*TileSize);
        }
        float PixelHeight() const {
            return static_cast<float>(height*TileSize);
        }
        void Render(Renderer& renderer,const Camera& camera, int viewW,int viewH,int activeCpCol = -1,int activeCpRow = -1, int chapter = 0, float time = 0.0f,
                    const Texture* materials = nullptr, const Texture* edges = nullptr, const Texture* forest = nullptr) const;
    
    private:
        bool closedCeiling = false;
        int width = 0;
        int height = 0;
        std::vector<std::string> tiles;
};
