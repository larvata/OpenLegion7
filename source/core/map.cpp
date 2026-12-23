#include "map.hpp"
#include "files.hpp"
#include <cstdio>
#include <fstream>
#include <span>
#include <stdexcept>
#include <string>

legion::MapLayers legion::load_map(const std::filesystem::path& app, std::int16_t number) {
    const auto data = find_file(app, "DATA");
    char suffix[8];
    std::snprintf(suffix, sizeof suffix, ".%03d", static_cast<int>(number));
    MapLayers layers{};
    // 0x408360, successful local file path. Only the installed table sizes
    // are verified. Never let a malformed file overwrite adjacent tables.
    auto read = [&](const char* stem, std::span<std::uint8_t> dest) {
        const auto name = std::string(stem) + suffix;
        std::filesystem::path file;
        try {
            file = find_file(data, name);
        } catch (const std::runtime_error&) {
            throw std::runtime_error("Unported 0x40838a drive fallback for " + name);
        }
        const auto length = std::filesystem::file_size(file);
        if (length != dest.size())
            throw std::runtime_error("Unsupported map layer length for " + name);
        layers.last_file_size = static_cast<std::uint32_t>(length);
        std::ifstream stream(file, std::ios::binary);
        if (!stream.read(reinterpret_cast<char*>(dest.data()), layers.last_file_size))
            throw std::runtime_error("Failed to read " + name);
    };
    // 0x402d07..0x402d93, before 0x438f50.
    read("MAPT", layers.t);
    read("MAPL", layers.l);
    read("MAPO", layers.o);
    read("MAPOVL", layers.ovl);
    read("MAPCX", layers.cx);
    read("MAPCY", layers.cy);
    read("MAPCT", layers.ct);
    layers.coordinate_count = static_cast<std::uint16_t>(layers.cx[5998] | (layers.cx[5999] << 8));
    return layers;
}
