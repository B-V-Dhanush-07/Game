#include "Game/Campaign/ForestObjects.hpp"
#include "Game/Campaign/Battle.hpp"
#include <algorithm>
#include <array>
#include "Game/Player/Player.hpp"

#include <cmath>
#include <iostream>
#include <queue>
#include <set>
#include <tuple>

// Search for a continuous input trace through successive rooms. Every edge
// advances the shipped controller at 60 Hz, including its ceiling and drop rules.
struct Goal { int col, floor; bool shrine = false; };
struct State { Player player; float score; int steps; };
struct Earlier {
    bool operator()(const State& a, const State& b) const { return a.score > b.score; }
};
struct Action { int dx, climb; bool jump; };
constexpr Action actions[]{{1,0,0},{-1,0,0},{1,0,1},{-1,0,1},{0,0,1},
                           {0,-1,0},{0,1,0},{0,1,1},{0,0,0}};
bool reach(Player& player, TileMap& map, Goal g, const std::vector<LevelPoint>& vents, const std::vector<Emitter>& traps, int& ticks) {
    const float tx = (g.col + 0.5f) * 64, ty = g.floor * 64;
    const auto offset = [&](const Player& p) {
        const auto r = p.GetRect();
        return std::pair{r.x + r.w/2 - tx, r.y + r.h - ty};
    };
    std::priority_queue<State,std::vector<State>,Earlier> q;
    std::set<std::tuple<int,int,int,int>> seen;
    q.push({player,0,0});
    for (int n=0; !q.empty() && n<6000; ++n) {
        const auto state=q.top(); q.pop();
        for (const auto action : actions) {
            Player next=state.player;
            const float oldY=next.GetRect().y;
            for (int frame=0; frame<14; ++frame) {
                const int tick = ticks + state.steps * 14 + frame;
                for (auto v : vents)
                    map.SetTile(v.col, v.row-1, VentPhase(tick/60.0f, v.col) >= 3.0f ? '!' : '.');
                next.ReadMovement(action.dx, action.climb, action.jump && frame==0, action.jump, false);
                next.Update(1.0f/60, map, 1.0f, CanopyWind(next.GetRect(), tick/60.0f)*0.4f);
                ApplyTraps(traps, next, tick/60.0f);
                if (next.GetHealth().hearts < player.GetHealth().hearts) break;
                const auto [dx,dy]=offset(next);
                int cp, row;
                next.GetCheckPointTile(cp, row);
                if (std::abs(dx)<18 && std::abs(dy)<5 && (!g.shrine || (cp==g.col && row==g.floor-1))) {
                    player = next;
                    ticks = tick + 1;
                    return true;
                }
            }
            if (next.GetHealth().hearts < player.GetHealth().hearts) continue;
            const auto [dx,dy]=offset(next);
            if (std::abs(dx)>900 || std::abs(dy)>950) continue;
            if (!seen.emplace(std::lround(dx/15),std::lround(dy/19),std::lround(next.HorizontalSpeed()/210),
                              std::lround((next.GetRect().y-oldY)/26)).second) continue;
            q.push({next,std::hypot(dx,dy)+state.steps*3.0f,state.steps+1});
        }
    }
    std::cerr<<"Unreachable waypoint "<<g.col<<","<<g.floor<<" from "<<player.GetRect().x/64<<","<<(player.GetRect().y+90)/64<<"\n";
    return false;
}
// With the shrine chambers sealed, even a point must not leak through a
// partition. The separate controller search below proves actual traversal.
bool separated(const LevelFile& level) {
    auto cells = level.tiles;
    for (const auto shrine : level.routeCheckpoints) {
        for (int y = shrine.row - 6; y <= shrine.row + 6; ++y)
            for (int x = shrine.col - 1; x <= shrine.col + 1; ++x) cells[y][x] = '#';
    }
    int group = 0;
    for (Goal seed : {Goal{8,17}, Goal{10,24}, Goal{7,33}}) {
        if (cells[seed.floor][seed.col] != '.') return false;
        std::queue<Goal> pending;
        pending.push(seed);
        const char mark = '0' + group++;
        cells[seed.floor][seed.col] = mark;
        while (!pending.empty()) {
            const auto at = pending.front();
            pending.pop();
            for (auto [dx,dy] : std::array<std::pair<int,int>,4>{{{0,1},{0,-1},{1,0},{-1,0}}}) {
                const int x = at.col + dx, y = at.floor + dy;
                if (x < 0 || x >= int(cells[0].size()) || y < 0 || y >= int(cells.size())) continue;
                char& tile = cells[y][x];
                if (tile == '#' || tile == '=' || tile == mark) continue;
                tile = mark;
                pending.push({x,y});
            }
        }
    }
    return true;
}

bool checkCrateRewards(bool projectile) {
    TileMap map;
    std::vector<std::string> rows(10, std::string(14,'.'));
    rows[8].assign(14,'#');
    map.LoadFromStrings(rows);
    Battle battle;
    battle.Load({});
    battle.ScatterCrates({{7,8}});
    Player player;
    player.PlaceAt(projectile ? 220 : 413, 8*64);
    for (int attempt=0; attempt<2; ++attempt) {
        if (projectile) player.BeginThrow(Element::Water);
        else player.BeginStrike(Element::Water);
        for (int tick=0; tick<80; ++tick) {
            player.Update(1.0f/60,map);
            battle.Update(1.0f/60,player,map);
        }
        if (battle.Crates().front().brokenAt < 0 || battle.Coins() != battle.Crates().front().reward)
            return false;
    }
    return true;
}

int main() {
    if (!checkCrateRewards(false) || !checkCrateRewards(true)) {
        std::cerr << "Crate reward did not match the blade or projectile hit\n";
        return 1;
    }
    auto level=LoadLevelFile("Levels/chapter01.txt");
    const std::vector<std::vector<Goal>> routes{
        {{4,19},{18,19},{18,12},{9,12},{9,6},{18,5},{23,6},{26,12},{23,6},{32,8},{38,10},{41,12},{41,15},{45,15},{45,19},{50,19}},
        {{10,25},{20,23},{24,23},{24,28},{17,28},{17,33},{24,33},{31,31},{40,28}},
        {{4,34},{10,36},{15,38},{15,42},{9,42},{9,48},{18,47},{21,47},{25,53},{21,47},{31,46},{33,40},{29,40},{29,36},{36,35},{43,34},{50,33}}
    };
    if (!separated(level)) {
        std::cerr << "A route crosses a separator outside the shrines\n";
        return 1;
    }
    std::vector<LevelPoint> vents;
    for (auto obj : level.objects) if (obj.kind == ForestKind::Vent) vents.push_back(obj.at);
    for (int route=0;route<3;++route) {
        TileMap map;
        map.LoadFromStrings(level.tiles, true);
        for (int hub : {4,50}) {
            for (int x=hub-1;x<=hub+1;++x) {
                if (route!=0) map.SetTile(x,21,'#');
                if (route!=2) map.SetTile(x,29,'#');
            }
            if (route!=1) for(int y=23;y<26;++y) map.SetTile(hub==4?8:47,y,'#');
        }
        auto run = level;
        int ticks = 0;
        Player player;
        player.PlaceAt((level.spawn.col+.5f)*64,level.spawn.row*64);
        UpdateForestObjects(run, map, player.GetRect(), 0, false);
        const auto visit = [&](Goal g) { return reach(player, map, g, vents, level.traps, ticks); };
        if (!map.IsSolid(32,26) || !visit({4,26,true})) return 1;
        for (auto g : routes[route]) {
            if (!visit(g)) return 1;
            UpdateForestObjects(run, map, player.GetRect(), ticks/60.0f, false);
            if (route==1 && g.col==17 && g.floor==33) {
                // Verify the lever, then close the gate again to test the bypass.
                if (!visit({19,33})) return 1;
                UpdateForestObjects(run, map, player.GetRect(), ticks/60.0f, true);
                if (map.IsSolid(32,26)) return 1;
                for (auto& obj : run.objects) if (obj.kind==ForestKind::Lever) obj.active=false;
                UpdateForestObjects(run, map, player.GetRect(), ticks/60.0f, false);
            }
        }
        const int scrolls = std::count_if(run.objects.begin(), run.objects.end(), [](const ForestObject& obj) {
            return obj.kind == ForestKind::Scroll && obj.active;
        });
        if (scrolls != (route==1 ? 0 : 1)) return 1;
        if (!visit({50,26,true}) || !visit({level.exit.col,level.exit.row})) return 1;
        int col,row;
        player.GetCheckPointTile(col,row);
        if (col!=50) { std::cerr<<"Missed final shrine on route "<<route<<"\n"; return 1; }
        std::cout<<"Traversed isolated route "<<route+1<<" and reached exit\n";
    }
}
