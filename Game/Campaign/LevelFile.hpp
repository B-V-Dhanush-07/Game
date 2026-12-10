#pragma once

#include <filesystem>

#include "Game/Campaign/Chapter.hpp"

struct LevelPoint {
    int col = 0;
    int row = 0;
};

enum class ForestKind { Lever, Gate, Scroll, Vent };
struct ForestObject {
    ForestKind kind;
    LevelPoint at;
    std::string link;
    bool active = false;
};

struct Emitter {
    LevelPoint at;
    Element element;
    int dx, dy, length;
};

struct LevelFile {
    std::vector<Emitter> traps;
    std::vector<LevelPoint> crateSites;
    std::vector<ForestObject> objects;
    std::vector<std::string> tiles;
    LevelPoint spawn;
    LevelPoint exit;
    std::vector<LevelPoint> routeCheckpoints;
    std::vector<EnemySpawn> enemies;
    std::vector<RouteStructure> structures;
    std::optional<LevelPoint> lightning;
};

LevelFile LoadLevelFile(const std::filesystem::path& path);
