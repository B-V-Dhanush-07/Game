#include "Game/Campaign/Chapter.hpp"
#include "Game/Campaign/LevelFile.hpp"
#include "Game/Campaign/SideRoute.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <stdexcept>

int main() {
    const auto fail = [](int index, const char* error) {
        std::cerr << "Chapter " << index + 1 << ": " << error << '\n';
        return 1;
    };
    unsigned jewels = 0;
    for (int index = 0; index < ChapterCount; ++index) {
        const auto& chapter = GetChapter(index);
        if (chapter.opening.empty() || chapter.closing.empty() || chapter.climate.empty())
            return fail(index, "missing narrative or climate");
        for (const auto segment : chapter.ground) {
            if (segment.size() != SegmentWidth) return fail(index, "invalid segment width");
        }

        const auto map = BuildChapterMap(chapter);
        if (map[FloorRow][ExitColumn] != '#' || map[FloorRow - 3][ExitColumn] == '#')
            return fail(index, "exit needs open headroom above solid ground");
        for (int segment = 0; segment < 3; ++segment) {
            const int col = segment * SegmentWidth + 2;
            if (map[FloorRow - 1][col] != 'C' || map[FloorRow][col] != '#')
                return fail(index, "checkpoint needs solid ground");
        }

        for (const auto& route : chapter.structures) {
            if (route.start < 0 || route.end >= ExitColumn || route.start > route.end ||
                route.row <= 0 || route.row >= FloorRow - 1)
                return fail(index, "structure exceeds route bounds");
            for (int col = route.start; col <= route.end; ++col) {
                if (map[route.row][col] != '=') return fail(index, "missing walkable structure deck");
            }
        }

        int ramps = 0;
        for (int row = 0; row < static_cast<int>(map.size()); ++row) {
            for (int col = 0; col < SegmentWidth * 3; ++col) {
                if (map[row][col] != '/' && map[row][col] != '\\') continue;
                const int uphill = map[row][col] == '/' ? col + 1 : col - 1;
                if (uphill < 0 || uphill >= SegmentWidth * 3 || map[row][uphill] != '#')
                    return fail(index, "ramp does not meet a high ledge");
                if (row + 1 >= static_cast<int>(map.size()) || map[row + 1][col] != '#')
                    return fail(index, "ramp must sit above a solid base");
                ++ramps;
            }
        }

        if (chapter.dungeon) {
            const auto& dungeon = *chapter.dungeon;
            const int middle = (dungeon.first + dungeon.last) / 2;
            if (dungeon.first <= 0 || dungeon.last >= ExitColumn ||
                dungeon.last - dungeon.first <= DungeonShaft * 2)
                return fail(index, "invalid dungeon bounds");
            if (map[DungeonFloor - 1][middle] != 'C' || map[DungeonFloor - 1][dungeon.hazard] != '!')
                return fail(index, "dungeon checkpoint and hazard must be visible");
            if (map[DungeonFloor][dungeon.guard] != '#' || map[DungeonFloor - 1][dungeon.guard] != '.')
                return fail(index, "dungeon guard needs clear ground");
            if (map[FloorRow][dungeon.first + 1] != '.' || map[FloorRow][dungeon.last - 1] != '.')
                return fail(index, "dungeon shafts need a clear opening");
        }

        int variedSurfaces = 0;
        int gapWidth = 0;
        for (int col = 0; col < SegmentWidth * 3; ++col) {
            const int surface = ChapterSurface(chapter, col);
            if (surface == -1) {
                if (++gapWidth > 3) return fail(index, "ground gap exceeds the route's jump budget");
            } else {
                gapWidth = 0;
                if (surface != FloorRow) ++variedSurfaces;
            }
        }
        if (index != ChapterCount - 1 && (variedSurfaces == 0 || ramps == 0))
            return fail(index, "route needs elevation changes and a traversable ramp");

        int bosses = 0;
        for (const auto& enemy : chapter.enemies) {
            if (enemy.column < 0 || enemy.column >= SegmentWidth * 3)
                return fail(index, "enemy spawn is outside the level");
            const int surface = ChapterSurface(chapter, enemy.column);
            if (surface < 0 || map[surface][enemy.column] != '#' ||
                map[surface - 1][enemy.column] != '.' || map[surface - 2][enemy.column] != '.')
                return fail(index, "enemy spawn needs solid ground and clear headroom");
            if (enemy.kind >= EnemyKind::Warden) ++bosses;
        }
        const bool bossChapter = index == 4 || index == 6 || index == 7 || index == 9;
        if (bosses != static_cast<int>(bossChapter)) return fail(index, "wrong number of bosses");
        for (int segment = 0; segment < 3; ++segment) {
            for (auto kind : {RouteKind::Sky, RouteKind::Underwater, RouteKind::Secret}) {
                const auto side = BuildSideRoute(kind, index, segment);
                if (side.size() != 13 || side[FloorRow].size() != SideRouteColumns)
                    return fail(index, "side route bounds are invalid");
                if (side[FloorRow - 1][2] != 'C' || side[FloorRow - 1][20] != 'C' ||
                    side[FloorRow][SideRouteExit] == '.')
                    return fail(index, "side route needs checkpoint and solid exit");
                if (kind == RouteKind::Sky && side[FloorRow].find('.') == std::string::npos)
                    return fail(index, "sky route must have separated islands");
                if (kind == RouteKind::Underwater && side[FloorRow - 1][SecretDoor] != '.')
                    return fail(index, "the secret arch needs a clear entrance");
            }
        }
        if (jewels & chapter.jewels) return fail(index, "jewel awarded twice");
        jewels |= chapter.jewels;
    }

    if (jewels != 31) return fail(9, "missing a jewel before the tower");
    const auto forest = LoadLevelFile("Levels/chapter01.txt");
    if (forest.tiles.size() != 56 || forest.tiles.front().size() != 240 ||
        forest.routeCheckpoints.size() != 2 || forest.enemies.empty())
        return fail(0, "file needs route checkpoints and enemies");
    std::array<bool, 7> usedTiers{};
    for (int row = 2; row < static_cast<int>(forest.tiles.size()); ++row) {
        int flat = 0;
        const auto floorTile = [](char tile) { return tile == '#' || tile == '=' || tile == '-'; };
        const auto openTile = [](char tile) { return tile != '#' && tile != '='; };
        for (int col = 0; col < static_cast<int>(forest.tiles[row].size()); ++col) {
            if (floorTile(forest.tiles[row][col]) && openTile(forest.tiles[row-1][col]) &&
                openTile(forest.tiles[row-2][col])) {
                if (++flat > 8) return fail(0, "forest flat run exceeds eight tiles");
                if (flat >= 2) usedTiers[std::min(6, (row-2)/7)] = true;
            } else {
                flat = 0;
            }
        }
    }
    for (bool used : usedTiers) if (!used) return fail(0, "missing a forest tier");
    bool ladder = false, platform = false;
    for (const auto& row : forest.tiles) {
        ladder |= row.find('H') != std::string::npos;
        platform |= row.find('-') != std::string::npos;
    }
    if (!ladder || !platform) return fail(0, "file needs Phase 1 traversal tiles");

    const std::filesystem::path invalid = "invalid-phase1-level.txt";
    const auto rejects = [&](const char* input) {
        std::ofstream(invalid) << input;
        bool rejected = false;
        try {
            LoadLevelFile(invalid);
        } catch (const std::runtime_error& error) {
            rejected = std::string_view(error.what()).find(invalid.string() + ":") != std::string_view::npos;
        }
        std::filesystem::remove(invalid);
        return rejected;
    };
    if (!rejects(".....\n..P\n#####\n") || !rejects(".....\n.P?E.\n#####\n") ||
        !rejects(".....\n.P.E.\n.....\n") ||
        !rejects(".....\n.P.E.\n#####\n---\nenemy 2 2 archer sand\n"))
        return fail(0, "malformed level file did not report a diagnostic");

    auto tall = std::vector<std::string>(32, std::string(144, '.'));
    tall[25][3] = 'P';
    tall[25][18] = 'R';
    tall[17][130] = 'E';
    tall[26].replace(2, 18, std::string(18, '#'));
    tall[18].replace(127, 8, std::string(8, '-'));
    {
        std::ofstream out(invalid);
        for (const auto& row : tall) out << row << '\n';
    }
    const auto large = LoadLevelFile(invalid);
    std::filesystem::remove(invalid);
    if (large.tiles.size() != 32 || large.tiles.front().size() != 144 ||
        large.spawn.row != 26 || large.exit.row != 18 || large.routeCheckpoints.front().col != 18)
        return fail(0, "large vertical file anchors were read incorrectly");

    const auto escape = BuildChapterMap(GetChapter(9), true);
    if (escape[FloorRow][8] != '.' || escape[FloorRow][ExitColumn] != '#')
        return fail(9, "escape route requires a broken floor and a safe exit");
    return 0;
}
