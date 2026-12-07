#include "Game/Campaign/SideRoute.hpp"

#include <string_view>

#include "Game/Campaign/Chapter.hpp"

std::vector<std::string> BuildSideRoute(RouteKind kind, int chapter, int segment) {
    std::vector<std::string> rows(13, std::string(SideRouteColumns, '.'));
    constexpr std::string_view sky[] = {
        "####..####..###..#######",
        "####...####.####..######",
        "#####..###...###.#######",
    };
    constexpr std::string_view water[] = {
        "######!!#########^######",
        "#####^#######!!#########",
        "#####!##########!#######",
    };
    const int variation = (chapter + segment) % 3;
    for (int col = 0; col < SideRouteColumns; ++col) {
        if (kind == RouteKind::Sky && sky[variation][col] == '.') continue;
        rows[FloorRow][col] = kind == RouteKind::Sky ? '=' : '#';
        if (kind != RouteKind::Sky) rows[FloorRow + 1][col] = '#';
        if (kind == RouteKind::Underwater && water[variation][col] != '#')
            rows[FloorRow - 1][col] = water[variation][col];
    }
    rows[FloorRow - 1][2] = 'C';
    rows[FloorRow - 1][20] = 'C';
    if (kind == RouteKind::Sky) {
        for (int col : {5, 6, 11, 12, 16, 17}) rows[FloorRow - 2][col] = '=';
        for (int col : {8, 9, 13, 14}) rows[FloorRow - 4][col] = '=';
    } else if (kind == RouteKind::Underwater) {
        for (int col : {5, 6, 7, 15, 16, 17}) rows[FloorRow - 4][col] = '#';
        for (int col : {8, 9, 10, 11}) rows[FloorRow - 2][col] = '=';
        for (int col : {6, 7, 14, 15, 18}) rows[3][col] = '#';
        rows[FloorRow - 1][SecretDoor] = '.';
    } else {
        for (int col : {6, 7, 8, 9, 13, 14, 15, 16}) rows[FloorRow - 3][col] = '=';
        rows[FloorRow - 1][12] = 'C';
    }
    return rows;
}
