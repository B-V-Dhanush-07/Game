#include "Game/Campaign/Chapter.hpp"

#include <algorithm>
#include <string>

namespace {
using enum Element;
using enum EnemyKind;
using Text = std::string_view;

constexpr EnemySpawn forest[] = {{8, Blade, Fire}, {28, Archer, Fire}, {46, Caster, Water}};
constexpr EnemySpawn bamboo[] = {{8, Blade, Wind}, {27, Blade, Water}, {49, Archer, Water}};
constexpr EnemySpawn canyon[] = {{8, Blade, Wind}, {26, Bomber, Fire}, {34, Archer, Fire}, {52, Blade, Fire}};
constexpr EnemySpawn caves[] = {{8, Blade, Fire}, {27, Caster, Mud}, {47, Caster, Mud}, {53, Caster, Electric}};
constexpr EnemySpawn swamp[] = {{8, Blade, Mud}, {27, Archer, Electric}, {48, Warden, Water}};
constexpr EnemySpawn coast[] = {{10, Caster, Electric}, {28, Blade, Water}, {35, Archer, Electric}};
constexpr EnemySpawn temple[] = {{8, Blade, Wind}, {26, Blade, Fire}, {32, Archer, Water}, {49, BellPriest, std::nullopt}};
constexpr EnemySpawn peaks[] = {{8, Caster, Electric}, {27, Blade, Wind}, {34, Archer, Electric}, {50, Duelist, std::nullopt}};
constexpr EnemySpawn fortress[] = {{8, Shield, Mud}, {13, Archer, Fire}, {28, Caster, Electric}, {47, Bomber, Wind}, {52, Archer, Water}};
constexpr EnemySpawn tower[] = {{10, TowerBoss, std::nullopt}};

constexpr Text forestOpen[] = {"Varma: Raiders took the fire jewel. Follow them into the Frozen Forest.", "Varma: This belt will carry the jewel home. Never touch a second.", "Ahan: The order is the duty."};
constexpr Text forestEnd[] = {"Ahan takes the fire jewel from the shrine. Its warmth does not burn him.", "Raider: It was not the cold. It was the council.", "Ahan: That is not relevant."};
constexpr Text bambooOpen[] = {"Order: Follow the raiders to the bamboo forest. Recover the water jewel.", "Sarayu kneels beside the dry pond. She cannot summon a single drop."};
constexpr Text bambooEnd[] = {"Raider: Take it. We cannot keep it. It will not stay.", "Ahan places the water jewel beside the fire jewel. His hand is steady."};
constexpr Text canyonOpen[] = {"Order: Recover the wind jewel from the canyon spire.", "Shepherd: The relief wagons came before the raid. Their cargo was locked."};
constexpr Text canyonEnd[] = {"The wind goes still as Ahan takes the jewel.", "Below the spire, a council mural reads: WE WILL REBUILD TOGETHER."};
constexpr Text cavesOpen[] = {"Order: Recover the lightning and earth jewels beneath the volcanic ridge."};
constexpr Text cavesEnd[] = {"Beyond the melted door, the council seal marks a hidden facility.", "The vault tags say 'Recovered from raiders.' They are dated eight days before the order.", "Ahan takes both jewels. His report omits the date."};
constexpr Text swampOpen[] = {"Order: Cross the haunted swamp. Do not stop.", "On the boardwalk lie a toy boat and a carved comb."};
constexpr Text swampEnd[] = {"The Warden's armor breaks. A man in a coast-guard coat lies beneath it.", "Ahan lifts him and takes the road to the coast."};
constexpr Text coastOpen[] = {"Ahan carries the wounded man toward the lighthouse. No order sent him here."};
constexpr Text coastEnd[] = {"Meera's voice echoes in the shell: If they write that I am dead, believe nothing.", "Arinjay wakes and takes Meera's hands.", "Arinjay: Why did you carry me?", "Ahan: The orders said monsters. You were not one."};
constexpr Text templeOpen[] = {"Order: Pass through the mountain temple. Travelers do not return."};
constexpr Text templeEnd[] = {"The skull mask falls. A tired priest kneels where the Bell-Priest stood.", "Kaalaketu: They promised to heal us. One hundred and eight came.", "Kaalaketu: He is waiting on the mountain. He is not what they told you."};
constexpr Text peaksOpen[] = {"Order: Vayun has been sighted at the summit. Engage and eliminate."};
constexpr Text peaksEnd[] = {"Vayun: Where did you find the lightning jewel?", "Ahan: In a vault of the council.", "Vayun: Have you wondered why only you can carry five?", "Vayun disappears into the rain."};
constexpr Text fortressOpen[] = {"Order: Proceed to the fortress.", "Ahan was already on the road."};
constexpr Text fortressEnd[] = {
    "Vayun: My mother found their laboratory. The council's leaders are monsters in human form.",
    "Vayun: She escaped. They blamed me for her death, but Mrinalini is alive.",
    "Ahan: You took the jewels. The wells ran dry.",
    "Vayun: I will use the tower to unmake what they built. I know what it will cost.",
    "Vayun: You are both human and monster. That is why you can carry every jewel.",
    "Ahan's blood shines silver-black. His shadow on the wall is horned.",
    "Ahan: I do not accept your plan. I do not forgive what you did to the villages.",
    "Vayun: Stop me if you can."
};
constexpr Text towerOpen[] = {"The tower stands over the source of all five currents.", "Ahan climbs to stop Vayun."};
constexpr Text towerEnd[] = {"Vayun falls to his knees. Ahan drives his blade into the stone beside him.", "The sky cracks. The tower floor splits.", "Cross the broken spans to reach the stairs."};

using enum StructureKind;
constexpr RouteStructure forestRoutes[] = {{11, 16, 6, Gatehouse}, {25, 30, 6, Footbridge}};
constexpr RouteStructure bambooRoutes[] = {{9, 15, 5, Footbridge}, {23, 29, 6, Gatehouse}};
constexpr RouteStructure canyonRoutes[] = {{8, 13, 5, Viaduct}, {28, 34, 6, Footbridge}};
constexpr RouteStructure caveRoutes[] = {{9, 14, 5, Viaduct}, {29, 35, 6, Footbridge}};
constexpr RouteStructure swampRoutes[] = {{11, 17, 6, Footbridge}, {25, 33, 6, Footbridge}};
constexpr RouteStructure coastRoutes[] = {{10, 15, 5, Gatehouse}, {31, 36, 6, Footbridge}};
constexpr RouteStructure templeRoutes[] = {{11, 17, 6, Gatehouse}, {28, 34, 5, Viaduct}};
constexpr RouteStructure peakRoutes[] = {{10, 16, 5, Viaduct}, {27, 34, 5, Footbridge}};
constexpr RouteStructure fortressRoutes[] = {{8, 15, 6, Gatehouse}, {48, 55, 5, Gatehouse}};
constexpr RouteStructure towerRoutes[] = {{31, 36, 6, Viaduct}};

constexpr Chapter chapters[] = {
    {"Frozen Forest", "Dusk / Snow",
     {"######1111##^#######", "######..########111#", "#####111####..######"},
     {"", "......==......++....", "..---........==....."}, forest, forestOpen, forestEnd, Jewel(Fire), forestRoutes, DungeonRoute{13, 35, 25, 29, Water}},
    {"Rainy Bamboo Forest", "Overcast / Rain",
     {"####111##11#..######", "#####!!####1111#####", "#######..###111#####"},
     {"..---....++.........", "...............===..", "......===..........."}, bamboo, bambooOpen, bambooEnd, Jewel(Water), bambooRoutes},
    {"Desert Canyon", "Sunset / Sandstorm",
     {"#####11##^##1221####", "#####vv###...##11###", "#######v#..##111####"},
     {".......==....++.....", ".....---====........", "...........==...++.."}, canyon, canyonOpen, canyonEnd, Jewel(Wind), canyonRoutes, DungeonRoute{13, 25, 17, 21, Wind}},
    {"Volcanic Caves", "Underground / Ash",
     {"#####vvv##!##11#####", "#####!!#####..##11##", "####111####!########"},
     {".......---..........", "..........====......", "........==.........."}, caves, cavesOpen, cavesEnd, Jewel(Electric) | Jewel(Mud), caveRoutes, DungeonRoute{15, 35, 26, 29, Fire}},
    {"Haunted Swamp", "Night / Ground Fog",
     {"########vv####..####", "######!###..####1###", "####################"},
     {".....---............", ".........====.......", "....---............."}, swamp, swampOpen, swampEnd, 0, swampRoutes},
    {"Stormy Sea Cliffs", "Night / Thunderstorm",
     {"#####121###11#######", "#####vv######..#####", "#######v#..##111####"},
     {"...........++.......", ".....----...==......", "......---...==......"}, coast, coastOpen, coastEnd, 0, coastRoutes},
    {"Autumn Mountain Temple", "Twilight / Falling Leaves",
     {"######11####^^######", "####11####!###11####", "####################"},
     {"..........====......", ".....++.............", "....---............."}, temple, templeOpen, templeEnd, 0, templeRoutes},
    {"Storm Peaks", "High Altitude / Lightning",
     {"######12####..######", "#####122##...##1####", "####################"},
     {"..........====......", ".........=++=.......", ".....---............"}, peaks, peaksOpen, peaksEnd, 0, peakRoutes},
    {"Shadow Fortress", "Night / Embers",
     {"####11###^^#####11##", "###########!########", "#####11####!##..####"},
     {"........====........", "............++......", ".............===...."}, fortress, fortressOpen, fortressEnd, 0, fortressRoutes, DungeonRoute{16, 40, 31, 34, Electric}},
    {"The Last Tower", "Elemental Storm",
     {"####################", "####################", "####################"},
     {"", ".............++.....", ".....---............"}, tower, towerOpen, towerEnd, 0, towerRoutes},
};
}

const Chapter& GetChapter(int index) { return chapters[index]; }

int ChapterSurface(const Chapter& chapter, int column) {
    const char cell = chapter.ground[column / SegmentWidth][column % SegmentWidth];
    if (cell == '.') return -1;
    if (cell == '1' || cell == '2') return FloorRow - (cell - '0');
    if (cell == 'v') return FloorRow + 1;
    return FloorRow;
}

std::vector<std::string> BuildChapterMap(const Chapter& chapter, bool escape) {
    const int columns = SegmentWidth * 3;
    const auto dungeon = escape ? std::nullopt : chapter.dungeon;
    const int height = dungeon ? DungeonFloor + 2 : 13;
    std::vector<std::string> rows(height, std::string(columns, '.'));
    for (int column = 0; column < columns; ++column) {
        const int segment = column / SegmentWidth;
        const int cell = column % SegmentWidth;
        const int surface = ChapterSurface(chapter, column);
        const char floor = chapter.ground[segment][cell];
        if (escape && (cell == 8 || cell == 9 || cell == 15 || cell == 16)) {
            rows.back()[column] = '^';
        } else if (surface >= 0) {
            for (int row = surface; row < static_cast<int>(rows.size()); ++row)
                rows[row][column] = '#';
            if (floor == '^' || floor == '!') rows[surface - 1][column] = floor;
            if (cell == 2) rows[surface - 1][column] = 'C';
            const bool reserved = cell == 2 || column > ExitColumn - 3 ||
                std::any_of(chapter.enemies.begin(), chapter.enemies.end(),
                            [column](const EnemySpawn& enemy) { return enemy.column == column; });
            if (!escape && !reserved && (floor == '#' || floor == '1' || floor == 'v')) {
                const bool rises = column + 1 < columns && ChapterSurface(chapter, column + 1) == surface - 1;
                const bool descends = column > 0 && ChapterSurface(chapter, column - 1) == surface - 1;
                if (rises != descends) rows[surface - 1][column] = rises ? '/' : '\\';
            }
        }

        const auto ledges = chapter.platforms[segment];
        if (column < ExitColumn - 2 && cell < static_cast<int>(ledges.size()) && !escape) {
            const char ledge = ledges[cell];
            const int base = ledge == '-' ? FloorRow - 3 : ledge == '=' ? FloorRow - 4 : FloorRow - 5;
            // Give the player at least two free tiles beneath any overhead ledge.
            if (ledge == '-' || ledge == '=' || ledge == '+') {
                const int row = std::min(base, (surface >= 0 ? surface : FloorRow) - 3);
                rows[row][column] = '#';
            }
        }
    }
    if (!escape) for (const auto& route : chapter.structures) {
        for (int col = route.start; col <= route.end; ++col) {
            const int ground = ChapterSurface(chapter, col);
            // An existing lower platform under a building roof would close the passage.
            for (int row = route.row + 1; row <= route.row + 2; ++row) {
                if (ground < 0 || row < ground) {
                    if (rows[row][col] == '#') rows[row][col] = '.';
                }
            }
            rows[route.row][col] = '=';
        }
        for (int col : {route.start - 2, route.end + 2}) {
            const int ground = ChapterSurface(chapter, col);
            const int stair = route.row + 2;
            if (col > 3 && col < ExitColumn - 2 && (ground < 0 || ground >= stair + 3) &&
                rows[stair - 1][col] == '.' && rows[stair][col] == '.')
                rows[stair][col] = '=';
        }
    }
    if (dungeon) {
        const auto& route = *dungeon;
        const int middle = (route.first + route.last) / 2;
        for (int col = route.first; col <= route.last; ++col) {
            const bool shaft = col < route.first + DungeonShaft || col > route.last - DungeonShaft;
            for (int row = shaft ? FloorRow - 3 : FloorRow + 2; row < DungeonFloor; ++row)
                rows[row][col] = '.';
            if (!shaft) rows[FloorRow + 1][col] = '#';
            rows[DungeonFloor][col] = '#';
            rows[DungeonFloor + 1][col] = '#';
        }
        // The side shelves split the five-tile ascent into two jumps.
        rows[FloorRow + 2][route.first] = '=';
        rows[FloorRow + 2][route.last] = '=';
        rows[DungeonFloor - 1][middle] = 'C';
        rows[DungeonFloor - 1][route.hazard] = '!';
        for (auto& row : rows) {
            for (int col = 1; col < columns - 1; ++col) {
                if ((row[col] == '/' && row[col + 1] != '#') ||
                    (row[col] == '\\' && row[col - 1] != '#')) row[col] = '.';
            }
        }
    }
    return rows;
}
