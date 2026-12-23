#include "mission_step.hpp"
#include "fixed.hpp"
#include "music_playback.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
// 0x45ad57 and 0x42b55c. A shot adds light to the firing building.
// A hit uses a three-frame countdown and a lower bound for the light.
void reveal_building(StepContext& c, const Building& b, bool impact) {
    auto& s = c.s;
    auto& m = c.world.mission;
    auto& g = m.grids;
    const auto& tables = c.world.tables;
    const int scale = std::int32_t(s.field_6cc850);
    const int mask = b.i32(4) == 6 ? 8 : 16;
    const int left = b.i32(0x18) + b.i32(0x20) / 2 - 5 * scale;
    const int top = b.i32(0x1c) + b.i32(0x24) / 2 - 5 * scale;
    for (int i = 0; i < 11 * scale; ++i) {
        for (int j = 0; j < 11 * scale; ++j) {
            const int x = left + i, y = top + j;
            if (x <= 0 || x >= 128 || y <= 0 || y >= 128) continue;
            const int cell = x * 128 + y;
            g.grid_668cf0[cell] = 2;
            g.grid_70e620[cell] = impact ? 3 : 2;
            const int at = (j / scale) * 11 + i / scale;
            if (!tables.visibility_masks.bytes.at(121 * mask + at)) continue;
            g.grid_66da10[cell] = 3;
            auto* bytes = &g.grid_672d80[2 * cell];
            if (impact) {
                if ((bytes[0] | bytes[1] << 8) <= 254) bytes[0] = 254;
            } else {
                const auto light = std::uint16_t((bytes[0] | bytes[1] << 8) + tables.sight_fade.bytes.at(at));
                bytes[0] = std::min<unsigned>(254, light);
                bytes[1] = 0;
            }
            const auto point = m.inverse[cell];
            const int dest = int(point & 4095) * 128 + std::int16_t(point >> 16);
            s.grid_85a760.at(dest) = s.grid_6e0e80.at(dest);
        }
    }
}

namespace {
// 0x45ab5f..0x45ad57 creates two projectiles. Only the first gets
// target coordinates, distance and the positional sound.
void volley(StepContext& c, int index, Building& b, const Unit& u, int x, int y) {
    auto& w = c.world;
    const auto& tables = w.tables;
    const auto& rule = tables.buildings.at(b.u32(4));
    b.set32(0x84, b.u32(0x84) + rule.i16(0x24) + c.cursors.main.mask(15));
    const auto type = std::int16_t(b.i32(4) == 10 && b.i32(0x10) == 1 ? 39 : rule.i16(0x20));
    const auto sound = tables.effects.at(type).i16(0x1c);
    auto spawn = [&] { return w.create(type, b.i16(0), std::int16_t(x), std::int16_t(y), std::int16_t(index), -1); };
    const int tx = u.i16(0x1a), ty = u.i16(0x1e);
    // Each Y is divided separately with truncation towards zero.
    const unsigned angle = tables.direction(std::int16_t(tx - x), std::int16_t(2 * (y / 2 - ty / 2))) >> 8;
    auto velocity = [&](auto& object, unsigned at) {
        object.set32(at + 0x18, angle);
        object.set32(at, tables.sine.u32(4 * angle) << 2);
        object.set32(at + 4, 0u - (tables.cosine.u32(4 * angle) << 2));
    };
    const auto first = spawn();
    if (first == -1) return;
    auto& shot = w.slots.at(first);
    velocity(shot, 0x40);
    shot.set32(0xb8, tx);
    shot.set32(0xbc, ty);
    shot.set32(0xc0, distance(std::int16_t(x), std::int16_t(y), std::int16_t(tx), std::int16_t(ty)));
    w.audio.positional_effect(sound, std::int16_t(c.s.field_7168ce), std::int16_t(c.s.field_71693e),
                              std::int16_t(shot.i32(0x10) >> 21), std::int16_t(shot.i32(0x14) >> 21));
    const auto second = spawn();
    // 0x45ad39 lacks the first shot's -1 guard.
    if (second == -1) velocity(w.field_71b230, 0);
    else velocity(w.slots.at(second), 0x40);
    if (!b.u32(0xd8) && u.u16(0) == c.s.field_668ccc && b.i32(0) != u.i16(0)) reveal_building(c, b, false);
}
}

// 0x45a520 action zero. The sprite is published before power, target
// selection or turning can change the current heading.
void update_emplacement(StepContext& c, std::int32_t index) {
    auto& w = c.world;
    auto& b = w.buildings[std::size_t(index)];
    const auto& s = c.s;
    const auto& r = s.team_rows;
    const auto& tables = w.tables;
    const auto type = b.i32(4), side = b.i32(0x10);
    const auto team = b.u32(0);
    const auto delta = std::int16_t(s.field_6df0f8);
    const auto px = b.u32(0x18) << 5, py = b.u32(0x1c) << 5;
    if (type == 10 && side == 0) {
        b.set32(0x3c, c.panels.gunanim);
        b.set32(0x44, (b.u32(0xc4) - 12) & 31);
        b.set32(0x48, px);
        b.set32(0x4c, py + 12);
    } else if (type == 10 && side == 1) {
        b.set32(0x3c, 0);
    } else if (type == 22) {
        b.set32(0x3c, side ? c.panels.cgun : c.panels.supertop);
        b.set32(0x44, (b.u32(0xc4) + 12) & 31);
        b.set32(0x48, px - (side ? 13 : 0));
        b.set32(0x4c, py + (side ? 8 : 0));
    }
    if (std::int16_t(r.field_763380.at(team)) > std::int16_t(r.field_6683d0.at(team))) return;
    const auto range = tables.buildings.at(type).i16(0x22);
    const auto x = std::int16_t(px + 32), y = std::int16_t(py + 32);
    auto unit = [&](unsigned id) -> const Unit& {
        if (id >= w.units.size()) throw std::runtime_error("Target outside unit table at 0x45a927");
        return w.units[id];
    };
    auto concealed = [&](const Unit& u) { return u.i16(0x654) > 120 && !s.reset.counters_40f5f6[2][team]; };
    auto measure = [&](const Unit& u) { return distance(x, y, u.i16(0x1a), u.i16(0x1e)); };
    if ((w.field_6df3b0 & 7) == unsigned(index & 7) && b.i32(0x8c) == -1) {
        int best = 30000;
        for (int i = 0; i <= std::int16_t(s.field_6e5b38); ++i) {
            const auto& u = unit(i);
            const int owner = u.i16(0);
            if (!owner || owner == b.i32(0) || owner == 99 || !u.i16(0xc) ||
                (owner >= 90 && owner - b.i32(0) == 90) || concealed(u)) continue;
            const int d = measure(u);
            if (d <= 34 || d > range || d > best) continue;
            b.set32(0x8c, i);
            best = d;
        }
    }
    auto turn = [&](unsigned difference, unsigned goal) {
        b.set32(0xd4, b.u32(0xd4) + delta);
        if (b.i32(0xd4) < 3) return;
        b.set32(0xd4, b.u32(0xd4) - 3);
        const int change = int((difference + 16) & 31) - 16;
        if (change) {
            b.set32(0xc4, b.u32(0xc4) + (change < 0 ? 1 : -1));
            w.mark_rectangle(b.i16(0x18), b.i16(0x1c), 2, 2);
        } else b.set32(0xc4, goal);
        b.set32(0xc4, b.u32(0xc4) & 31);
    };
    if (b.i32(0x8c) == -1) {
        if (b.u32(0xc4) != b.u32(0xc8)) {
            turn(b.u32(0xc4) - b.u32(0xc8), b.u32(0xc8));
        } else {
            b.set32(0xd0, b.u32(0xd0) + delta);
            if (b.i32(0xd0) < 130 + 4 * (index & 15)) return;
            b.set32(0xd0, 0);
            const auto angle = tables.direction(std::int16_t(px - 32 * r.field_716640[team]),
                                                std::int16_t(2 * (32 * r.field_716660[team] - py)));
            b.set32(0xc8, ((angle >> 11) + 16 + (b.i32(0xcc) ? 10 : -10)) & 31);
            b.set32(0xcc, !b.i32(0xcc));
        }
        return;
    }
    const auto& target = unit(b.u32(0x8c));
    if (!target.u16(0) || !target.u16(0xc) || target.i16(0) == b.i32(0) || concealed(target)) {
        b.set32(0x8c, 0xffffffff);
        return;
    }
    const int d = measure(target);
    if (d > range) {
        b.set32(0x8c, 0xffffffff);
        return;
    }
    const int angle = tables.direction(std::int16_t(target.i16(0x1a) - x),
                                       std::int16_t(2 * (y - target.i16(0x1e)))) >> 11;
    if (side == 1) b.set32(0xc4, angle);
    if (b.i32(0xc4) != angle) {
        // 0x45aa84 reloads distance from [esp+0x10] for this turn.
        turn(d, angle);
    } else if (b.i32(0x84) > 0) {
        b.set32(0x84, b.u32(0x84) - delta);
        if (std::int32_t(s.reset.counters_40f5f6[1][team]) > 0 && b.i32(0x84) > 8) b.set32(0x84, 8);
    } else volley(c, index, b, target, x, y);
}
}
