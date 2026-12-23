#include "ai.hpp"
#include "files.hpp"
#include <charconv>
#include <fstream>
#include <stdexcept>

namespace legion {
// 0x4040f8..0x404911 within 0x403350.
unsigned read_campaign_ai(const std::filesystem::path& app, const GameTables& tables,
                          MissionStart& s, std::span<const Building> buildings,
                          const SetupOptions& options, const std::function<void(Placement)>& create) {
    const auto players = s.field_803c40;
    if (players != 1 || options.mode != 0) return 0;
    s.field_8349f0 = 0;
    const auto map = static_cast<std::int16_t>(s.profile.map_6cdf10);
    const auto name = (options.side ? "Bmaps" : "Gmaps") + std::to_string(map) + ".ai";
    const auto file = lookup_file(find_file(app, "DATA"), name);
    std::ifstream input;
    if (file) input.open(*file, std::ios::binary);
    if (!input.is_open()) throw std::runtime_error("Unported 0x405060 at 0x404174 opening " + name);

    unsigned count = 0;
    for (std::string token; input >> token;) {
        const auto split = token.find('=');
        if (split == std::string::npos) throw std::runtime_error("Missing '=' at 0x4041db");
        auto key = token.substr(0, split);
        if (key.size() < 3 || key[1] != 't' || key[2] != '_') continue;
        const auto kind = key[0];
        const bool building = kind == 'b' || kind == 'y' || kind == 'd';
        if (!building && kind != 'v' && kind != 'p' && kind != 'x' && kind != 'f') continue;
        key[0] = building ? 'b' : 'v';
        const int index = tables.placement_type(key);
        if (index < 0) continue;
        auto hex = std::string_view(token).substr(split + 1);
        if (hex.starts_with("0x") || hex.starts_with("0X")) hex.remove_prefix(2);
        std::uint32_t value;
        if (std::from_chars(hex.data(), hex.data() + hex.size(), value, 16).ec != std::errc{})
            throw std::runtime_error("Invalid AI placement in " + name);
        const auto x = std::uint16_t((value >> 8) & 255), y = std::uint16_t(value & 255);
        s.profile.placement_x = x;
        s.profile.placement_y = y;
        auto& cash = s.team_rows.field_834a00;
        if (building) {
            s.field_4adb30 = 1;
            const auto team = std::uint16_t(players + (kind == 'b'));
            cash.at(team) = kind == 'd' ? 20000 : 200000;
            bool duplicate = false;
            if (kind == 'b') {
                for (int i = 0; i <= static_cast<std::int16_t>(s.field_83a402); ++i) {
                    const auto& b = buildings[i];
                    if (b.i32(0) && b.i32(4) == index && b.i32(24) == x && b.i32(28) == y) {
                        duplicate = true;
                        break;
                    }
                }
            }
            if (!duplicate) {
                const auto site = kind == 'b' ? 0x404354u : kind == 'y' ? 0x40443fu : 0x404521u;
                create({site, std::uint16_t(index), team, x, y});
                if (kind == 'b') ++count;
            }
            s.field_4adb30 = 0;
        } else {
            const auto owner = std::uint16_t(kind == 'p' ? s.field_668ccc : players + 1);
            cash.at(owner) = 200000;
            const auto team = kind == 'f' ? 99 : kind == 'x' ? players + 91 : owner;
            const auto site = kind == 'v' ? 0x404619u : kind == 'p' ? 0x40470bu :
                              kind == 'x' ? 0x404801u : 0x4048f1u;
            create({site, std::uint16_t(index + (value >> 16) * 256), std::uint16_t(team),
                    std::uint16_t(x * 32 + 16), std::uint16_t(y * 32 + 16)});
        }
    }
    return count;
}

unsigned ObjectWorld::place_campaign_ai(const std::filesystem::path& app, MissionStart& s,
                                         const SetupOptions& options, const GameText& text) {
    return read_campaign_ai(app, tables, s, buildings, options, [&](Placement p) {
        if (s.field_4adb30) {
            create_building(s, p.type, p.team, p.x, p.y);
            return;
        }
        create_unit(s, p.type, p.team, p.x, p.y, 0, options.mode, text);
    });
}
}
