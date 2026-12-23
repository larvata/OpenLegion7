#include "objects.hpp"
#include <stdexcept>
#include <algorithm>

namespace legion {
// 0x420180. Both 0x422390 and 0x42240a reserve before writing the building.
std::int16_t ObjectWorld::reserve_building(MissionStart& s, std::int32_t team) {
    const auto count = static_cast<std::int16_t>(s.field_834f88);
    if (count <= 0) throw std::runtime_error("Invalid team count at 0x420193");
    const auto size = s.field_803c40 == 1 ? 798 : 800 / count;
    const auto begin = s.field_803c40 == 1 ? 0 : (team - 1) * size;
    for (int index = begin; index < begin + size - 1; ++index) {
        if (static_cast<unsigned>(index) >= buildings.size())
            throw std::runtime_error("Building index outside table at 0x4201df");
        auto& b = buildings[index];
        if (b.u32(0) || b.u32(12)) continue;
        s.field_83a402 = 798;
        b.set32(12, static_cast<std::int16_t>(s.field_803c48) + 10);
        return static_cast<std::int16_t>(index);
    }
    return -1;
}

// 0x421d40..0x4228f9, immediate placement with the startup flag set.
ObjectWorld::Footprint ObjectWorld::place_footprint(MissionStart& s, std::int16_t type,
                                                    std::int16_t team, std::int16_t x,
                                                    std::int16_t y) {
    if (type > 22) return {};
    if (s.field_4adb30 != 1) throw std::runtime_error("Unported placement tests at 0x421e02");
    auto& rows = s.team_rows;
    const auto teams = static_cast<std::int16_t>(s.field_834f88);
    if (teams <= 0) throw std::runtime_error("Invalid team count at 0x422316");
    if (static_cast<std::int16_t>(rows.field_85e7d0.at(team)) >= 800 / teams) {
        if (team == s.field_668ccc) {
            s.field_773408 = 1;
            s.field_6df1b0.bytes.fill(0);
            const auto& message = tables.building_limit_message.bytes;
            std::copy(message.begin(), message.end(), s.field_6df1b0.bytes.begin());
            s.field_805a54 = s.field_4b5b3c = 150;
            s.field_4b5b40 = 15;
            s.field_79fde4 = 0;
        }
        return {};
    }
    if (!s.field_6e5a60) {
        const auto index = reserve_building(s, team);
        if (index < 0) return {};
        s.field_4b5654 = index;
    }
    if (s.reset.field_71667c == 1) throw std::runtime_error("Unported queue at 0x4223ce");
    return place_tail(s, type, team, x, y);
}

// 0x4224e3..0x4228f9: write the footprint for the slot in 0x4b5654.
ObjectWorld::Footprint ObjectWorld::place_tail(MissionStart& s, std::int16_t type, std::int16_t team,
                                               std::int16_t x, std::int16_t y) {
    auto& rows = s.team_rows;
    // 0x4224e3 reloads both dimensions, dropping the earlier mode-1 padding.
    const auto& rule = tables.buildings.at(type);
    const auto side = rows.field_6df140.at(team);
    const auto width = rule.i16(2 * side);
    auto height = rule.i16(4 + 2 * side);
    auto tile_at = [&](int column, int row) {
        return rule.i16(56 + 200 * side + 20 * row + 2 * column);
    };
    if (tile_at(0, height) == 6 && static_cast<std::int16_t>(s.field_803c40) >= team)
        ++height;
    const auto slot = static_cast<std::int16_t>(s.field_4b5654);
    s.field_4b5654 = -1;
    s.field_83a402 = 798;
    if (slot < 0) throw std::runtime_error("Unported negative building slot at 0x423230");

    auto terrain = [&](int cell) {
        return layers.t.at(2 * cell) | (layers.t.at(2 * cell + 1) << 8);
    };
    auto write = [&](int cell, std::uint16_t tile) {
        layers.t.at(2 * cell) = std::uint8_t(tile);
        layers.t.at(2 * cell + 1) = std::uint8_t(tile >> 8);
    };
    auto covered = [&](int cell) {
        const int tile = terrain(cell);
        return tile >= 3000 && tile <= 3064;
    };
    bool cleanup = false;
    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {
            const int cell = (x + i) * 128 + y + j;
            const auto tile = tile_at(i, j);
            if (covered(cell)) cleanup = true;
            if (tile == -1) continue;
            write(cell, tile);
            auto& owner = s.grid_8464f0.at(cell);
            // 0x4225f8 writes MAPL at 0x8352f0. MissionRuntime copies it
            // after the startup placements. All later consumers, including
            // the preview and demolition, use the live grid.
            auto& land = s.field_4adb30 == 1 ? layers.l.at(cell) : s.grid_8352f0.at(cell);
            owner = std::uint8_t(team);
            land = type == 6 ? 4 : 3;
            if (type == 3) {
                land = 5;
                owner = 0;
            }
            if ((tile >= 6 && tile <= 8) || (type == 12 && j > 0) ||
                (type == 8 && height - j == 2)) {
                land = 1;
                owner = 0;
            }
            if (type != 14) {
                const auto packed = mission.inverse.at(cell);
                const int index = std::int16_t(packed >> 16) * 128 + int(packed & 4095);
                s.grid_78bdd0.at(index) = std::uint8_t(team);
            }
        }
    }
    if (mode_83e4d0 == 1 && type == 0) {
        // 0x4226dc..0x42277b. The four flag tiles have ownership
        // but leave the terrain class and radar marks untouched.
        for (int j = 0; j < 2; ++j) {
            for (int i = 0; i < 2; ++i) {
                const int cell = (x + width + i) * 128 + y + j;
                write(cell, std::uint16_t(0x491 + 10*j + i));
                s.grid_8464f0.at(cell) = std::uint8_t(team);
            }
        }
        create(44, team, std::int16_t((x + width + 1) * 32), std::int16_t((y + 1) * 32));
    }

    // 0x42278e restarts from zero after marking each matching X as 9999.
    // Only that entry changes during the search, so earlier misses stay misses.
    if (cleanup) {
        for (unsigned n = 0; n < s.field_9098b0.size(); ++n) {
            auto& rx = s.field_9098b0[n];
            const auto ry = s.field_909ef0[n];
            const auto w = s.field_909bd0[n], h = s.field_909590[n];
            if (rx == 9999 || std::int32_t(rx + w) < x || std::int32_t(ry + h) < y ||
                x + width < std::int32_t(rx) || y + height < std::int32_t(ry)) continue;
            for (int i = 0; i < std::int32_t(w); ++i) {
                for (int j = 0; j < std::int32_t(h); ++j) {
                    const int cell = (std::int16_t(rx) + i) * 128 + std::int16_t(ry) + j;
                    if (covered(cell)) write(cell, tables.cleared_tiles.u16(2 * ((i + j) & 3)));
                }
            }
            rx = 9999;
        }
    }
    if (type != 1) s.field_753410 = 0;
    mark_rectangle(x - 3, y - 1, width + 6, height + 3);
    return {slot, width, height};
}

// 0x4228fa through the return at 0x42322f.
std::int16_t ObjectWorld::create_building(MissionStart& s, std::int16_t type, std::int16_t team,
                                          std::int16_t x, std::int16_t y) {
    return finish_building(s, type, team, x, y, place_footprint(s, type, team, x, y));
}

// 0x4228fa..0x42322f: the building record for a placed footprint.
std::int16_t ObjectWorld::finish_building(MissionStart& s, std::int16_t type, std::int16_t team,
                                          std::int16_t x, std::int16_t y, Footprint footprint) {
    const auto [slot, width, height] = footprint;
    if (slot < 0) return -1;
    if (static_cast<unsigned>(slot) >= buildings.size())
        throw std::runtime_error("Invalid building slot at 0x422947");
    auto& r = s.team_rows;
    const bool counted = type != 1 && type != 3 && type != 6 && type != 14;
    if (counted) ++r.field_85e7d0.at(team);
    if (type == 10) ++r.field_77b490.at(team);
    const auto& rule = tables.buildings.at(type);
    auto& b = buildings[slot];
    const auto side = r.field_6df140.at(team);
    const int rows = rule.i16(4 + 2 * side);
    b.set32(0, team);
    b.set32(4, type);
    b.set32(8, 1);
    b.set32(16, std::int16_t(side));
    auto& serial = r.field_853050.at(team * 40 + type);
    b.set32(12, std::int16_t(s.field_803c48) + 10);
    b.set32(20, std::int16_t(++serial));
    b.set32(24, x);
    b.set32(28, y);
    b.set32(32, width);
    b.set32(36, rows); // Excludes the optional entrance row.
    b.set32(84, std::uint32_t(rule.u16(8)) << 16);
    b.set32(88, rule.i16(8));
    b.set32(100, b.u32(84));
    for (int offset : {92, 220, 52, 160, 180, 60, 64, 192, 196, 216}) b.set32(offset, 0);
    for (int offset : {116, 120, 172, 176, 56, 68, 140}) b.set32(offset, -1);
    b.set32(104, 1);
    const bool discount = std::int32_t(r.field_7533e0.at(team)) > 0;
    const bool fast = discount || std::int32_t(s.reset.counters_40f5f6.at(1).at(team) /* 0x9d5a70 */) > 0;
    // 0x422b6e: +0x6c and +0x70 take the build time (quartered by a running
    // 0x7533e0 or 0x9d5a70); during the startup (0x4adb30) +0x6c is 1.
    const auto time = rule.i16(16) / (fast ? 4 : 1);
    b.set32(108, s.field_4adb30 ? 1 : time);
    b.set32(112, time);
    b.set32(148, rule.u32(40));
    b.set32(44, x & 3);
    b.set32(48, std::int16_t(s.field_4b5b78));
    b.set32(152, 4);
    b.set32(156, (slot & 3) + 3);
    b.set32(132, (x & 7) * 4 - 16);
    b.set16(40, 0);

    auto& left = s.field_773440.at(team);
    auto& right = s.field_77b460.at(team);
    auto& top = s.field_77b470.at(team);
    auto& bottom = s.field_77b480.at(team);
    if (type == 0) {
        left = r.field_70d860[team] = x - 1;
        top = s.field_70db40[team] = y - 1;
        right = x + width;
        bottom = y + height;
        r.field_716640[team] = x + width / 2;
        r.field_716660[team] = y + height / 2;
        r.field_7f7df0[team] = 0;
        r.field_716d70[team] = slot;
        ++r.field_66ccf2;
        if (s.field_75ba10 == team) {
            r.field_6df700 = x;
            r.field_6df702 = y;
        }
    } else if (counted && type != 10 && type != 22) {
        if (std::int16_t(left) > x - 1) left = x - 1;
        if (std::int16_t(top) > y - 1) top = y - 1;
        if (std::int16_t(right) < x + width + 1) right = x + width + 1;
        if (std::int16_t(bottom) < y + height + 1) bottom = y + height + 1;
    }
    if (std::int16_t(left) < 0) left = 0;
    if (std::int16_t(top) < 0) top = 0;
    if (std::int16_t(right) >= 128) right = 127;
    if (std::int16_t(bottom) >= 128) bottom = 127;
    if (type != 1) s.field_4b5b78 = (s.field_4b5b78 + 1) & 7;
    r.field_834a00.at(team) -= rule.i32(12) / (discount ? 2 : 1);
    if (team == s.field_668ccc) {
        const auto scale = s.field_6cc850;
        const int mask = type == 6 ? 8 : type == 14 ? 4 : 16;
        const int origin_x = x + width / 2 - 5 * scale;
        const int origin_y = y + rows / 2 - 5 * scale;
        for (int i = 0; i < 11 * scale; ++i) {
            for (int j = 0; j < 11 * scale; ++j) {
                const int a = origin_x + i, c = origin_y + j;
                if (a <= 0 || c <= 0 || a >= 128 || c >= 128) continue;
                const int cell = a * 128 + c;
                mission.grids.grid_668cf0[cell] = 2;
                mission.grids.grid_70e620[cell] = 3;
                if (!tables.visibility_masks.bytes.at(mask * 121 + j / scale * 11 + i / scale)) continue;
                mission.grids.grid_66da10[cell] = 3;
                mission.grids.grid_672d80[cell * 2] = 255;
                mission.grids.grid_672d80[cell * 2 + 1] = 0;
                const auto packed = mission.inverse[cell];
                const int dest = int(packed & 4095) * 128 + std::int16_t(packed >> 16);
                s.grid_85a760.at(dest) = s.grid_6e0e80.at(dest);
            }
        }
    }
    if (s.head_665680) link_member(s, team, slot, -1);
    s.field_83a402 = 798;
    return slot;
}
}
