#pragma once
#include "map.hpp"

namespace legion {
using CellBytes = std::array<std::uint8_t, 128 * 128>;

struct MapGrids {
    CellBytes coordinate_types; // 0x6d3920
    CellBytes grid_70e620;
    CellBytes grid_668cf0;
    std::array<std::uint8_t, 32768> grid_672d80;
    CellBytes grid_66da10;
};

// 0x421660 and 0x421740. Editor mode can bypass the land test.
void add_coordinate(MapLayers&, int x, int y, std::uint8_t type, bool ignore_land);
void rebuild_coordinates(MapLayers&, CellBytes&);
void decode_land(MapLayers&);

// 0x402d94..0x402e06, once after loading the raw layers.
void prepare_map(MapLayers& layers, MapGrids& grids, std::uint32_t mode_92ab5c);
}
