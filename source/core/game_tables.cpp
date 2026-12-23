#include "game_tables.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace legion {
namespace {
std::int32_t next_value(std::istream& input) {
    Record<4> value;
    if (!input.read(reinterpret_cast<char*>(value.bytes.data()), 4))
        throw std::runtime_error("Short stuff.dat record at 0x471712");
    return value.i32(0);
}

// 0x402500 and the five other strncmp calls use the input token length.
// In particular, an empty token matches index zero.
int lookup(const auto& names, std::string_view token) {
    for (unsigned i = 0; i < names.bytes.size(); i += 20) {
        auto name = std::string_view(reinterpret_cast<const char*>(names.bytes.data() + i), 20);
        if (name.starts_with(token)) return int(i / 20);
    }
    return -1;
}
}

int GameTables::placement_type(std::string_view name) const {
    return name.starts_with("bt_") ? lookup(building_names, name) : lookup(unit_names, name);
}

GameTables::GameTables(const std::filesystem::path& app, Rules rules) : direction(app) {
    std::ifstream exe(find_file(app, "legion.exe"), std::ios::binary);
    auto read = [&](auto& record) {
        if (!exe.read(reinterpret_cast<char*>(record.bytes.data()), record.bytes.size()))
            throw std::runtime_error("Cannot read legion.exe game tables");
    };
    exe.seekg(0xd9800 + (0xac8b10 - 0xac6000));
    read(resource_ac8b10);
    exe.seekg(0xdc800 + (0xad6510 - 0xac9000));
    read(reloc_ad6510);
    // Pinned PE .data section. Keep the original defaults for records the
    // external files don't mention.
    exe.seekg(0x4b4ce8 - 0x402400);
    for (auto& table : movies) for (auto& name : table) read(name);
    exe.seekg(0x4c1d70 - 0x402400);
    read(scan);
    exe.seekg(0x4c1ed0 - 0x402400);
    read(abilities);
    exe.seekg(0x4d8aa0 - 0x402400);
    read(fire_colors);
    read(bitmap_header);
    exe.seekg(0x4d8b08 - 0x402400);
    read(smoke_spans);
    read(smoke_shapes);
    exe.seekg(0x4af5c0 - 0x402400);
    read(reward_labels);
    exe.seekg(0x4ae5fc - 0x402400);
    read(variant_vehicles);
    exe.seekg(0x4adb38 - 0x402400);
    read(vehicle_translation);
    exe.seekg(0x4c4390 - 0x402400);
    read(unit_values);
    read(building_values);
    exe.seekg(0x4addc0 - 0x402400);
    read(building_tech);
    exe.seekg(0x4ae0e0 - 0x402400);
    read(vehicle_tech);
    exe.seekg(0x4c20d0 - 0x402400);
    read(card_flags);
    exe.seekg(0x4af908 - 0x402400);
    read(card_limits);
    read(card_exclusions);
    read(initial_deck);
    exe.seekg(0x4afc00 - 0x402400);
    read(random_table);
    exe.seekg(0x4b0c00 - 0x402400);
    read(destination_x);
    read(destination_y);
    exe.seekg(0x4b0ca0 - 0x402400);
    read(initial_teams);
    exe.seekg(0x4c45e0 - 0x402400);
    read(radar_colors);
    exe.seekg(0x4b5b10 - 0x402400);
    read(radar_unit_marks);
    exe.seekg(0x4baf28 - 0x402400);
    read(visibility_masks);
    exe.seekg(0x4b5b98 - 0x402400);
    read(cleared_tiles);
    exe.seekg(0x4b811c - 0x402400);
    read(building_limit_message);
    exe.seekg(0x4b9e88 - 0x402400);
    read(sine);
    read(cosine);
    exe.seekg(0x4b5ee8 - 0x402400);
    read(field_4b5ee8);
    exe.seekg(0x4ba688 - 0x402400);
    read(building_names);
    exe.seekg(0x4baa70 - 0x402400);
    read(unit_names);
    exe.seekg(0x4af878 - 0x402400);
    read(power_up_types);
    exe.seekg(0x4c4210 - 0x402400);
    read(unit_choices);
    exe.seekg(0x4c20c4 - 0x402400);
    read(card_flags_before);
    exe.seekg(0x4b5e1e - 0x402400);
    read(mech_heights);
    exe.seekg(0x4b5ed0 - 0x402400);
    read(direction_4b5ed0);
    exe.seekg(0x4b9e48 - 0x402400);
    read(steps_4b9e48);
    exe.seekg(0x4bb738 - 0x402400);
    read(sight_fade);
    for (auto& row : buildings) read(row);
    for (auto& row : units) read(row);
    for (auto& row : effects) read(row);
    exe.seekg(0x4c4b20 - 0x402400);
    read(editor_indices);
    exe.seekg(0x4b8294 - 0x402400);
    read(editor_labels);
    exe.seekg(0x4b6658 - 0x402400);
    read(editor_dialog);
    if (rules == Rules::load) load_rules(app);
}

// 0x471380. Building rows leave three of the unit pointer fields alone.
void GameTables::bind_editor() {
    for (unsigned i = 0; ; ++i) {
        auto& row = editor.at(i);
        int id = editor_indices.i32(4 * i);
        if (id == -1) {
            row.set32(8, 0);
            break;
        }
        if (id < 1000) {
            row.set32(0, 1);
            constexpr unsigned offsets[]{48,12,28,22,24,36,40,10,16,44,26};
            for (unsigned j = 0; j < std::size(offsets); ++j)
                row.set32(8 + 4 * j, 0x4c0858 + 76 * id + offsets[j]);
        } else {
            id -= 1000;
            row.set32(0, 0);
            unsigned base = 0x4bb7b8 + 516 * id;
            row.set32(8, base + 20);
            row.set32(12, base + 12);
            row.set32(16, base + 28);
            row.set32(20, base + 32);
            row.set32(24, 0x4c4ab0);
            row.set32(36, base + 8);
            row.set32(40, base + 16);
            row.set32(44, 0x4c4ab0);
        }
        row.set32(4, id);
        last_editor = i;
    }
}

void GameTables::load_stuff(const std::filesystem::path& data) {
    auto path = lookup_file(data, "stuff.dat");
    if (!path) return;
    std::ifstream input(*path, std::ios::binary);
    if (!input) return;
    for (;;) {
        const int id = next_value(input);
        if (id == -1) break;
        if (id >= 1000) {
            auto& row = buildings.at(id - 1000);
            row.set32(12, next_value(input));
            for (auto offset : {28, 32, 8, 16}) row.set16(offset, next_value(input));
        } else {
            auto& row = units.at(id);
            row.set32(12, next_value(input));
            for (auto offset : {28, 22, 24}) row.set16(offset, next_value(input));
            row.set32(36, next_value(input));
            for (auto offset : {40, 10, 16, 26}) row.set16(offset, next_value(input));
        }
    }
    auto& tail = field_4b5ee8;
    // fread(tail, 1600, 1) ignores the result. A short read leaves old bytes.
    input.read(reinterpret_cast<char*>(tail.bytes.data()), tail.bytes.size());
    for (unsigned i = 0; i < 5; ++i) {
        auto product = std::int32_t(3u * tail.u32(0x50 + 4 * i));
        tail.set32(0x2d0 + 4 * i, product / 4);
    }
    bind_editor();
}

bool GameTables::load_dependencies(const std::filesystem::path& data, const char* name,
                                   Dependencies& output, bool buildings_only) {
    output.bytes.fill(0);
    auto path = lookup_file(data, name);
    if (!path) return false;
    std::ifstream input(*path, std::ios::binary);
    if (!input) return false;
    std::string token;
    while (input >> token) {
        if (token.front() == ';' || std::uint8_t(token.front()) <= 32) continue;
        auto separator = token.find('=');
        if (separator == std::string::npos || separator >= 80 || token.size() >= 512)
            throw std::runtime_error("Unsupported dependency token at 0x402427");
        std::string_view text(token);
        int source = lookup(building_names, text.substr(0, separator));
        if (source == -1) return false; // abort the entire loader
        text.remove_prefix(separator + 1);
        for (unsigned i = 0; ; ++i) {
            auto comma = text.find(',');
            auto part = text.substr(0, comma);
            if (i >= 50 || part.size() >= 80)
                throw std::runtime_error("Dependency list exceeded at 0x402467");
            int dest = buildings_only ? lookup(building_names, part) : lookup(unit_names, part);
            if (dest != -1) output.set16(2 * (source * 80 + dest), 1);
            if (comma == text.npos) break;
            text.remove_prefix(comma + 1);
        }
    }
    return true;
}

void GameTables::load_rules(const std::filesystem::path& app) {
    auto data = find_file(app, "data");
    load_stuff(data);
    if (!load_dependencies(data, "depend.dat", depend, true)) return;
    if (!load_dependencies(data, "vdepend.dat", vdepend, false)) return;
    load_dependencies(data, "build.dat", build, false);
}
}

void legion::MissionOffsets::load(const std::filesystem::path& app, LoadingProgress progress) {
    lookup_9d5ef0.bytes[0] = 0;
    // Index zero skips both the division and clamping at 0x40f75e.
    for (unsigned i = 1; i < lookup_9d5ef0.bytes.size(); ++i) {
        unsigned value = (255 - i) / 10;
        if (value <= 1) value = 2;
        if (value > 15) value += 0x74;
        lookup_9d5ef0.bytes[i] = static_cast<std::uint8_t>(value);
    }
    tox.bytes.fill(0);
    toy.bytes.fill(0);
    const auto data = find_file(app, "DATA");
    auto read = [&](const char* name, auto& table) {
        const auto file = lookup_file(data, name);
        if (!file) throw std::runtime_error(std::string("Unported 0x40838a drive fallback for ") + name);
        const auto size = std::filesystem::file_size(*file);
        if (size > table.bytes.size())
            throw std::runtime_error(std::string("Unsupported oversized offset table ") + name);
        last_file_size = static_cast<std::uint32_t>(size);
        std::ifstream input(*file, std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(table.bytes.data()), last_file_size))
            throw std::runtime_error(std::string("Failed to read ") + name);
    };
    read("tox.bin", tox);
    read("toy.bin", toy);
    progress();
    read("w1ox.bin", w1ox);
    read("w1oy.bin", w1oy);
    progress();
    read("w2ox.bin", w2ox);
    read("w2oy.bin", w2oy);
    progress();
}
