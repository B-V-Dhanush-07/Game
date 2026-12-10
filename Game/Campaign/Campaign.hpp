#pragma once

#include <optional>
#include <string>

#include "Game/Campaign/Atmosphere.hpp"
#include "Game/Campaign/Battle.hpp"
#include "Game/Campaign/CombatAudio.hpp"
#include "Game/Campaign/SideRoute.hpp"
#include "Game/Campaign/LevelFile.hpp"
#include "Game/Levels/TileMap.hpp"

class Input;
class Player;

class Campaign {
public:
    void Start(Player& player, bool newGame);
    std::optional<int> SavedChapter() const;
    void RenderTitleBackdrop(Renderer& renderer, float time) const;
    void StartTitleMusic() { music.Start(0, false); }
    void StopMusic() { music.Stop(); }
    void UpdateMusic() { music.Update(); }
    void SetMusicVolume(int volume) { music.SetVolume(volume); }
    int MusicVolume() const { return music.Volume(); }
    int PreferredMusicVolume() const { return music.PreferredVolume(); }
    void LoadBackgrounds(Renderer& renderer);
    void Shutdown();
    void StartCombatAudio();
    void SetEffectSprites(const Art::EffectSprites* sprites) {
        battle.SetEffectSprites(sprites);
        sideBattle.SetEffectSprites(sprites);
    }
    static constexpr float WorldZoom = 0.74f;
    void ReadInput(const Input& input, Player& player);
    void Update(float dt, Player& player);
    void Render(Renderer& renderer, const Camera& camera, Player& player, const Texture* materials = nullptr);
    const TileMap& Map() const;
    bool UsesFileLevel() const { return authored.has_value(); }

private:
    enum class Scene { Opening, Play, Closing, Offer, Ending, Complete };
    void LoadChapter(Player& player, bool resetHealth);
    void BeginEscape(Player& player);
    void Confirm(Player& player);
    void ReachExit();
    void Save() const;
    void LoadSave();
    void DrawMap(Renderer& renderer, const Player& player) const;
    void DrawStory(Renderer& renderer) const;
    int NearbyRoute(const Player& player) const;
    void EnterRoute(Player& player, int segment, RouteKind route);
    void UpdateRoute(float dt, Player& player);
    void DrawRoute(Renderer& renderer, const Camera& camera, Player& player, const Texture* materials);
    void LeaveRoute(Player& player);

    CombatAudio combatAudio;
    Battle battle;
    Battle sideBattle;
    TileMap sideMap;
    TileMap secretMap;
    std::optional<RouteKind> sideRoute;
    int routeSegment = 0;
    int returnColumn = 0;
    std::optional<LevelPoint> authoredReturn;
    bool routeInteract = false;
    bool secretFound = false;
    CampaignMusic music;
    PaintedBackgrounds backgrounds;
    TileMap map;
    std::optional<LevelFile> authored;
    float exitX = 0;
    float exitY = 0;
    std::string savePath;
    int chapter = 0;
    std::size_t line = 0;
    unsigned jewels = 0;
    Scene scene = Scene::Opening;
    bool escaping = false;
    bool offered = false;
    bool mapVisible = false;
    bool interact = false;
    bool lampLit = false;
    float clock = 0.0f;
    float hold = 0.0f;
    float offerClock = 0.0f;
};
