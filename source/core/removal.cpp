#include "unit_update.hpp"
#include "music_playback.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
namespace {
Unit& unit_at(ObjectWorld& world, int id) {
    if (unsigned(id) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x4210de");
    return world.units[id];
}

// 0x4211bc. Only the local selection and the first twelve groups clear
// the vacated word. The team and subgroup passes leave their tails intact.
void remove_selection(MissionStart& s, int id) {
    auto& r = s.team_rows;
    for (int j = 0; j < std::int16_t(r.field_6dd208); ++j) {
        if (s.selection(j) != id) continue;
        s.set_selection(j, s.selection(--r.field_6dd208));
        s.set_selection(r.field_6dd208, 0xffff);
        if (s.field_78bd70 == id && r.field_6dd208) s.field_78bd70 = r.field_6df160[0];
        break;
    }
    auto erase = [&](auto& rows, auto& counts, int group, bool clear) {
        auto& count = counts.at(group);
        const int start = 40 * group;
        for (int i = 0; i < std::int16_t(count); ++i) {
            if (rows.at(start + i) != id) continue;
            rows[start + i] = rows.at(start + --count);
            if (clear) rows[start + count] = 0xffff;
        }
    };
    for (int i = 0; i < 12; ++i) erase(r.field_66cdd0, r.field_67fde0, i, true);
    for (int i = 0; i < 8; ++i) {
        erase(r.field_77b4e0, r.field_6dd2c0, i, false);
        for (int j = 0; j < 12; ++j) erase(r.field_6dd2f0, r.field_6cc880, 12 * i + j, false);
    }
}
}

// 0x4678d0, paired with 0x467bd0. A node participates both in the
// full list (+0) and the list for its kind (+4). Preserve +4 on release.
void unlink_member(StepContext& c, int team, int building, int unit) {
    auto& s = c.s;
    if (team < 1 || team > std::int16_t(s.field_834f88)) return;
    auto& row = s.rows_5bbd40.at(team);
    auto node = [&](unsigned address) -> Record<100>& {
        const auto offset = address - 0x5bdbf0;
        if (offset % 100 || offset / 100 >= s.pool.size()) throw std::runtime_error("Pool link outside 0x5bdbf0 at 0x467932");
        return s.pool[offset / 100];
    };
    const bool structure = building != -1;
    const int id = structure ? building : unit;
    const int head = structure ? 12 : 16;
    unsigned previous = 0, same = 0, released = 0;
    for (unsigned address = row.u32(8), n = 0; int(n) < row.i16(4); ++n) {
        auto& entry = node(address);
        if (entry.bytes[0x36] == int(structure)) {
            if (entry.i16(0x10) == id) {
                if (previous) node(previous).set32(0, entry.u32(0));
                if (same) node(same).set32(4, entry.u32(4));
                if (row.u32(head) == address) row.set32(head, entry.u32(4));
                if (row.u32(8) == address) row.set32(8, entry.u32(0));
                entry.set32(0, s.head_665680);
                s.head_665680 = released = address;
                row.set16(4, row.u16(4) - 1);
                const int count = structure ? 0 : 2;
                row.set16(count, row.u16(count) - 1);
                break;
            }
            same = address;
        }
        previous = address;
        address = entry.u32(0);
    }
    if (!released) return;
    unsigned visited = 0;
    for (auto address = row.u32(16); address; address = node(address).u32(4)) {
        if (++visited > s.pool.size()) throw std::runtime_error("Cyclic pool links at 0x467b81");
        auto& entry = node(address);
        if (entry.bytes[0x38] != 4) continue;
        if (entry.u32(0x3c) != released && entry.i32(0x40) != node(released).i16(0x10)) continue;
        const auto ally = entry.i16(0x10);
        if (unit_at(c.world, ally).i16(0) <= std::int16_t(s.field_803c40)) continue;
        entry.bytes[0x38] = 2;
        entry.set32(0x3c, 0);
        entry.set32(0x5c, 0);
        order_vehicle(c, ally, 7, -1, -1, -1, -1);
    }
}

// 0x4210c0. Both deployment and destruction reach this routine.
void remove_unit(StepContext& c, std::int16_t id) {
    auto& s = c.s;
    auto& r = s.team_rows;
    auto& w = c.world;
    auto& u = unit_at(w, id);
    int team = u.i16(0);
    if (team != 99) {
        if (team >= 90) {
            team -= 90;
            u.set16(0, team);
        }
        auto decrease = [](std::uint16_t& v) {
            if (std::int16_t(--v) < 0) v = 0;
        };
        if (team) {
            decrease(r.field_804700.at(team));
            if (u.u16(2) <= 1) --r.field_672d60.at(team);
            decrease(r.field_6724b0.at(team * 80 + u.i16(2)));
        }
    }
    u.set16(0xc, 0);
    u.set16(0x65c, 0);
    release_unit_slot(s, u, "Search row outside 0x6e75c0 at 0x4211a8");
    if (team < 90) {
        remove_selection(s, id);
        if (u.i16(0x680)) {
            for (int i = 0; i <= std::int16_t(s.field_6e5b38); ++i) {
                auto& v = unit_at(w, i);
                if (v.i16(0) != team || !v.i16(0x684) || v.i16(0x682) != id) continue;
                v.set16(0x682, 0xffff);
                v.set16(0x680, 0);
                v.set16(0x684, 0);
            }
        }
    }
    unlink_member(c, team, -1, id);
    u.set16(0, 0);
    u.set16(0x680, 0);
    u.set16(0x682, 0xffff);
    u.set16(0x684, 0);
    const int x = u.i32(0x18) >> 21, y = u.i32(0x1c) >> 21;
    const int radius = (((w.tables.units.at(u.u16(2)).i16(6) >> 5) + 1) >> 1) + 2;
    for (int i = std::max(x - radius, 0); i <= std::min(x + radius, 127); ++i) {
        for (int j = std::max(y - radius, 0); j <= std::min(y + radius, 127); ++j) {
            auto& ground = w.mission.grids.coordinate_types[128 * i + j];
            auto& air = s.grid_83a4d0[128 * i + j];
            if (ground == id + 1) ground = 0;
            if (air == id + 1) air = 0;
        }
    }
    for (auto& reserved : c.step.field_9014a0)
        if (reserved == id) reserved = 0xffff;
    u.bytes.fill(0); // 0x421555 clears the preceding stores of -1 too
    s.field_6e5b38 = 178;
    u.set32(8, std::int16_t(s.field_803c48) + 10);
}

// 0x429fa0 compares the random index itself with adjacent tiles.
// 0x42d86c compares the resulting tile number instead.
void place_crater(StepContext& c, int x, int y, bool from_unit) {
    auto& w = c.world;
    auto& s = c.s;
    auto& tiles = w.layers.t;
    const int at = x * 128 + y;
    auto tile = [&](int cell) { return tiles.at(2 * cell) | (tiles.at(2 * cell + 1) << 8); };
    if (s.grid_8352f0.at(at) != 1 || (s.grid_8464f0.at(at) & 15) || tile(at) > 0x824) return;
    const int adjacent[]{std::min(x + 1, 127) * 128 + y, std::max(x - 1, 0) * 128 + y,
                         x * 128 + std::min(y + 1, 127), x * 128 + std::max(y - 1, 0)};
    for (auto cell : adjacent)
        if (s.grid_8352f0.at(cell) != 1) return;
    static constexpr int craters[]{0xbbc, 0xbd0, 0xbe4, 0xbf8, 0xbe3, 0xbf7, 0xbf4, 0xbbc};
    const unsigned pick = w.random.draw();
    for (int i = 0; i < 8; ++i) {
        const int choice = (pick + i) & 7;
        const auto value = craters[choice];
        bool duplicate = false;
        for (auto cell : adjacent)
            if (tile(cell) == (from_unit ? value : choice)) duplicate = true;
        if (duplicate) continue;
        tiles[at * 2] = std::uint8_t(value);
        tiles[at * 2 + 1] = std::uint8_t(value >> 8);
        w.mark_rectangle(x, y, 1, 1);
        break;
    }
}

namespace {
// 0x42d86c..0x42dbf2. Even slots can leave a crater. Odd slots and
// types 33..38 use a larger wreck with two optional neighbouring tiles.
void wreck(StepContext& c, int id, const Unit& u, int x, int y) {
    auto& w = c.world;
    auto& s = c.s;
    auto& tiles = w.layers.t;
    auto tile = [&](int cell) {
        if (unsigned(cell) >= 16384) throw std::runtime_error("Tile outside 0x773450 at 0x42da7e");
        return tiles[2 * cell] | (tiles[2 * cell + 1] << 8);
    };
    auto write = [&](int cell, int value) {
        tiles.at(cell * 2) = std::uint8_t(value);
        tiles.at(cell * 2 + 1) = std::uint8_t(value >> 8);
    };
    const auto large = u.i16(2) >= 33 && u.i16(2) <= 38;
    const auto at = x * 128 + y;
    if (!(id & 1) && !large) {
        place_crater(c, x, y, true);
        return;
    }
    auto image = w.random.draw() & 7;
    if (large && !image) image = 1;
    int base = 0x102f + image + 20 * (w.random.draw() & 1);
    const auto team = u.u16(0);
    // 0x42da42 indexes the owner before 0x4210c0 normalizes it.
    // For special teams 90..99 the word is inside 0x6df1b0.
    const auto side = team >= 90 && team <= 99 ? s.field_6df1b0.u16(2 * team - 0x70)
                                               : s.team_rows.field_6df140.at(team);
    if (side == 1 || u.i16(4) == 1) base += 40;
    for (int i = -1; i <= 1; ++i) {
        for (int j = -1; j <= 1; ++j) {
            int old = tile(at + 128 * i + j);
            if ((old >= 0xbb8 && old <= 0xbf8) || (old >= 0xd58 && old <= 0x1071)) return;
        }
    }
    auto part = [&](int cell, int frame) {
        write(cell, frame);
        s.grid_8464f0.at(cell) = (team & 7) << 4;
    };
    part(at, base);
    w.mark_rectangle(x, y, 1, 1);
    if (image > 2) return;
    for (int dx : {1, -1}) {
        const int dy = dx * int(w.random.draw() & 1);
        const int cell = at + dx * 128 + dy;
        if (s.grid_8352f0.at(cell) == 1) part(cell, base + (dx == 1 ? 4 : 3));
        w.mark_rectangle(x + dx, y + dy, 1, 1);
    }
}

// 0x42dc97..0x42dd48. The mode-two respawn passes pixel coordinates.
void replace_unit(StepContext& c, int team, int type) {
    auto& s = c.s;
    if (c.world.mode_83e4d0 != 2 || team > 6 || s.field_4aee00 != 1) return;
    const auto index = ((--s.reset.counters_40f5c0[6].at(team)) & 3) + (c.step.field_4b6528 & 1) + 1;
    c.step.field_4b6528 = 1 - (c.step.field_4b6528 & 1);
    int x = std::int32_t(s.profile.x.at(index)), y = std::int32_t(s.profile.y.at(index));
    for (;;) {
        for (int n = 0; n < 6; ++n) {
            const auto cell = x * 128 + y;
            if (s.grid_8352f0.at(cell) == 1 && !c.world.mission.grids.coordinate_types.at(cell)) {
                c.world.create_unit(s, type, team, std::int16_t(x * 32), std::int16_t(y * 32), 0,
                                    c.options.mode, c.text, &c);
                return;
            }
            x += 2;
            if (x >= 128) break;
        }
        x = std::int32_t(s.profile.x.at(index));
        ++y;
    }
}
}

// 0x42d420. In the sending phase only +0xc is cleared. The command
// receiver still needs the rest of the unit for effects and removal.
void destroy_unit(StepContext& c, std::int16_t id) {
    auto& w = c.world;
    auto& s = c.s;
    auto& u = unit_at(w, id);
    const auto team = u.i16(0), type = u.i16(2);
    if (!team) return;
    if (s.reset.field_71667c == 1) {
        if (team > std::int16_t(s.field_803c40) ? s.field_4aee00 != 1 : team != std::int16_t(s.field_668ccc)) {
            u.set16(0xc, 0);
            return;
        }
        if (u.i16(0xc) != 1) return;
        u.set16(0xc, 0);
        auto& order = c.step.command_773410;
        order.bytes.fill(0);
        order.set16(0, 0xffff);
        order.set16(2, id);
        c.step.field_9e2d80 = 0x26;
        push_command(s.commands, order, 11, "Command outside 0x671a20 at 0x42d51c");
        return;
    }
    const int x = u.i16(0x1a), y = u.i16(0x1e);
    const auto armor = w.tables.units.at(type).i16(0x1c);
    if (armor) {
        w.audio.positional_effect(3, std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e), x >> 5, y >> 5);
        w.audio.channel_sources.at(MissionEffects::channel(3)) = w.create(4, 1, x, y);
        burst(c, x, y);
        auto& random = c.cursors.effects;
        unsigned pieces = 3 + (id & 1) + random.mask(1) + (armor == 3);
        if (c.settings.field_5474a0 == 3) pieces *= 2;
        for (unsigned i = 0; i < pieces; ++i) {
            const auto dx = int(random.mask(15)) - 7;
            const auto dy = int(random.mask(15)) - 7;
            w.create((i & 3) == 3 ? 5 : 5 + (i & 3), 1, x + dx, y + dy);
        }
        wreck(c, id, u, x >> 5, y >> 5);
    }
    if (u.u32(0x688) & 8) {
        const auto made = w.create(29, 1, x, y);
        u.set32(0x688, u.u32(0x688) & ~8u);
        if (made != -1) w.slots.at(made).set32(0x88, 1);
    }
    auto& alerts = c.step.alerts;
    auto& level = team == std::int16_t(s.field_668ccc) ? alerts.field_773400 : alerts.field_719fb0[team & 7];
    level = std::int32_t(std::uint32_t(level) + 48);
    remove_unit(c, id);
    replace_unit(c, team, type);
}
}
