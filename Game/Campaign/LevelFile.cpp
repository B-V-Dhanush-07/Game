#include "Game/Campaign/LevelFile.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {
bool FlatFloor(char tile) { return tile == '#' || tile == '=' || tile == '-'; }
bool Clear(char tile) { return tile == '.' || tile == 'H' || tile == 'C' || tile == 'R' || tile == 'P' || tile == 'E'; }
}

LevelFile LoadLevelFile(const std::filesystem::path& path) {
    std::ifstream input(path);
    int line = 0;
    const auto fail = [&](const std::string& message) -> void {
        throw std::runtime_error(path.string() + ":" + std::to_string(line) + ": " + message);
    };
    if (!input) fail("cannot open level");
    LevelFile level;
    std::string text;
    std::optional<LevelPoint> spawn, exit;
    std::vector<LevelPoint> checkpoints;
    bool metadata = false;
    while (std::getline(input, text)) {
        ++line;
        if (!text.empty() && text.back() == '\r') text.pop_back();
        if (text == "---") {
            if (metadata || level.tiles.empty()) fail("unexpected grid separator");
            metadata = true;
            continue;
        }
        if (!metadata) {
            if (text.empty() || (!level.tiles.empty() && text.size() != level.tiles.front().size()))
                fail("grid must be nonempty and rectangular");
            for (int col = 0; col < static_cast<int>(text.size()); ++col) {
                char& ch = text[col];
                const LevelPoint point{col, static_cast<int>(level.tiles.size()) + 1};
                if (std::string_view(".#=/-\\^!HCPER").find(ch) == std::string_view::npos)
                    fail("unknown tile at column " + std::to_string(col + 1));
                if (ch == 'P' || ch == 'E') {
                    auto& marker = ch == 'P' ? spawn : exit;
                    if (marker) fail("duplicate spawn or exit marker");
                    marker = point;
                    ch = '.';
                } else if (ch == 'C' || ch == 'R') {
                    checkpoints.push_back(point);
                    if (ch == 'R') level.routeCheckpoints.push_back(point);
                    ch = 'C';
                }
            }
            level.tiles.push_back(text);
            continue;
        }

        if (text.empty() || text.front() == ';') continue;
        std::istringstream record(text);
        std::string kind, extra;
        record >> kind;
        if (kind == "enemy") {
            EnemySpawn enemy{};
            std::string type, element;
            if (!(record >> enemy.column >> enemy.floor >> type >> element) || record >> extra)
                fail("expected enemy COLUMN FLOOR KIND ELEMENT");
            constexpr std::array types{"blade", "archer", "caster", "bomber", "shield"};
            constexpr std::array elements{"fire", "water", "wind", "electric", "mud"};
            const auto typeIt = std::find(types.begin(), types.end(), type);
            const auto elementIt = std::find(elements.begin(), elements.end(), element);
            if (typeIt == types.end() || (element != "void" && elementIt == elements.end()))
                fail("unknown enemy kind or element");
            enemy.kind = static_cast<EnemyKind>(typeIt - types.begin());
            if (element != "void") enemy.element = static_cast<Element>(elementIt - elements.begin());
            level.enemies.push_back(enemy);
        } else if (kind == "structure") {
            RouteStructure structure{};
            std::string type;
            if (!(record >> structure.start >> structure.end >> structure.row >> type) || record >> extra)
                fail("expected structure FIRST LAST ROW KIND");
            if (type == "gatehouse") structure.kind = StructureKind::Gatehouse;
            else if (type == "bridge") structure.kind = StructureKind::Footbridge;
            else if (type == "viaduct") structure.kind = StructureKind::Viaduct;
            else fail("unknown structure kind");
            level.structures.push_back(structure);
        } else if (kind == "crate") {
            LevelPoint at;
            if (!(record >> at.col >> at.row) || record >> extra) fail("expected crate COLUMN FLOOR");
            level.crateSites.push_back(at);
        } else if (kind == "trap") {
            Emitter trap{};
            std::string element, direction;
            if (!(record >> trap.at.col >> trap.at.row >> element >> direction >> trap.length) || record >> extra)
                fail("expected trap COLUMN ROW ELEMENT DIRECTION LENGTH");
            constexpr std::array names{"fire","water","wind","electric","mud"};
            auto found = std::find(names.begin(), names.end(), element);
            if (found == names.end() || trap.length < 1 || trap.length > 6) fail("invalid trap element or range");
            trap.element = static_cast<Element>(found - names.begin());
            trap.dx = (direction == "right") - (direction == "left");
            trap.dy = (direction == "down") - (direction == "up");
            if (!trap.dx && !trap.dy) fail("invalid trap direction");
            level.traps.push_back(trap);
        } else if (kind == "lever" || kind == "gate" || kind == "scroll" || kind == "vent") {
            ForestObject obj{};
            obj.kind = kind == "lever" ? ForestKind::Lever : kind == "gate" ? ForestKind::Gate :
                       kind == "scroll" ? ForestKind::Scroll : ForestKind::Vent;
            if (!(record >> obj.at.col >> obj.at.row)) fail("expected object column and floor");
            if ((kind == "lever" || kind == "gate") && !(record >> obj.link)) fail("missing gate ID");
            if (record >> extra) fail("unexpected object field");
            level.objects.push_back(obj);
        } else if (kind == "lightning") {
            LevelPoint marker;
            if (level.lightning || !(record >> marker.col >> marker.row) || record >> extra)
                fail("expected one lightning COLUMN FLOOR record");
            level.lightning = marker;
        } else {
            fail("unknown metadata record");
        }
    }
    if (input.bad()) fail("error reading level");
    if (!spawn || !exit) fail("expected exactly one P and one E");
    level.spawn = *spawn;
    level.exit = *exit;
    const int width = static_cast<int>(level.tiles.front().size());
    const int height = static_cast<int>(level.tiles.size());
    const auto landing = [&](LevelPoint point, bool player, const char* name) {
        const int side = player ? 1 : 0;
        if (point.col < side || point.col >= width - side || point.row < 2 || point.row >= height)
            fail(std::string(name) + " outside playable bounds");
        for (int col = point.col - side; col <= point.col + side; ++col) {
            if (!FlatFloor(level.tiles[point.row][col]) || !Clear(level.tiles[point.row - 1][col]) ||
                !Clear(level.tiles[point.row - 2][col]))
                fail(std::string(name) + " needs floor and headroom at column " + std::to_string(point.col) +
                     ", floor " + std::to_string(point.row));
        }
    };
    landing(level.spawn, true, "spawn");
    landing(level.exit, true, "exit");
    for (auto point : checkpoints) landing(point, true, "checkpoint");
    for (const auto& enemy : level.enemies) landing({enemy.column, enemy.floor}, false, "enemy");
    for (const auto& obj : level.objects) {
        landing(obj.at, false, "forest object");
        if (!obj.link.empty() && !std::any_of(level.objects.begin(), level.objects.end(), [&](const auto& other) {
            return other.link == obj.link && other.kind != obj.kind;
        })) fail("unpaired gate ID " + obj.link);
        if (obj.kind == ForestKind::Gate && (obj.at.row < 3 || level.tiles[obj.at.row-3][obj.at.col] != '.'))
            fail("gate needs three clear cells");
    }
    for (auto site : level.crateSites) landing(site, false, "crate");
    for (auto trap : level.traps) {
        for (int i = -1; i < trap.length; ++i) {
            const long x = long(trap.at.col) + trap.dx*i, y = long(trap.at.row) + trap.dy*i;
            if (x < 0 || x >= width || y < 0 || y >= height) fail("trap extends outside map");
            const char tile = level.tiles[y][x];
            if (i == -1 ? !FlatFloor(tile) : (tile != '.' && tile != 'H'))
                fail("trap needs a mounted emitter and clear firing lane");
        }
    }
    if (level.lightning) landing(*level.lightning, false, "lightning");
    for (const auto& structure : level.structures) {
        if (structure.start < 0 || structure.end < structure.start || structure.end >= width ||
            structure.row < 0 || structure.row >= height)
            fail("structure outside grid");
        for (int col = structure.start; col <= structure.end; ++col) {
            if (level.tiles[structure.row][col] != '=') fail("structure requires a deck");
        }
    }
    std::stable_sort(level.routeCheckpoints.begin(), level.routeCheckpoints.end(),
                     [](LevelPoint a, LevelPoint b) { return a.col < b.col; });
    return level;
}
