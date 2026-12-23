#include "unit_update.hpp"
#include "fixed.hpp"
#include "music_playback.hpp"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace legion {
// The PE indexes bytes relative to 0x8352f0 even when callers supply
// pixel coordinates. Keep the mapped neighbours separate in the port.
std::uint8_t terrain_byte(const StepContext& c, std::int32_t cell, const char* site) {
    if (std::size_t(cell) < c.s.grid_8352f0.size()) return c.s.grid_8352f0[cell];
    const auto address = 0x8352f0u + std::uint32_t(cell);
    // Shots in G6 pass west of column zero. 0x42a6f7 still tests
    // the addressed byte for a wall, including bytes of live fields.
    const auto word = [address](std::uint16_t v) {
        return std::uint8_t(v >> (8 * (address & 1)));
    };
    // A G6 shot crosses team 7's balance (0x834a1e) and reaches
    // the 128 x 96 thumbnail written on entering options (0x41c958).
    const auto& preview = c.step.preview_8319f0.bytes;
    if (address - 0x8319f0u < preview.size()) return preview[address - 0x8319f0u];
    const auto& cash = c.s.team_rows.field_834a00;
    if (address - 0x834a00u < 4 * cash.size())
        return std::uint8_t(cash[(address - 0x834a00u) / 4] >> (8 * (address & 3)));
    // In alternate B4, slot 5 crosses byte 8 of the last message.
    // 0x465766 copies through the NUL and leaves later bytes intact.
    const auto& sent = c.step.sent_834a20.bytes;
    if (address - 0x834a20u < sent.size()) return sent[address - 0x834a20u];
    if (address - 0x834a80u < 2 * c.s.team_rows.field_834a80.size())
        return word(c.s.team_rows.field_834a80[(address - 0x834a80u) / 2]);
    if (address - 0x834f80u < 2) return word(c.step.message.timer_834f80);
    if (address - 0x834f82u < 2) return 0;
    if (address - 0x834f84u < 4) return std::uint8_t(c.s.field_834f84 >> (8 * (address & 3)));
    if (address - 0x834f88u < 2) return word(c.s.field_834f88);
    if (address - 0x834f8au < 2) return word(c.panels.overlays.field_834f8a);
    if (address - 0x834f8cu < 4) return std::uint8_t(c.step.bank_834f8c >> (8 * (address & 3)));
    // The selection mode ends at 0x834f92. 0x4019a3 reads the
    // next word, the outgoing queue tail, at 0x834f94.
    if (address - 0x834f90u < 2) return word(c.s.field_834f90);
    if (address - 0x834f92u < 2) return 0;
    if (address - 0x834f94u < 2) return word(c.s.commands.field_834f94);
    if (address >= 0x834f96 && address < 0x834fa0) return 0;
    if (address - 0x834fa0u < 2 * c.s.team_rows.field_834fa0.size())
        return word(c.s.team_rows.field_834fa0[(address - 0x834fa0u) / 2]);
    if (address - 0x834fb0u < 2) return word(c.s.field_834fb0);
    if (address - 0x834fb2u < 2) return word(c.screen.field_834fb2);
    if (address - 0x834fb4u < 2) return word(c.screen.field_834fb4);
    if (address >= 0x834fb6 && address < 0x835030) return 0;
    if (address - 0x835030u < 4) return std::uint8_t(c.tiles.last >> (8 * (address & 3)));
    if (address - 0x835034u < 2) return word(c.step.field_835034);
    if (address >= 0x835036 && address < 0x835040) return 0;
    if (address - 0x835040u < 2 * c.s.field_835040.size())
        return word(c.s.field_835040[(address - 0x835040u) / 2]);
    if (address >= 0x835054 && address < 0x835060) return 0;
    // Missed shots can travel left of the map. The high bytes of the
    // ranks and the zero-filled gaps beside 0x8351d0 are then visible.
    if (address - 0x835260u < 4 * c.s.team_rows.field_835260.size())
        return std::uint8_t(c.s.team_rows.field_835260[(address - 0x835260u) / 4] >> (8 * (address & 3)));
    // In G6 projectiles travel another two columns west. 0x40fd1a
    // clears the 55 words at 0x835060. Both stores to the key array
    // at 0x8350f0 are skipped for a single player at 0x44a873.
    if (address - 0x835060u < 2 * c.s.field_835060.size())
        return word(c.s.field_835060[(address - 0x835060u) / 2]);
    if (address - 0x8350ceu < 2) return 0;
    if (address - 0x8350d0u < 2 * c.s.team_rows.field_8350d0.size())
        return word(c.s.team_rows.field_8350d0[(address - 0x8350d0u) / 2]);
    if (address - 0x8350e0u < 2) return word(c.step.message.length_8350e0);
    // B10's formation reaches the gap between the major message
    // length and the first remote key at 0x8350f0.
    if (address >= 0x8350e2 && address < 0x8350f0) return 0;
    if (c.s.field_803c40 == 1 && address - 0x8350f0u < 16) return 0;
    // G7 and G2 cross 0x835150 and the HowToWin dword at 0x835250.
    if (address >= 0x835100 && address < 0x835150) return 0;
    if (address - 0x835150u < 2) return std::uint8_t(c.s.team_rows.field_835150 >> (8 * (address & 1)));
    if (address - 0x835250u < 4) return std::uint8_t(c.s.profile.how_to_win >> (8 * (address & 3)));
    if (address >= 0x835254 && address < 0x835260) return 0;
    if (address - 0x8351d0u < 2) return std::uint8_t(c.s.field_8351d0 >> (8 * (address & 1)));
    if ((address >= 0x835152 && address < 0x8351d0) ||
        (address >= 0x8351d2 && address < 0x835250)) return 0;
    // Ore growth at 0x46f23d reaches the padding after the ranks,
    // the adjacent HUD values, and the eight flag sprite pointers.
    if (address >= 0x835280 && address < 0x8352f0) return 0;
    if (address >= 0x8392fc && address < 0x839340) {
        const auto& p = c.panels;
        const auto shift = 8 * (address & 3);
        // 0x45ef72 reads byte 1 of the METAL3 pointer in G13. Draw
        // commands hold bank indices, while terrain tests see PE addresses.
        auto bank_byte = [&](std::size_t bank) {
            // Before the loader binds the first bank, these globals
            // are still in the zero-filled tail of the data section.
            if (!c.step.graphics_memory) {
                if (!bank) return std::uint8_t{0};
                throw std::runtime_error(site);
            }
            return std::uint8_t(c.step.graphics_memory->mission_address(bank, site) >> shift);
        };
        if (address - 0x839300u < 4) return bank_byte(p.metal3);
        if (address - 0x839310u < 32) {
            const std::array flags{p.ctfblue_839310, p.ctfblue, p.ctfred, p.ctfgreen,
                                   p.ctfyel, p.ctfblack, p.ctfwhite, p.ctfblue_83932c};
            return bank_byte(flags[(address - 0x839310) / 4]);
        }
        if (address - 0x839330u < 2) return std::uint8_t(c.s.field_839330 >> shift);
        return 0;
    }
    if (c.s.field_803c40 == 1 && address - 0x839340u < 0x1000) return 0; // 0x435f11, 0x44b1c3
    // The pixel arguments at 0x4241c2 in G9 index the aircraft grid.
    if (address - 0x83a4d0u < c.s.grid_83a4d0.size()) return c.s.grid_83a4d0[address - 0x83a4d0u];
    if (address - 0x83e4e0u < c.s.grid_83e4e0.bytes.size()) return c.s.grid_83e4e0.bytes[address - 0x83e4e0u];
    if (address - 0x85a760u < c.s.grid_85a760.size()) return c.s.grid_85a760[address - 0x85a760u];
    if (address - 0x8464f0u < c.s.grid_8464f0.size()) return c.s.grid_8464f0[address - 0x8464f0u];
    if (address - 0x84a500u < c.world.layers.ovl.size()) return c.world.layers.ovl[address - 0x84a500u];
    if (address - 0x852510u < c.step.fire_852510.bytes.size()) return c.step.fire_852510.bytes[address - 0x852510u];
    // (1036,524) in G9 indexes the dependency table at 0x855afc.
    const auto& dependencies = c.world.tables.vdepend.bytes;
    if (address - 0x8532e0u < dependencies.size()) return dependencies[address - 0x8532e0u];
    // G13 reaches this 8 x 256 word array at 0x4241c2. The clear
    // at 0x435eed and the store at 0x44b1a8 both write zero.
    if (c.s.field_803c40 == 1 && address - 0x8564f0u < 0x1000) return 0;
    // B15's (2188,780) reads 0x879bfc between the eight dwords
    // written at 0x44807b and the computer turn word at 0x879cb0.
    if (address >= 0x8783b0 && address < 0x879cb0) return 0;
    // B4's kept order at (2188,1676) reads 0x879f7c. The next
    // globals after the turn word at 0x879cb0 start at 0x87a310.
    if (address >= 0x879cb2 && address < 0x87a310) return 0;
    // B4's (2188,2700) reaches 0x87a37c. The eight dwords at
    // 0x44806c end at 0x87a350. The reset at 0x40f729 starts at 0x87a3a0.
    if (address >= 0x87a350 && address < 0x87a3a0) return 0;
    // 0x40f73c stops at 0x87a3f0. No writer between here and 0x87aa30.
    if (address >= 0x87a3f0 && address < 0x87aa30) return 0;
    // Single-player never populates the 0x9c-byte peer records
    // traversed at 0x4491ea and 0x449bf4. G7 reaches these in a kept order.
    if (c.s.field_803c40 == 1 && address >= 0x8754a0 && address < 0x877ba0) return 0;
    // 0x435f05 clears the 8 x 256 command words. Their only store
    // (0x44b1ba) writes zero. B3 reads team 3's entry 38 at 0x859d7c.
    if (c.s.field_803c40 == 1 && address - 0x859730u < 0x1000) return 0;
    // 0x446450 resets the first dword of eight work areas. The
    // allocator at 0x447030 has no callers in this build. G3's
    // (3468,2700) reads a zero-initialized byte inside area two.
    if (address >= 0x87ac90 && address < 0x901490) {
        const auto offset = address - 0x87ac90u;
        const auto byte = offset % 0x10d00;
        return byte < 4 ? std::uint8_t(c.step.active_87ac90[offset / 0x10d00] >> (8 * byte)) : 0;
    }
    constexpr unsigned game_text_base = 0x85ef60;
    if (address - game_text_base < 80 * c.text.rows.size()) {
        const auto offset = address - game_text_base;
        return std::uint8_t(c.text.rows[offset / 80][offset % 80]);
    }
    if (address - 0x8392f0u < 2 * c.screen.field_8392f0.size())
        return std::uint8_t(c.screen.field_8392f0[(address - 0x8392f0u) / 2] >> (8 * (address & 1)));
    throw std::runtime_error(site);
}

// 0x424460 FindGoodDest(unit, x, y) (frame-based): from the cell (x >> 5,
// y >> 5), step away from the unit (the direction 0x4b5ed0 of the sign
// pair, its unit step from 0x4b9e48/0x4b9e68) to the first open cell
// without a unit mark; after 30 steps the cell reached is taken unchecked.
// Leaving the map returns the start. The result is (y << 16) | x, x
// sign-extended.
std::uint32_t find_good_dest(MissionStart& s, const ObjectWorld& world, std::int16_t unit, std::int16_t x, std::int16_t y) {
    auto cx = std::int16_t(x >> 5), cy = std::int16_t(y >> 5);
    const auto start = (std::uint32_t(std::int32_t(cy)) << 16) | std::uint32_t(std::int32_t(cx));
    // 0x46409f passes the exit index of the building scan for a
    // blocked group order. With 798 as the last building this is
    // 799, so 0x424497 and 0x42449d read the message ring at
    // 0x7d4158 and 0x7d415c, not the position of the group leader.
    auto position = [&](unsigned offset) {
        if (std::size_t(unit) < world.units.size()) return world.units[unit].i32(offset);
        const auto address = 0x67fe10u + std::uint32_t(std::int32_t(unit)) * 0x6d0u + offset;
        const auto& messages = s.commands.field_79fdf0;
        const auto index = address - 0x79fdf0u;
        if (index <= messages.bytes.size() - 4) return messages.i32(index);
        throw std::runtime_error("Unit outside 0x67fe10 at 0x424497");
    };
    auto sign = [](std::int16_t v) { return std::int16_t(v < 0 ? -1 : v > 0 ? 1 : 0); };
    const auto sx = sign(std::int16_t(std::int16_t(position(0x18) >> 21) - cx));
    const auto sy = sign(std::int16_t(std::int16_t(position(0x1c) >> 21) - cy));
    const auto index = (sy + 1) * 3 + sx + 1;
    const auto direction = world.tables.direction_4b5ed0.i16(2 * unsigned(index));
    if (direction == -1) return start;
    if (direction < 0 || direction >= 8) throw std::runtime_error("Direction outside 0x4b9e48 at 0x424509");
    const auto step_x = std::int16_t(sign(std::int16_t(std::clamp(world.tables.steps_4b9e48.i32(4 * unsigned(direction)), -1, 1))));
    const auto step_y = std::int16_t(sign(std::int16_t(std::clamp(world.tables.steps_4b9e48.i32(0x20 + 4 * unsigned(direction)), -1, 1))));
    for (std::int16_t k = 0;;) {
        const auto cell = std::int32_t(cx) * 128 + cy;
        if (cell < 0 || std::size_t(cell) >= s.grid_8352f0.size()) throw std::runtime_error("Cell outside 0x8352f0 at 0x42455d");
        if (s.grid_8352f0[std::size_t(cell)] == 1 && !world.mission.grids.coordinate_types[std::size_t(cell)]) break;
        cx = std::int16_t(cx + step_x);
        k = std::int16_t(k + 1);
        cy = std::int16_t(cy + step_y);
        if (k == 30) break;
        if (cx < 0 || cy < 0 || cx >= 0x80 || cy >= 0x80) return start;
    }
    return (std::uint32_t(std::int32_t(cy)) << 16) | std::uint32_t(std::int32_t(cx));
}

// Word 0x67fee6 names a row of 0x6e75c0 (12020 bytes); the order frees it.
void release_unit_slot(MissionStart& s, Unit& u, const char* where) {
    const auto k = u.i16(0xd6);
    if (k == -1) return;
    u.set16(0xd6, 0xffff);
    if (k < 0 || std::size_t(k) >= s.rows_6e75c0.size()) throw std::runtime_error(where);
    s.rows_6e75c0[std::size_t(k)].set16(0, 0xffff);
}

namespace {
Unit& row(ObjectWorld& world, int index) {
    if (index < 0 || std::size_t(index) >= world.units.size())
        throw std::runtime_error("Unit outside 0x67fe10 in ground update 0x454d20");
    return world.units[std::size_t(index)];
}

bool sends_for(const MissionStart& s, std::int16_t team) {
    return team == std::int16_t(s.field_668ccc) || (team > std::int16_t(s.field_803c40) && s.field_4aee00 == 1);
}
}

void set_unit_state(StepContext& c, std::int16_t id, std::int16_t state) {
    const auto& world = c.world;
    auto& u = row(c.world, id);
    const auto team = u.i16(0);
    if (!team || team == 99 || !u.i16(0xc) || u.i16(0x6e) == state) return;
    if ((state == 5 || state == 8) && !world.tables.units.at(u.u16(2)).i16(0x1c)) return;
    if (c.s.reset.field_71667c != 1) {
        u.set16(0x6e, std::uint16_t(state));
        return;
    }
    if (!sends_for(c.s, team)) return;
    auto& o = c.step.command_773410;
    o.bytes.fill(0);
    o.set16(0, std::uint16_t(state));
    o.set16(2, std::uint16_t(id));
    c.step.field_9e2d80 = 0x26;
    push_command(c.s.commands, o, 13, "Command ring entry outside 0x671a20 at 0x42440b");
}

namespace {
std::int16_t pixels(const Unit& a, const Unit& b) {
    return distance(a.i16(0x1a), a.i16(0x1e), b.i16(0x1a), b.i16(0x1e));
}

// 0x4546f7..0x4548df. Enemy proximity doubles the fade-out rate.
void conceal(StepContext& c, Unit& u, int x, int y) {
    if (!u.i16(0x652)) {
        u.set16(0x654, 0);
        return;
    }
    bool enemy = false;
    for (int i = std::max(0, x - 2); i <= std::min(127, x + 2) && !enemy; ++i) {
        for (int j = std::max(0, y - 2); j <= std::min(127, y + 2); ++j) {
            const int slot = c.world.mission.grids.coordinate_types[std::size_t(i * 128 + j)];
            if (slot && row(c.world, slot - 1).i16(0) != u.i16(0)) {
                enemy = true;
                break;
            }
        }
    }
    const auto tick = c.s.field_6df0f8;
    const bool fading = enemy || u.i16(0x62) == 3;
    if (fading ? u.i16(0x654) == 127 : !u.i16(0x654) && !(u.u32(0x688) & 8))
        c.world.audio.positional_effect(57, std::int16_t(c.s.field_7168ce), std::int16_t(c.s.field_71693e),
                                        std::int16_t(x), std::int16_t(y));
    if (!fading) {
        u.set16(0x654, std::uint16_t(u.u16(0x654) + tick));
        if (u.i16(0x654) > 127) u.set16(0x654, 127);
        if (u.u32(0x688) & 8) u.set16(0x654, 0);
    } else {
        u.set16(0x654, std::uint16_t(u.u16(0x654) - tick * (1 + int(enemy))));
        if (u.i16(0x654) < 0) u.set16(0x654, 0);
    }
    if (u.i16(0x14) / 3 * 65536 >= u.i32(0x10))
        u.set16(0x654, std::uint16_t(20 + (c.world.field_6df3b0 & 15)));
}

} // namespace

// 0x454690. A nonempty centre cell prevents all eight neighbour tests.
void ground_contact(StepContext& c, std::int16_t id) {
    auto& w = c.world;
    auto& u = row(w, id);
    u.set16(0x8c, 0);
    const int x = u.i32(0x18) >> 21, y = u.i32(0x1c) >> 21;
    conceal(c, u, x, y);
    if (!w.tables.units.at(u.u16(2)).i16(0x1c)) return;
    const auto cell = std::size_t(x * 128 + y);
    if (u.u32(0x2c) || u.u32(0x30)) {
        const auto& grid = w.mission.grids.coordinate_types;
        auto crush = [&](int slot, bool check) {
            if (!slot) return;
            auto& v = row(w, slot - 1);
            if (v.i16(0) != u.i16(0) && !w.tables.units.at(v.u16(2)).i16(0x1c) && (!check || pixels(u, v) <= 30))
                v.set32(0x10, 0xffff0000);
        };
        if (grid.at(cell)) crush(grid[cell], false);
        else for (int i = std::max(0, x - 1); i <= std::min(127, x + 1); ++i)
            for (int j = std::max(0, y - 1); j <= std::min(127, y + 1); ++j)
                crush(grid[std::size_t(i * 128 + j)], true);
    }
    auto& map = w.layers.t;
    const auto tile = map.at(2 * cell) + 256 * map.at(2 * cell + 1);
    if (tile == 0x3e5 || tile == 0x3e6) {
        w.create(4, 1, std::int16_t(32 * x + 16), std::int16_t(32 * y + 16));
        apply_damage(c, -1, id, std::uint32_t(w.tables.units[9].i16(0xa) - 10) << 16);
        constexpr std::uint16_t debris[]{0xbbc, 0xbd0, 0xbe4, 0xbf8, 0xbe3, 0xbf7, 0xbf4, 0xbbc};
        auto value = debris[(x + id) & 7];
        map[2 * cell] = std::uint8_t(value);
        map[2 * cell + 1] = std::uint8_t(value >> 8);
        // 0x454b50 reuses SI and DI after both were shifted left
        // by five. The positional sound receives the tile's pixel origin.
        w.audio.positional_effect(3, std::int16_t(c.s.field_7168ce), std::int16_t(c.s.field_71693e),
                                  std::int16_t(32 * x), std::int16_t(32 * y));
    }
}

namespace {
void clear_reservations(MissionStep& step, std::int16_t id) {
    for (auto& cell : step.field_9014a0)
        if (std::int16_t(cell) == id) cell = 0xffff;
}

struct Destination {
    std::int16_t x, y;
};

// 0x454d40..0x454f8d. Building, unit, then explicit pixel coordinates.
Destination destination(StepContext& c, Unit& u, std::int16_t id) {
    Destination d{u.i16(0x40), u.i16(0x42)};
    auto clear = [&](unsigned offset) {
        u.set16(0x62, 0);
        u.set16(offset, 0xffff);
        clear_reservations(c.step, id);
    };
    if (u.i16(0x46) != -1) {
        d = {-1, -1};
        const auto target = u.u16(0x46);
        if (target >= c.world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x454d73");
        const auto& b = c.world.buildings[target];
        if (!b.i32(0) || !b.i32(8)) clear(0x46);
        else if (u.i16(2) == 1) {
            d.x = std::int16_t(b.u16(0x18) * 32);
            d.y = std::int16_t((b.u16(0x1c) + 2) * 32);
        } else {
            const auto offset = 2 * (id & 3);
            d.x = std::int16_t(b.u16(0x18) * 32 + b.u16(0x20) * 16 + offset);
            d.y = std::int16_t(b.u16(0x1c) * 32 + b.u16(0x24) * 16 + offset - 6);
        }
    }
    if (u.i16(0x48) != -1) {
        d = {-1, -1};
        const auto& v = row(c.world, u.i16(0x48));
        if (!v.i16(0) || !v.i16(0xc)) clear(0x48);
        else {
            d.x = std::int16_t((v.i16(0x1a) & -32) + 16);
            d.y = std::int16_t((v.i16(0x1e) & -32) + 16);
        }
    }
    if (u.i16(2) != 1 && u.i16(0x40) != -1) d = {u.i16(0x40), u.i16(0x42)};
    if (d.x < 0 || d.y < 0 || d.x > 4096 || d.y > 4096 || (u.i16(0x48) == id && u.i16(0x46) == -1) ||
        (std::abs(d.x - u.i16(0x1a)) < 8 && std::abs(d.y - u.i16(0x1e)) < 8)) d = {-1, -1};
    if (d.x == -1 && u.i16(0x62)) u.set16(0x64, 7);
    return d;
}

// 0x454c20. Divide before scaling the increments by four.
bool clear_line(const MissionStart& s, std::uint32_t x, std::uint32_t y, const Unit& v) {
    const auto dx = std::int32_t(v.u32(0x18) - x), dy = std::int32_t(v.u32(0x1c) - y);
    const auto steps = std::max(std::abs(std::int64_t(dx)), std::abs(std::int64_t(dy))) >> 16;
    if (!steps) return true;
    const auto sx = std::uint32_t(dx / steps) << 2, sy = std::uint32_t(dy / steps) << 2;
    for (int i = 0; i < (steps >> 2); ++i) {
        x += sx;
        y += sy;
        if (s.grid_8352f0.at(std::size_t((std::int32_t(x) >> 21) * 128 + (std::int32_t(y) >> 21))) != 1)
            return false;
    }
    return true;
}

// 0x455506..0x455a2b. Normal units take the first match, only the
// 0x800/+0x6a2 case continues to look for a closer target.
void seek_target(StepContext& c, Unit& u, std::int16_t id) {
    auto& w = c.world;
    auto& s = c.s;
    const auto type = u.i16(2), team = u.i16(0), players = std::int16_t(s.field_803c40);
    if (!w.tables.units.at(u.u16(2)).i16(0x16) || !type || type == 1 || type == 42) return;
    if (players != 1 && !sends_for(s, team)) return;
    if ((team > players || !u.i16(0x62)) && u.i16(0xa0) != -1) {
        const auto& v = row(w, u.i16(0xa0));
        if (v.i16(0) && v.i16(0) != team && pixels(v, u) <= 400) {
            set_unit_state(c, id, 1);
            order_vehicle(c, id, 2, -1, u.i16(0xa0), -1, -1);
            return;
        }
    }
    if ((w.field_6df3b0 & 7) != unsigned(id & 7)) return;
    const bool closest = (u.u32(0x688) & 0x800) && u.i16(0x6a2) > 8;
    int best = 0x752f;
    std::int16_t target = -1;
    for (int j = 0; j <= std::int16_t(s.field_6e5b38); ++j) {
        if (j == id) continue;
        const auto& v = row(w, j);
        const auto owner = v.i16(0);
        const bool special = (v.u32(0x688) & 0x800) != 0;
        if (!owner || !v.i16(0xc) || (!special && owner == team) || owner == 99 || v.i16(0x6cc) ||
            (owner >= 90 && owner - team == 90) || (team >= 90 && team - owner == 90) || !v.i16(2)) continue;
        if (team <= players && !special &&
            !w.mission.grids.grid_66da10.at(std::size_t((v.i32(0x18) >> 21) * 128 + (v.i32(0x1c) >> 21)))) continue;
        if ((v.i16(0x654) > 120 || (v.u32(0x688) & 4)) && !s.reset.counters_40f5f6[2][team & 7]) continue;
        const int d = pixels(v, u);
        if (closest) {
            if (d < best) {
                target = std::int16_t(j);
                best = d;
            }
        } else if ((d < 640 && d <= best && (u.i16(0x6e) == 2 || u.i16(0x92) >= d)) ||
                   (team > players && (team >= 90 ? d < 480 && d <= best : d < u.i16(0x92) + 64))) {
            target = std::int16_t(j);
            break;
        }
    }
    if (target == -1) return;
    if (u.u32(0x688) & 0x800) {
        order_vehicle(c, id, 2, -1, target, -1, -1);
        set_unit_state(c, id, 8);
        return;
    }
    if (u.u32(0x688) & 8) return;
    if (w.mission.terrain == 3 && team != std::int16_t(s.field_668ccc)) {
        const auto& v = row(w, target);
        const auto x = u.u32(0x18), y = u.u32(0x1c);
        const unsigned open = unsigned(clear_line(s, x + 0x200000, y, v)) +
            unsigned(clear_line(s, x - 0x200000, y, v)) +
            unsigned(clear_line(s, x, y + 0x200000, v)) +
            unsigned(clear_line(s, x, y - 0x200000, v));
        if (open != 4) return;
    }
    set_unit_state(c, id, 1);
    order_vehicle(c, id, 2, -1, target, -1, -1);
}

// 0x4551b4. A group leader assigns each follower the next usable
// destination. An exhausted search leaves the cursor unchanged.
void form_group(StepContext& c, Unit& u, std::int16_t id) {
    auto& w = c.world;
    set_unit_state(c, id, 1);
    const int x = u.i32(0x18) >> 21, y = u.i32(0x1c) >> 21;
    unsigned origin = 0;
    for (int j = 0; j < std::int16_t(c.s.team_rows.field_6dd208); ++j) {
        const auto other = std::int16_t(c.s.selection(j));
        if (other == id || other == -1) continue;
        const auto& v = row(w, other);
        if (!v.i16(0) || !v.i16(0xc)) continue;
        for (unsigned k = origin; k < 40; ++k) {
            const int tx = x + w.tables.destination_x.i16(2 * k);
            const int ty = y + w.tables.destination_y.i16(2 * k);
            const auto index = std::size_t(tx * 128 + ty);
            const auto slot = w.mission.grids.coordinate_types.at(index);
            if (c.s.grid_8352f0.at(index) != 1 || (slot && slot != other + 1)) continue;
            order_vehicle(c, other, 1, -1, -1, std::int16_t(tx * 32 + 16), std::int16_t(ty * 32 + 16));
            origin = k + 1;
            break;
        }
        set_unit_state(c, other, 4);
    }
}

// 0x4553e0. +0x50 is a 16.16 facing, +0x54 a whole direction.
void idle_turn(StepContext& c, Unit& u, std::int16_t id) {
    const auto dt = std::int16_t(c.s.field_6df0f8);
    if (u.i16(0x52) != u.i32(0x54)) {
        c.step.field_6dd174 = dt > 0 ? std::uint16_t(dt) : 0;
        for (int tick = 0; tick < dt; ++tick) {
            const int d = int((u.u16(0x52) - u.u32(0x54) + 32) & 63) * 4 - 128;
            const auto next = d < 0 ? u.u32(0x50) + 0x8000 : d > 0 ? u.u32(0x50) - 0x8000 : u.u32(0x54) << 16;
            u.set32(0x50, next & 0x3ff000);
        }
    } else {
        u.set16(0xaa, std::uint16_t(u.u16(0xaa) + dt));
        if (u.i16(2) == 19) u.set16(0xaa, 0);
        if (u.i16(0xaa) >= 130 + 4 * (id & 15)) {
            u.set16(0xaa, 0);
            u.set32(0x54, std::uint32_t((u.i16(0x36) + (u.i16(0xa8) ? -8 : 8)) & 63));
            u.set16(0xa8, !u.i16(0xa8));
        }
    }
}

void idle(StepContext& c, Unit& u, std::int16_t id) {
    auto& s = c.s;
    const auto state = u.i16(0x6e);
    if (state != 3 && state != 1 && !((state == 8 || state == 5) && u.i16(0) > std::int16_t(s.field_803c40)))
        set_unit_state(c, id, 1);
    u.set16(0x70, 0);
    u.set32(0x2c, 0);
    u.set32(0x30, 0);
    u.set16(0x8c, 1);
    if (u.i16(0x64)) {
        u.set16(0x64, 0);
        if (s.field_4aee00 == 1 && u.i16(0x82) == -1)
            order_vehicle(c, id, 666, u.i16(2), u.i16(0x62), u.i16(0x1a), u.i16(0x1e));
        clear_reservations(c.step, id);
    }
    if (u.i16(0x6e) == 3 && std::int16_t(s.team_rows.field_6df160[0]) == id) return form_group(c, u, id);
    u.set16(0xd4, 0);
    release_unit_slot(s, u, "Row outside 0x6e75c0 at 0x455379");
    if (u.i16(0x82) != -1) {
        u.set16(0x62, u.u16(0x82));
        u.set16(0x48, u.u16(0x8a));
        u.set16(0x46, u.u16(0x88));
        u.set16(0x40, u.u16(0x84));
        u.set16(0x42, u.u16(0x86));
        u.set16(0x82, 0xffff);
        return;
    }
    idle_turn(c, u, id);
    seek_target(c, u, id);
}

// 0x429c70 with differences taken as signed words.
} // namespace
int cell_direction(const GameTables& tables, const Unit& u, int x, int y) {
    const auto sign = [](std::int16_t d) { return (d > 0) - (d < 0); };
    const auto dx = sign(std::int16_t(x - u.i16(0x1a)));
    const auto dy = sign(std::int16_t(y - u.i16(0x1e)));
    return tables.direction_4b5ed0.i16(2 * ((dy + 1) * 3 + dx + 1));
}

void face_cell(const GameTables& tables, Unit& u, int x, int y, bool turn) {
    const int dir = cell_direction(tables, u, x * 32 + 16, y * 32 + 16);
    u.set16(0x44, dir == -1 ? 0xffff : std::uint16_t(dir * 8));
    if (turn && dir != -1) u.set32(0x54, std::uint32_t(dir * 8));
}


namespace {
std::int16_t target_distance(const StepContext& c, const Unit& u, Destination target) {
    auto result = distance(u.i16(0x1a), u.i16(0x1e), target.x, target.y);
    if (u.i16(0x46) != -1) {
        const auto& b = c.world.buildings[u.u16(0x46)];
        result = std::int16_t(result - std::int32_t(b.u32(0x20) + b.u32(0x24)) / 4);
    }
    return result;
}

void stop_motion(Unit& u) {
    u.set16(0x70, 0);
    u.set32(0x2c, 0);
    u.set32(0x30, 0);
}

// 0x455a2c, 0x455c53. Move and attack orders share the path reset,
// except that an in-range attack can keep its existing search slot.
void begin_motion(StepContext& c, Unit& u, std::int16_t id, Destination target) {
    const bool attack = u.i16(0x62) == 2;
    if (attack) {
        if (u.u32(0x688) & 8) u.set16(0x92, 100);
        const auto enemy = u.i16(0x48);
        if (enemy != -1) {
            if (u.u32(0x688) & 0x100) {
                apply_damage(c, -1, enemy, 0x1f40000);
                u.set32(0x688, u.u32(0x688) & ~0x100u);
            }
            if (row(c.world, enemy).i16(0x654) > 120 && !c.s.reset.counters_40f5f6[2][u.u16(0) & 7])
                u.set16(0x64, 7);
        }
    } else {
        stop_motion(u);
        if ((distance(u.i16(0x1a), u.i16(0x1e), target.x, target.y) & 0xffe0) == 0) {
            u.set16(0x62, 0);
            return;
        }
    }
    if (u.i16(0x64) == 7) {
        if (c.s.field_4aee00 == 1) order_vehicle(c, id, 666, u.i16(2), 0, u.i16(0x1a), u.i16(0x1e));
        u.set16(0x62, 0);
        return;
    }
    const auto x = u.i32(0x18) >> 21, y = u.i32(0x1c) >> 21;
    u.set16(0x640, 0);
    u.set16(0x5e8, x);
    u.set16(0x5ea, y);
    u.set16(0x63e, 0);
    u.set16(0x642, 0);
    face_cell(c.world.tables, u, x, y, false);
    for (unsigned k = 0; k < 20; ++k) u.set16(0x5ee + 2 * k, 0xffff);
    u.set16(0xe2, x);
    u.set16(0xe4, y);
    u.set16(0xde, target.x >> 5);
    u.set16(0xe0, target.y >> 5);
    u.set16(0x6a, x);
    u.set16(0x6c, y);
    u.set32(0x74, u.u32(0x10));
    if (attack) {
        stop_motion(u);
        if (u.i16(0x92) >= target_distance(c, u, target)) {
            if (!u.i16(0x98)) u.set16(0x98, u.u16(0x1a) & 15);
            u.set16(0x62, 3);
            return;
        }
    }
    u.set16(0xd0, 0);
    u.set16(0xd4, 0);
    u.set16(0x90, 1);
    release_unit_slot(c.s, u, "Row outside 0x6e75c0 at 0x455c2a");
    u.set16(0x64, u.u16(0x62));
    u.set16(0x62, 5);
}

// 0x45670a. Search phases are stored at the beginning of the path
// record, unit +0xd4. Successful searches supply the first two cells.
void plan_motion(StepContext& c, Unit& u, std::int16_t id, Destination target) {
    stop_motion(u);
    u.set16(0x8c, 1);
    if (u.i16(0x64) == 7) {
        u.set16(0x62, 0);
        return;
    }
    if (u.i16(0x90) == 1) u.set16(0x90, 0);
    const auto x = u.i32(0x18) >> 21, y = u.i32(0x1c) >> 21;
    const auto at = [&](unsigned off) { return x == u.i16(off) && y == u.i16(off + 2); };
    if (u.i16(0xd4) > 0) {
        const bool move = u.i16(0x64) == 1, attack = u.i16(0x64) == 2;
        if (!u.i16(0xd0)) {
            if (move && at(0xde)) {
                u.set16(0x62, 0);
                return;
            }
            if (attack && u.i16(0x92) >= target_distance(c, u, target)) {
                u.set16(0x62, 3);
                return;
            }
        } else if ((move || attack) && at(0xde)) {
            u.set16(0xd0, 0);
            u.set16(0xd4, 0);
            release_unit_slot(c.s, u, "Row outside 0x6e75c0 at 0x4568d3");
            u.set16(0x62, 5);
        }
    }
    const auto phase = u.i16(0xd4);
    if (!phase) {
        u.set16(0x5e6, 0);
        u.set16(0xd8, 1);
        u.set16(0xd4, 1);
        u.set16(0xda, x);
        u.set16(0xdc, y);
        u.set16(0xde, target.x >> 5);
        u.set16(0xe0, target.y >> 5);
        u.set16(0x5bc, 0);
        u.set16(0xd0, 0);
        return search_path(c, id);
    }
    if (phase == 2 || (phase >= 666 && phase <= 669)) {
        if (phase == 2 || ((c.world.field_6df3b0 ^ id) & 1) == 0) search_path(c, id);
        if (u.i32(0x648) > 1200) {
            u.set16(0x62, 0);
            u.set16(0xd4, 0);
            if (u.i16(0xd6) == -1) throw std::runtime_error("Search row -1 at 0x456b53");
            release_unit_slot(c.s, u, "Row outside 0x6e75c0 at 0x456b53");
        }
        return;
    }
    if (phase == 3) {
        auto waypoint = [&](unsigned k) {
            u.set16(0xe2, u.u16(0xfa + 2 * k));
            u.set16(0xe4, u.u16(0x352 + 2 * k));
            u.set16(0xf6, u.u16(0x5b8 + 2 * k));
            u.set16(0xf8, k);
        };
        waypoint(0);
        u.set16(0x5bc, 0);
        if (at(0xe2)) {
            waypoint(1);
            if (u.i16(0x5aa) < 1) {
                u.set16(0x62, 0);
                return;
            }
        }
        face_cell(c.world.tables, u, u.i16(0xe2), u.i16(0xe4), true);
        u.set16(0x62, 6);
        return;
    }
    release_unit_slot(c.s, u, "Row outside 0x6e75c0 at 0x45695c");
    u.set16(0xd4, 1);
    u.set16(0xda, x);
    u.set16(0xdc, y);
    u.set16(0xd0, u.u16(0xd0) + 1);
    if (u.i32(0x648) >= 1200) {
        u.set16(0x62, 0);
        return;
    }
    if (u.i16(0xd0) <= 4) {
        u.set16(0xde, target.x >> 5);
        u.set16(0xe0, target.y >> 5);
        const auto found = find_good_dest(c.s, c.world, id, target.x, target.y);
        u.set16(0xde, std::uint16_t(found));
        u.set16(0xe0, std::uint16_t(found >> 16));
    }
    u.set16(0x62, 5);
    if (u.i16(0x64) != 7 && u.i16(0xd0) <= 4) return search_path(c, id);
    u.set16(0x8e, 1);
    u.set16(0x62, 0);
}

// 0x456c8f. The priest pays ten hit points after healing the target.
void heal(StepContext& c, Unit& u, std::int16_t id) {
    const auto target = u.i16(0x48);
    if (u.i16(2) == 17 && target != -1 && target != id) {
        auto& v = row(c.world, target);
        if (v.i16(0) && v.i16(12)) {
            if (u.u16(0) == c.s.field_668ccc || c.s.field_4aee00 == 1) apply_damage(c, -1, target, 0xffb00000);
            u.set16(0x48, 0xffff);
            apply_damage(c, -1, id, 0xa0000);
        }
    }
    u.set16(0x62, 0);
}

// 0x455f6b. Order 3 checks concealment before releasing the path
// reservation. It fires before deciding whether to pursue the target.
void attack(StepContext& c, Unit& u, std::int16_t id, Destination target) {
    auto& s = c.s;
    const auto team = u.u16(0) & 7;
    if (u.i16(0x48) != -1) {
        const auto& v = row(c.world, u.i16(0x48));
        if (v.i16(0x654) > 120 && !s.reset.counters_40f5f6[2][team]) u.set16(0x64, 7);
        if (u.i16(0x6a2) < 8 && (u.u32(0x688) & 0x800)) u.set16(0x64, 7);
    }
    const int x = u.i32(0x18) >> 21, y = u.i32(0x1c) >> 21;
    if (u.u32(0x688) & 8) {
        c.world.create(29, u.i16(0), u.i16(0x1a), u.i16(0x1e));
        u.set32(0x688, u.u32(0x688) & ~8u);
        u.set16(0x92, c.world.tables.units.at(u.u16(2)).u16(0x14));
        u.set16(0x62, 0);
        detonation_report(c, team);
        if (s.reset.counters_40f5f6[10][team] != 3) return;
        auto& g = c.step.globals;
        const auto enemy = std::int16_t(g.field_90aad0[team]);
        if (std::int16_t(s.field_773440.at(enemy)) - 6 <= x && x <= std::int16_t(s.field_77b460.at(enemy)) + 6 &&
            std::int16_t(s.field_77b470.at(enemy)) - 6 <= y && y <= std::int16_t(s.field_77b480.at(enemy)) + 6)
            g.field_9dbbd0[team] = 0;
        for (int i = 0; i <= std::int16_t(s.field_83a402); ++i) {
            const auto& b = c.world.buildings[i];
            if (b.i32(0) && b.i32(8) && b.i32(0) == enemy && distance(x, y, b.i16(0x18), b.i16(0x1c)) < 7) {
                g.field_9dbbd0[team] = 0;
                break;
            }
        }
        return;
    }
    u.set16(0xe2, x);
    u.set16(0xe4, y);
    u.set16(0xde, target.x >> 5);
    u.set16(0xe0, target.y >> 5);
    u.set16(0x90, 1);
    stop_motion(u);
    u.set16(0x8c, 1);
    u.set16(0xd4, 0);
    release_unit_slot(s, u, "Row outside 0x6e75c0 at 0x456226");
    if (u.i16(0x48) != -1) {
        const auto& v = row(c.world, u.i16(0x48));
        if (!v.i16(0) || !v.i16(12) || v.i32(0x10) < 0) u.set16(0x64, 7);
    }
    if (u.i16(0x46) != -1) {
        const auto& b = c.world.buildings[u.u16(0x46)];
        if (!b.i32(0) || !b.i32(8)) u.set16(0x64, 7);
    }
    if (u.i16(0x64) == 7 || target.x == -1 || target.y == -1) {
        u.set16(0x62, 0);
        if (s.field_4aee00 == 1) order_vehicle(c, id, 666, u.i16(2), 0, u.i16(0x1a), u.i16(0x1e));
        return;
    }
    fire_weapon(c, id, target.x, target.y);
    const int limit = u.i16(0x92) + (u.i16(0x92) >> 1);
    const int dist = target_distance(c, u, target);
    if (u.i16(0x6e) == 9 && u.i32(0x74) / 2 >= u.i32(0x10)) {
        if (dist > limit) {
            order_vehicle(c, id, 1, -1, -1, u.i16(0x6a), u.i16(0x6c));
            set_unit_state(c, id, 6);
            return;
        }
        u.set16(0x70, 1);
        u.set16(0x62, 1);
        u.set16(0x640, 0);
        u.set16(0x5e8, x);
        u.set16(0x5ea, y);
        u.set16(0x90, 0);
        face_cell(c.world.tables, u, x, y, false);
        const auto resume = u.u16(0x64);
        retreat(c, id);
        u.set16(0x70, 0);
        u.set16(0x40, 0xffff);
        u.set16(0x42, 0xffff);
        u.set16(0x64, resume);
        u.set16(0x62, 3);
        return;
    }
    if (dist < limit) return;
    if (u.i16(0x6e) == 1 || (dist > 2 * limit && u.i16(0x6e) != 8)) {
        u.set16(0x64, 7);
        return;
    }
    stop_motion(u);
    u.set16(0xd0, 0);
    u.set16(0xd4, 0);
    release_unit_slot(s, u, "Row outside 0x6e75c0 at 0x456674");
    if (s.field_4aee00 == 1)
        order_vehicle(c, id, 2, u.i16(0x46), u.i16(0x48), u.i16(0x40), u.i16(0x42));
}

void ground_orders(StepContext& c, Unit& u, std::int16_t id) {
    ground_contact(c, id);
    const auto dest = destination(c, u, id);
    auto& s = c.s;
    u.set16(0x68, 0);
    if (u.i16(0) <= std::int16_t(s.field_803c40)) {
        const unsigned t = u.u16(0) & 7;
        const int limit = 2 * distance(std::int16_t(s.field_773440[t]), std::int16_t(s.field_77b470[t]),
                                       std::int16_t(s.field_77b460[t]), std::int16_t(s.field_77b480[t]));
        if (distance(std::int16_t(u.i32(0x18) >> 21), std::int16_t(u.i32(0x1c) >> 21),
                     std::int16_t(s.team_rows.field_716640[t]), std::int16_t(s.team_rows.field_716660[t])) <= limit)
            u.set16(0x68, 1);
    }
    // 0x456d34, indexed by the order word.
    switch (u.i16(0x62)) {
    case 0: return idle(c, u, id);
    case 1: case 2: return begin_motion(c, u, id, dest);
    case 3: return attack(c, u, id, dest);
    case 5: return plan_motion(c, u, id, dest);
    case 6: return move_ground(c, id);
    case 8: return heal(c, u, id);
    default:
        u.set16(0xd4, 0);
        release_unit_slot(s, u, "Row outside 0x6e75c0 at 0x45507c");
        if (s.field_4aee00 == 1) order_vehicle(c, id, 666, u.i16(2), 0, u.i16(0x1a), u.i16(0x1e));
    }
}

// 0x456ec8. The death animation backs out the most recent displacement.
void dying(StepContext& c, Unit& u) {
    auto& s = c.s;
    const auto type = u.i16(2);
    u.set32(0x18, u.u32(0x18) - u.u32(0x2c));
    u.set32(0x1c, u.u32(0x1c) - u.u32(0x30));
    u.set16(0x62, 0);
    if (u.i16(0x656) < 900) {
        u.set16(0x656, 900);
        const unsigned sound = type == 19 ? 53 : ((u.i16(0x65a) + (u.i32(0x18) >> 22)) & 3) == 2 ? 32 : 31;
        c.world.audio.positional_effect(sound, std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e),
                                        std::int16_t(u.i32(0x18) >> 21), std::int16_t(u.i32(0x1c) >> 21));
        if (type != 19 && u.i32(0x10) < -0x20000 && type != 20) {
            u.set16(0x656, 915);
            u.set32(0x10, 0xfffffc37);
            if (u.i16(0x65c) == 1) {
                const auto& rule = c.world.tables.units.at(u.u16(2));
                c.world.create(37, 1, std::int16_t(rule.i16(6) / 2 + u.i16(0x65e) + 32 * s.field_7168ce),
                               std::int16_t(rule.i16(8) / 2 + u.i16(0x660) + 32 * s.field_71693e));
            }
        }
    }
    if (u.i32(0x10) != -969) u.set32(0x10, 256);
    u.set16(0x65a, std::uint16_t(u.u16(0x65a) + s.field_6df0f8));
    if (u.i16(0x65a) < 4) return;
    u.set16(0x65a, std::uint16_t(u.u16(0x65a) - 4));
    u.set16(0x656, std::uint16_t(u.u16(0x656) + 1));
    const std::uint16_t limit = type == 19 ? (u.i16(4) == 1 ? 919 : 917) : 915;
    if (u.i16(0x656) > limit) {
        u.set16(0x656, limit);
        u.set32(0x10, 0xfffffc37);
    }
}

void animate_troop(StepContext& c, Unit& u) {
    u.set32(0x34, std::uint32_t(u.u16(0x44)) << 16);
    if (u.i32(0x10) <= 256 && u.i32(0x10) != -969) return dying(c, u);
    const auto type = u.i16(2);
    if (!u.u32(0x2c) && !u.u32(0x30)) {
        const auto order = u.i16(0x62);
        if (order == 5 || order == 6) return;
        if (!u.i16(0x670)) {
            u.set16(0x656, type == 20 && (order == 2 || order == 3) ? 0xffff : 99);
            u.set16(0x65a, 0);
            return;
        }
        u.set32(0x34, u.u32(0x54) << 16);
        u.set32(0x50, u.u32(0x54) << 16);
        u.set16(0x656, 0xffff);
        u.set16(0x670, std::uint16_t(u.u16(0x670) + 1));
        if (u.i16(0x670) > (type == 13 || type == 16 ? 15 : 3)) u.set16(0x670, 0);
        if (type == 16 && u.i16(0x670) > 0) u.set16(0x98, 0);
        return;
    }
    u.set32(0x50, u.u32(0x54) << 16);
    if (type == 20) u.set32(0x34, u.u32(0x54) << 16);
    if (u.i16(0x656) < 0 || u.i16(0x656) == 99) u.set16(0x656, 0);
    const int ticks = type == 20 ? 8 : type == 19 && !u.i16(4) ? 3 : type == 19 && u.i16(4) == 1 ? 5 : 6;
    u.set16(0x65a, std::uint16_t(u.u16(0x65a) + c.s.field_6df0f8));
    if (u.i16(0x65a) < ticks) return;
    u.set16(0x65a, std::uint16_t(u.u16(0x65a) - ticks));
    u.set16(0x656, std::uint16_t(u.u16(0x656) + 1));
    if (u.i16(0x656) > (type == 19 && u.i16(4) != 1 ? 15 : 11)) u.set16(0x656, 0);
}
// 0x456d80. Animation depends on displacement during this call, even
// if the velocity fields were subsequently zeroed by an order change.
void animate_mech(StepContext& c, Unit& u, std::uint32_t x, std::uint32_t y) {
    const bool second = u.u16(4) == 1;
    if (x == u.u32(0x18) && y == u.u32(0x1c)) {
        if (u.i16(0x62) == 5 || u.i16(0x62) == 6) return;
        u.set16(0x656, second ? 5 : 17);
        u.set16(0x65a, 0);
        return;
    }
    const auto period = second ? 6 : 4;
    u.set16(0x65a, u.u16(0x65a) + c.s.field_6df0f8);
    if (u.i16(0x65a) < period) return;
    u.set16(0x65a, u.i16(0x65a) - period);
    u.set16(0x656, u.u16(0x656) + 1);
    if (u.i16(0x656) > (second ? 11 : 19)) u.set16(0x656, 0);
}

}

// 0x429d10. Each burst consumes its count before the two offsets.
void burst(StepContext& c, int x, int y) {
    if (c.settings.field_5474a0 == 1) return;
    auto& rng = c.cursors.effects;
    unsigned count = rng.mask(1) + 1;
    if (c.settings.field_5474a0 == 2) count >>= 1;
    for (unsigned i = 0; i < count; ++i) {
        const auto px = std::int16_t(x + int(rng.mask(7)) - 3);
        const auto py = std::int16_t(y + int(rng.mask(7)) - 3);
        c.world.create(c.s.reset.field_4af814 ? 30 : 12, 1, px, py);
    }
}

void update_ground_unit(StepContext& c, std::int16_t id) {
    auto& u = row(c.world, id);
    const auto callback = u.u32(0xc8);
    const auto x = u.u32(0x18), y = u.u32(0x1c);
    ground_orders(c, u, id);
    switch (callback) {
    case 0x456d80: case 0x457b10: case 0x457b20: case 0x457b30: case 0x457bb0:
        animate_mech(c, u, x, y);
        if (callback == 0x457b30) {
            if (u.u16(0x62) == 3 && u.i16(0x44) != u.i32(0x54)) u.set16(0x44, u.u16(0x54));
            u.set32(0x50, u.u32(0x54) << 16);
        }
        if (callback == 0x457b30 || (callback == 0x457bb0 && u.u16(4) == 1))
            u.set32(0x34, std::uint32_t(u.u16(0x44)) << 16);
        return;
    case 0x456e80: case 0x457530: case 0x457540: case 0x457550:
    case 0x457560: case 0x457610: case 0x457620:
        animate_troop(c, u);
        break;
    default: return;
    }
    if (callback != 0x457560 && callback != 0x457620) return;
    if (u.i16(0x656) >= 900 && u.i16(0x656) <= 907) {
        c.s.reset.field_4af814 = 1;
        burst(c, u.i16(0x1a), u.i16(0x1e));
        burst(c, u.i16(0x1a) - 8, u.i16(0x1e) - 8);
        burst(c, u.i16(0x1a) + 4, u.i16(0x1e) - 16);
        c.s.reset.field_4af814 = 0;
    }
    if (callback == 0x457620) {
        const auto& rule = c.world.tables.units[21]; // 0x4c0eaa
        u.set16(0x94, rule.u16(0x16));
        u.set16(0x96, rule.u16(0x1a));
        if (u.i16(0x62) == 3 && u.i16(0x48) != -1) {
            const auto type = row(c.world, u.i16(0x48)).u16(2);
            if (c.world.tables.units.at(type).u16(0x1c)) {
                u.set16(0x94, 38);
                u.set16(0x96, rule.u16(0x1a) * 3);
            }
        }
    }
}
}
