#pragma once
#include "mission_palette.hpp"
#include <stdexcept>

namespace legion {
struct TileReadError : std::runtime_error {
    explicit TileReadError(std::size_t pos)
        : std::runtime_error("Read beyond terrain bank at 0x408835"), offset(pos) {}
    std::size_t offset;
};

struct TerrainTiles {
    std::size_t bank{}; // 0x859520
    std::uint32_t last{}, mode{}; // 0x835030, 0x6cc850
    std::array<std::size_t, 3> troops{}; // 0x85304c, 0x83a4b8, 0x8574f0

    void load(const std::filesystem::path& app, GraphicMemory& memory, MissionPalette& palette,
              bool use_arena, std::int16_t terrain, std::uint32_t resolution, LoadingProgress progress = {});
};
}
