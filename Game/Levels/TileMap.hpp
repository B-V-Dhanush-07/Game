#pragma once

#include <SDL3/SDL.h>
#include <string>
#include <vector>
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Renderer/Camera.hpp"

enum class Tile {
    Empty, // '.'
    Solid, // '#' -> blocks 
    Spike, // '^' -> spikes (loses a whole heart)
    Hazard, // '!' -> 25 damages + pushback
    Checkpoint, //'C' sets the respawn point
};

class TileMap{
    public :
        static constexpr int TileSize = 64;

        void LoadFromStrings(const std::vector<std::string>& rows);

        Tile GetTile(int col, int row) const;
        bool IsSolid(int col,int row) const;

        // Does `box` overlap any tile of this type? Spikes use a smaller hit area than their drawing so the game feels fair. If a tile is found, its column and row are written to outCol / outRow.
        bool Touches(const SDL_FRect& box, Tile type, int* outCol = nullptr, int* outRow = nullptr) const;
        
        float PixelWidth() const {
            return static_cast<float>(width*TileSize);
        }
        float PixelHeight() const {
            return static_cast<float>(height*TileSize);
        }
        void Render(Renderer& renderer,const Camera& camera, int viewW,int viewH,int activeCpCol = -1,int activeCpRow = -1) const;
    
    private:
        int width = 0;
        int height = 0;
        std::vector<std::string> tiles;
};
