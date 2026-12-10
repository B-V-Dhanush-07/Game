#pragma once

#include "LevelFile.hpp"
#include "Game/Levels/TileMap.hpp"

class Player;
struct TrapPulse { SDL_FPoint source; SDL_FRect hit; float phase; };
TrapPulse SampleTrap(const Emitter& trap, float time);
void ApplyTraps(const std::vector<Emitter>& traps, Player& player, float time);
float CanopyWind(const SDL_FRect& box, float clock);
float VentPhase(float clock, int column);
void UpdateForestObjects(LevelFile& level, TileMap& map, const SDL_FRect& box, float clock, bool interact);
