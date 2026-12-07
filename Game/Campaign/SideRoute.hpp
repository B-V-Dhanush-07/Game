#pragma once

#include <string>
#include <vector>

enum class RouteKind { Sky, Underwater, Secret };

inline constexpr int SideRouteColumns = 24;
inline constexpr int SideRouteExit = 21;
inline constexpr int SecretDoor = 12;

std::vector<std::string> BuildSideRoute(RouteKind kind, int chapter, int segment);
