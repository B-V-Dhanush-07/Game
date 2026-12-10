#pragma once

#include <SDL3/SDL.h>
#include <vector>
#include "Engine/Renderer/Texture.hpp"

class Camera;
class Renderer;
class TileMap;
struct LevelFile;

class PaintedBackgrounds {
public:
    void Load(Renderer& renderer);
    void Shutdown();
    const Texture* TerrainEdges() const { return terrainEdges.Get() ? &terrainEdges : nullptr; }
    const Texture& Depths() const { return depths; }
    const Texture& ForestArt() const { return forestArt; }
    const Texture* Details() const { return scenery.Get() ? &scenery : nullptr; }
    bool Draw(Renderer& renderer, const Camera& camera, int chapter, float time) const;

private:
    Texture depths;
    Texture forestArt;
    Texture north;
    Texture south;
    Texture scenery;
    Texture terrainEdges;
};

void DrawClimate(Renderer& renderer, const Camera& camera, int chapter, float time, bool painted = false);
void DrawRouteStructures(Renderer& renderer, const Camera& camera, int chapter, float time, const Texture* details = nullptr,
                         const LevelFile* level = nullptr, const TileMap* map = nullptr);
void DrawLandmarks(Renderer& renderer, const Camera& camera, int chapter, float time, const Texture* details = nullptr,
                         const LevelFile* level = nullptr, const TileMap* map = nullptr);
void DrawWeather(Renderer& renderer, int chapter, float time, bool foreground = false);
void DrawGroundWeather(Renderer& renderer, const Camera& camera, const TileMap& map,
                       int chapter, float time, float viewWidth);

class CampaignMusic {
public:
    ~CampaignMusic();
    void Stop();
    void Start(int chapter, bool finale);
    void Update();
    void ToggleMute();
    void SetVolume(int volume);
    int Volume() const { return muted ? 0 : volume; }
    int PreferredVolume() const { return volume; }

private:
    SDL_AudioStream* stream = nullptr;
    std::vector<float> loop;
    bool muted = false;
    int volume = 80;
};
