#include "map_start.hpp"
#include <algorithm>
#include <stdexcept>

namespace {
using namespace legion;

std::uint16_t word(const auto& bytes, int index) {
    return static_cast<std::uint16_t>(bytes[2 * index] | (bytes[2 * index + 1] << 8));
}

void store(auto& bytes, int index, std::uint16_t value) {
    bytes[2 * index] = static_cast<std::uint8_t>(value);
    bytes[2 * index + 1] = static_cast<std::uint8_t>(value >> 8);
}

}

void legion::decode_land(MapLayers& layers) {
    // 0x438f50 decrements DI across row boundaries.
    std::uint16_t key = 30000;
    for (int x = 0; x < 128; ++x) {
        for (int y = 0; y < 128; ++y) {
            const int i = 128 * x + y;
            store(layers.t, i, static_cast<std::uint16_t>((word(layers.t, i) ^ key) - y));
            --key;
            layers.l[i] ^= static_cast<std::uint8_t>(x);
        }
    }
}

// 0x421660. The editor supplies 0x753410 for the bulk insertion path.
void legion::add_coordinate(MapLayers& layers, int x, int y, std::uint8_t type, bool ignore_land) {
    if (layers.coordinate_count >= 3000 || unsigned(x) >= 128 || unsigned(y) >= 128) return;
    const auto land = layers.l[x * 128 + y];
    if (!ignore_land && (!land || land > 2)) return;
    for (int i = 0; i < layers.coordinate_count; ++i) {
        if (word(layers.cx, i) == x && word(layers.cy, i) == y && layers.ct[i] == type)
            return;
    }
    const auto index = layers.coordinate_count;
    store(layers.cx, index, static_cast<std::uint16_t>(x));
    ++layers.coordinate_count;
    store(layers.cy, index, static_cast<std::uint16_t>(y));
    layers.ct[index] = type;
}

void legion::rebuild_coordinates(MapLayers& layers, CellBytes& types) {
    // 0x421740. Last write wins at each input cell. Keep unused list bytes.
    types.fill(0);
    const auto count = static_cast<std::int16_t>(layers.coordinate_count);
    if (count > 3000) throw std::runtime_error("Invalid coordinate count at 0x421776");
    for (int i = 0; i < count; ++i) {
        const auto x = static_cast<std::int16_t>(word(layers.cx, i));
        const auto y = static_cast<std::int16_t>(word(layers.cy, i));
        const int cell = x * 128 + y;
        if (cell < 0 || cell >= 16384)
            throw std::runtime_error("Outside coordinate table at 0x42179c");
        types[cell] = layers.ct[i];
    }
    layers.coordinate_count = 0;
    for (int x = 0; x < 128; ++x) {
        for (int y = 0; y < 128; ++y) {
            const int i = 128 * x + y;
            const auto type = types[i];
            if (!type) continue;
            if (layers.l[i] == 1) add_coordinate(layers, x, y, type, false);
            else if (x >= 4 && layers.l[i - 512] == 1) add_coordinate(layers, x - 4, y, type, false);
            else if (y >= 4 && layers.l[i - 4] == 1) add_coordinate(layers, x, y - 4, type, false);
            else if (x < 124 && layers.l[i + 512] == 1) add_coordinate(layers, x + 4, y, type, false);
            else if (y < 124 && layers.l[i + 4] == 1) add_coordinate(layers, x, y + 4, type, false);
            types[i] = 0;
        }
    }
}

void legion::prepare_map(MapLayers& layers, MapGrids& grids, std::uint32_t mode_92ab5c) {
    decode_land(layers);
    rebuild_coordinates(layers, grids.coordinate_types);
    for (int x = 0; x < 128; ++x) {
        std::fill_n(grids.grid_70e620.begin() + x * 128, 128, 0);
        std::fill_n(grids.grid_668cf0.begin() + x * 128, 128, 0);
        for (int y = 0; y < 128; ++y) {
            const int i = x * 128 + y;
            store(grids.grid_672d80, i, 0);
            grids.grid_66da10[i] = 0;
            if (mode_92ab5c == 2) {
                grids.grid_66da10[i] = 1;
                store(grids.grid_672d80, i, 0xff);
            }
        }
    }
}
