#pragma once
#include <array>
#include <cstdint>
#include <filesystem>

namespace legion {
struct MapLayers {
    std::array<std::uint8_t, 32768> t;
    std::array<std::uint8_t, 16384> l;
    std::array<std::uint8_t, 16384> o;
    std::array<std::uint8_t, 32768> ovl;
    std::array<std::uint8_t, 6000> cx;
    std::array<std::uint8_t, 6000> cy;
    std::array<std::uint8_t, 3000> ct;
    std::uint16_t coordinate_count; // 0x754f74, independent of the last word of MAPCX after load
    std::uint32_t last_file_size;
};

MapLayers load_map(const std::filesystem::path& app, std::int16_t number);
}
