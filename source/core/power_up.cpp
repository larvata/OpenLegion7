#include "mission_step.hpp"
#include "music_playback.hpp"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace legion {
// 0x45dc3b and 0x444953. Both masks have the same fixed origin.
// 0x45dd37 copies the mask byte. The card writes 3 even on a fringe.
void reveal_reward(StepContext& c, int cx, int cy, bool card) {
    auto& w = c.world;
    auto& s = c.s;
    auto& g = w.mission.grids;
    const int scale = s.field_6cc850;
    for (int a = 0; a < 11 * scale; ++a) {
        for (int b = 0; b < 11 * scale; ++b) {
            const int tx = cx + a - 5, ty = cy + b - 5;
            if (tx <= 0 || ty <= 0 || tx >= 128 || ty >= 128) continue;
            const int cell = tx * 128 + ty, offset = (b / scale) * 11 + a / scale;
            g.grid_70e620[cell] = card ? 3 : 2;
            g.grid_668cf0[cell] = 2;
            const auto mask = w.tables.visibility_masks.bytes[9 * 121 + offset];
            if (!mask) continue;
            g.grid_66da10[cell] = card ? 3 : mask;
            auto& light = g.grid_672d80;
            if (!light[2*cell + 1] && light[2*cell] <= 254)
                light[2*cell] = std::uint8_t(std::min(254, light[2*cell] + (w.tables.sight_fade.bytes[offset] >> 3)));
            const auto packed = w.mission.inverse[cell];
            const int dest = int(packed & 0xfff) * 128 + std::int16_t(packed >> 16);
            s.grid_85a760.at(dest) = s.grid_6e0e80.at(dest);
        }
    }
}

namespace {
// 0x45de4c. The sound and notice use different player variables.
// The substitutions at 0x45de8b run before the 23-way jump at 0x45dfbd.
void collect(StepContext& c, int id, int kind, int x, int y) {
    auto& w = c.world;
    auto& s = c.s;
    auto& r = s.team_rows;
    auto& u = w.units[id];
    const int team = u.i16(0), bank = team & 7;
    const int ux = u.i16(26), uy = u.i16(30);
    if (s.field_668ccc == u.u16(0))
        w.audio.positional_effect(48, w.camera_x, w.camera_y, ux >> 5, uy >> 5);
    auto substitute = [&] {
        const int roll = ((ux >> 5) + id) & 3;
        return roll == 0 ? 15 : roll == 1 ? 5 : 9;
    };
    if (kind == 2 && (s.reset.counters_40f5c0[0][bank] == 1 || std::int16_t(s.field_803c40) <= 1))
        kind = substitute();
    if (!r.field_85e7d0[bank]) {
        if (kind == 0) kind = 14;
        if (kind == 7) kind = 12;
        if (kind == 6) kind = 20;
        // 0x45df13 repeats the comparison with 7 after changing 7 to 12.
    }
    if ((kind == 11 || kind == 1) && (u.u16(0x652) || (u.u32(0x688) & 4))) kind = substitute();
    if (kind == 9) {
        c.step.field_4b9d48 = (id + ux) & 3;
        if (c.step.field_4b9d48 > 1) kind = 20;
    }
    constexpr int message[]{64, 68, 69, 70, 71, 72, 65, 66, 67, 75, 76, 77, 78, 61, 63, 80, 60, 62, 74, 73, 59, 81, 82};
    if (unsigned(kind) >= std::size(message)) return;
    const bool local = u.u16(0) == s.field_75ba10;
    if (local && kind != 20) pickup_message(c, message[kind]);
    if (!local && kind == 12) pickup_message(c, 79);

    auto& grid = w.mission.grids;
    auto allies = [&](int radius, auto apply) {
        for (int i = 0; i <= std::int16_t(s.field_6e5b38); ++i) {
            auto& member = w.units[i];
            if (member.i16(0) != team || !member.u16(12)) continue;
            if (radius && (std::abs(x + 14 - member.i16(26)) > radius ||
                           std::abs(y + 14 - member.i16(30)) > radius)) continue;
            apply(member);
        }
    };
    auto strengthen = [](std::uint16_t& level) {
        level = std::min<int>(5, std::int16_t(level + 1));
    };
    switch (kind) {
    case 0: r.field_834a00[bank] += 20000; break;
    case 1: case 3: case 4: case 5: case 18: case 19: {
        auto enhance = [&](Unit& member) {
            if (kind == 1) {
                member.set16(0x652, 1);
                member.set16(0x654, 0);
                return;
            }
            int bit = kind == 3 ? 1 : kind == 4 ? 2 : kind == 5 ? 32 : kind == 18 ? 64 : 128;
            member.set32(0x688, member.u32(0x688) | bit);
            if (kind == 5) {
                // 0x45e373 uses the collecting unit's template for all recipients.
                const auto hp = w.tables.units.at(u.i16(2)).u16(10);
                member.set32(0x10, std::uint32_t(hp) << 18);
                member.set16(0x14, hp * 4);
                member.set16(0x696, 15000);
            }
            if (kind == 18) member.set16(0x698, 4400);
            if (kind == 19) member.set16(0x69a, 10000);
        };
        enhance(u);
        allies(192, enhance);
        break;
    }
    case 2:
        if (local) {
            for (int i = 0; i < 16384; ++i) {
                if (grid.grid_66da10[i] == 3) continue;
                grid.grid_66da10[i] = 1;
                auto& light = grid.grid_672d80;
                if (!light[2*i + 1] && light[2*i] < 255)
                    light[2*i] = 240 + (((i >> 7) + (i & 127)) & 7);
            }
            w.flag_6df3d4 = 1;
            s.field_83a3f2 = 1;
        }
        break;
    case 6: r.field_834a00[bank] += 10000; break;
    case 7: r.field_834a00[bank] += 15000; break;
    case 8: r.field_834a00[bank] += 5000; break;
    case 9:
        allies(0, [](Unit& m) { m.set32(0x10, std::uint32_t(m.u16(0x14)) << 16); });
        for (int j = 0; j <= std::int16_t(s.field_83a402); ++j) {
            auto& b = w.buildings[j];
            if (b.i32(0) == team && b.u32(8)) b.set32(0x54, b.u32(0x58) << 16);
        }
        break;
    case 10:
        allies(192, [](Unit& m) { m.set16(0x92, std::min<int>(900, std::int16_t(m.u16(0x92) + 100))); });
        break;
    case 11:
        allies(96, [](Unit& m) {
            m.set32(0x688, m.u32(0x688) | 4);
            m.set16(0x690, 12000);
        });
        break;
    case 12: u.set32(0x688, u.u32(0x688) | 8); break;
    case 13: case 17:
        allies(kind == 13 ? 192 : 0, [&](Unit& m) {
            static constexpr std::array threshold{0, 6, 20, 50}; // 0x4af81e
            for (int k = 0; k < (kind == 13 ? 1 : 2) && m.i16(0xae) < 3; ++k) {
                const int level = m.i16(0xae) + 1;
                m.set16(0xae, level);
                m.set16(0xb0, threshold.at(level));
            }
        });
        break;
    case 14: {
        constexpr int types[]{33, 34, 38, 21, 2, 21, 19, 21}; // 0x4b9d38
        int count = 0;
        for (int a = ux - 160; a < ux + 160 && count < 5; a += 32)
            for (int b = uy - 64; b < uy + 96 && count < 5; b += 32) {
                const int tx = a >> 5, ty = b >> 5;
                if (unsigned(tx) >= 128 || unsigned(ty) >= 128) continue;
                const int cell = tx * 128 + ty;
                if (s.grid_8352f0[cell] != 1 || grid.coordinate_types[cell]) continue;
                ++count;
                w.create_unit(s, types[(tx + ty) & 7], team, tx * 32, ty * 32, 0, c.options.mode, c.text, &c);
            }
        break;
    }
    case 15:
        u.set32(0x688, u.u32(0x688) | 16);
        u.set16(0x694, 15000);
        break;
    case 16: r.field_7533e0[bank] = 3000; break;
    case 20:
        for (int k = 0; k < 5; ++k) {
            auto& card = s.field_75ba20[bank * 8 + k];
            if (card != 0xffff) continue;
            card = w.mission.terrain == 3 ? 24 : w.deck.u16(2 * ((id + k + x) & 63));
            break;
        }
        if (local) pickup_message(c, message[kind]);
        break;
    case 21:
        strengthen(r.field_6dd2a0[bank]);
        strengthen(r.field_719f90[bank]);
        strengthen(r.field_6dd180[bank]);
        break;
    case 22:
        strengthen(r.field_8046d0[bank]);
        strengthen(r.field_66d8f0[bank]);
        break;
    }
}
} // namespace

// 0x45da70. Advance the phase mod 4, then step by three slots per test.
void update_power_up(StepContext& c, int slot, std::int16_t delta) {
    auto& w = c.world;
    auto& s = c.s;
    auto& o = w.slots.at(slot);
    o.set32(0x88, o.u32(0x88) - delta);
    if (o.i32(0x88) < 0) {
        --s.reset.field_4af8fc;
        w.release(slot);
        return;
    }
    o.set32(0x34, o.u32(0x34) + delta);
    if (o.i32(0x34) > 6) {
        o.set32(0x34, o.u32(0x34) - 6);
        o.set32(0x30, o.i32(0x30) >= 2 ? 0 : o.u32(0x30) + 1);
    }
    const int x = o.i16(18), y = o.i16(22), cell = (x >> 5)*128 + (y >> 5);
    const auto tile = s.grid_8352f0.at(cell);
    if (!tile || tile > 2) {
        w.release(slot);
        --s.reset.field_4af8fc;
        return;
    }
    if (w.mission.grids.grid_66da10[cell] & 1) o.set32(0x5c, 1);
    o.set32(0x38, (o.u32(0x38) + 1) & 3);
    if (std::int16_t(s.field_6e5b38) >= int(w.units.size()))
        throw std::runtime_error("Power-up unit scan outside 0x67fe10 at 0x45dbb6");
    for (int i = o.i32(0x38); i <= std::int16_t(s.field_6e5b38); i += 3) {
        const auto& u = w.units[i];
        if (!u.u16(0) || !u.u16(12) || u.u16(0x3a)) continue;
        const int dx = u.i16(26) - x, dy = u.i16(30) - y;
        if (!o.u32(0x5c) && u.u16(0) == s.field_75ba10 && std::abs(dx) < 224 && std::abs(dy) < 224) {
            o.set32(0x5c, 1);
            reveal_reward(c, x >> 5, y >> 5, false);
        }
        if (dx > 28 || dy > 28 || dx + u.i16(0x20) < -12 || dy + u.i16(0x22) < -12) continue;
        collect(c, i, o.i32(0x90), x, y);
        --s.reset.field_4af8fc;
        w.release(slot);
        return;
    }
}
}
