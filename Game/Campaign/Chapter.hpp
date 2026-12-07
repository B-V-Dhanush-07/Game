#pragma once

#include <array>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "Game/Elements.hpp"

enum class EnemyKind { Blade, Archer, Caster, Bomber, Shield, Warden, BellPriest, Duelist, TowerBoss };

struct EnemySpawn {
    int column;
    EnemyKind kind;
    std::optional<Element> element;
    int floor = -1;
};

enum class StructureKind { Gatehouse, Footbridge, Viaduct };

struct RouteStructure {
    int start;
    int end;
    int row;
    StructureKind kind;
};

struct DungeonRoute {
    int first;
    int last;
    int hazard;
    int guard;
    Element element;
};

inline constexpr int DungeonFloor = 15;
inline constexpr int DungeonShaft = 3;

struct Chapter {
    std::string_view title;
    std::string_view climate;
    std::array<std::string_view, 3> ground;
    std::array<std::string_view, 3> platforms;
    std::span<const EnemySpawn> enemies;
    std::span<const std::string_view> opening;
    std::span<const std::string_view> closing;
    unsigned jewels = 0;
    std::span<const RouteStructure> structures{};
    std::optional<DungeonRoute> dungeon{};
};

inline constexpr int ChapterCount = 10;
inline constexpr int SegmentWidth = 20;
inline constexpr int FloorRow = 10;
inline constexpr int ExitColumn = SegmentWidth * 3 - 3;
inline constexpr unsigned Jewel(Element element) {
    return 1u << static_cast<unsigned>(element);
}

const Chapter& GetChapter(int index);
int ChapterSurface(const Chapter& chapter, int column);
std::vector<std::string> BuildChapterMap(const Chapter& chapter, bool escape = false);
