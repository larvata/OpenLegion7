#include "battle_cards.hpp"
#include "mission_step.hpp"
#include "music_playback.hpp"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace legion {
namespace {
// 0x441ec0. The target index names either a building or a unit. The
// report remembers its old owner, even when the card changes sides.
bool building_card(int card) {
    return card == 16 || card == 40 || card == 41 || card == 47 || card == 48;
}

struct Card {
    StepContext& c;
    MissionStart& s;
    ObjectWorld& w;
    int id, kind, team;
    int owner{}, x{}, y{};
    bool resisted{};

    Unit& unit(int i) const {
        if (unsigned(i) >= w.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x441f25");
        return w.units[i];
    }
    Building& building(int i) const {
        if (unsigned(i) >= w.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x4420dd");
        return w.buildings[i];
    }
    void locate() {
        if (building_card(kind)) {
            const auto& b = building(id);
            x = std::int32_t(b.u32(0x18) << 5) + std::int32_t(b.u32(0x20) << 5) / 2;
            y = std::int32_t(b.u32(0x1c) << 5) + std::int32_t(b.u32(0x24) << 5) / 2;
        } else {
            const auto& u = unit(id);
            x = u.i32(0x18) >> 16;
            y = u.i32(0x1c) >> 16;
        }
    }
    bool near(const Unit& u, int radius) const {
        return std::abs((u.i32(0x18) >> 16) - x) < radius && std::abs((u.i32(0x1c) >> 16) - y) < radius;
    }
    bool immune(const Unit& u) {
        if (!(u.u32(0x688) & 0x1000)) return false;
        resisted = true;
        return true;
    }
    void sound(unsigned sample, unsigned pan = 32) const {
        if (c.step.sound_4d85a0 && c.step.sound_4c4620 == 1)
            w.audio.play_handle(c.samples.at(sample), c.sounds.channels.at(sample), 64, 0xffffffff, std::uint8_t(pan));
    }
    void sounds() const {
        switch (kind) { // 0x444b8c via 0x444bc8
        case 2: sound(75); break;
        case 3: case 28: sound(73); break;
        case 4: case 10: case 50: case 51: sound(72); break;
        case 8: case 14: case 18: case 19: case 20: case 21: case 22:
        case 23: case 25: case 29: case 44: case 46: sound(71); break;
        case 16: sound(76); break;
        default: sound(58); sound(59, 160); break;
        }
    }

    // 0x444786. The box contracts from the whole radar for 30 ticks,
    // while sight starts five cells away even when 0x6cc850 is two.
    void reveal() {
        auto& p = c.step;
        const int cx = p.field_9d6338 = x >> 5;
        const int cy = p.field_9d6334 = y >> 5;
        p.field_90a9c8 = (std::max(0, cx - 1) << 16) / 30;
        p.field_9d6b5c = (std::max(0, cy - 1) << 16) / 30;
        p.field_90a9c4 = -((127 - std::min(127, cx + 1)) << 16) / 30;
        p.field_9d6b58 = -((127 - std::min(127, cy + 1)) << 16) / 30;
        p.field_909530 = p.field_994970 = 0;
        p.field_909534 = p.field_994974 = 127 << 16;
        s.field_9d6300 = 60;
        reveal_reward(c, cx, cy, true);
    }

    void resolve() {
        bool global = kind == 27 || kind == 49;
        if (global) {
            owner = team;
        } else {
            locate();
            if (building_card(kind)) owner = building(id).i32(0);
            else {
                auto& u = unit(id);
                owner = u.i16(0);
                if (owner >= 90) owner -= 90;
                if (owner == 9) owner = 1;
                if (u.i16(2) == 17) {
                    u.set16(0x676, u.u16(0x676) + 1);
                    if (u.u16(0) == s.field_668ccc) announce_card(c, 337, team, kind, owner);
                    sound(71);
                    return;
                }
            }
            if (!owner || owner > 6) return;
            if (kind == 52) { // 0x44213c derives a card without an RNG call
                kind = (owner + id + (x >> 4)) % 52;
                if (kind == 24) kind = 17;
                kind = substitute_card(kind, s.field_803c40);
                if (building_card(kind)) kind = 4;
            }
            effect();
            global = kind == 27 || kind == 49;
        }
        announce_card(c, team == owner ? 339 : 338, team, kind, owner);
        if (!global) {
            locate();
            const int slot = w.create(28, 1, x, y);
            if (slot != -1) {
                auto& o = w.slots.at(slot);
                o.set32(0x5c, kind + 500);
                o.set32(0xb0, x);
                o.set32(0xb4, y);
            }
            if (resisted) announce_card(c, 341, team, kind, owner);
        }
        sounds();
        if (!global) reveal();
    }
    void effect();
    void blast() {
        const int slot = w.create(11, 1, x, y);
        w.audio.positional_effect(3, std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e), x >> 5, y >> 5);
        w.audio.channel_sources.at(MissionEffects::channel(3)) = slot;
    }
};

// 0x444abc, in jump table order.
void Card::effect() {
    const auto last = [&] { return std::int16_t(s.field_6e5b38); };
    const auto active = [&](const Unit& u) { return u.u16(0) == unit(id).u16(0) && u.u16(12); };
    switch (kind) {
    case 0: {
        auto& u = unit(id);
        if (!(u.u32(0x688) & 0x40000)) {
            u.set32(0x688, u.u32(0x688) | 0x100);
            u.set16(0x69c, 0);
        }
        break;
    }
    case 1: case 30: case 31: {
        w.audio.request_order(27);
        const int level = kind == 1 ? 0 : kind - 29;
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (active(u) && !(u.u32(0x688) & 0x40000) && near(u, 256 + 32*level)) {
                u.set32(0x688, u.u32(0x688) | 0x400);
                u.set16(0x6a0, 2000 + level*1000);
            }
        }
        break;
    }
    case 2: case 7:
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!active(u) || immune(u) || !near(u, 256)) continue;
            if (kind == 2) {
                u.set32(0x688, u.u32(0x688) | 0x200);
                u.set16(0x69e, 3000);
            } else {
                u.set32(0x688, u.u32(0x688) | 0x800);
                u.set16(0x6a2, 3000);
                for (int off : {0x62, 0x64, 0x78, 0x82}) u.set16(off, 0);
            }
        }
        break;
    case 3: case 28: case 4: case 50:
        blast();
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!active(u) || immune(u) || !near(u, kind >= 28 ? 288 : 256)) continue;
            const bool vehicle = w.tables.units.at(u.i16(2)).u16(0x1c) != 0;
            const bool first = kind == 3 || kind == 28;
            const int offset = first ? 0 : (i & 31) - 15;
            w.create(4, 1, (u.i32(0x18) >> 16) + offset, (u.i32(0x1c) >> 16) + offset);
            auto hp = u.u32(0x10);
            if (first) hp = std::uint32_t(std::int32_t(hp) >> 1) - ((vehicle ? 30u : 60u) << (kind == 28 ? 17 : 16));
            else for (int j = 0; j < (kind == 50 ? 2 : 1); ++j) {
                if (vehicle) hp = std::uint32_t(std::int32_t(hp) / 2) - 0x640000;
                else hp -= 0xa0000;
            }
            u.set32(0x10, hp);
        }
        break;
    case 5: {
        auto& src = unit(id);
        if (immune(src)) break;
        src.set32(0x688, src.u32(0x688) & ~8u);
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!u.u16(0) || !u.u16(12) || (u.u32(0x688) & 0x1000)) continue;
            u.set32(0x688, src.u32(0x688) & ~8u);
            u.set16(0xae, src.u16(0xae));
            u.set16(0xb0, src.u16(0xb0));
            for (int j = 0; j < 64; j += 2) u.set16(0x68c + j, src.u16(0x68c + j));
            u.set16(0x92, w.tables.units.at(u.i16(2)).u16(0x14));
            u.set16(0x652, src.u16(0x652));
            u.set16(0x654, 0);
        }
        break;
    }
    case 6:
        if (!(unit(id).u32(0x688) & 0x40000)) {
            w.audio.request_order(27);
            s.reset.counters_40f5f6[1].at(unit(id).u16(0) & 7) += 1000;
        }
        break;
    case 8: { // 0x442949, capture. Compare against the original team throughout.
        const int old = unit(id).i16(0);
        auto& r = s.team_rows;
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (u.i16(0) != old || !u.u16(12) || immune(u) || !near(u, 96)) continue;
            unlink_member(c, old, -1, i);
            u.set16(0, team);
            auto reset = [&] {
                for (int off : {0x62, 0x64, 0x78, 0x82}) u.set16(off, 0);
                u.set16(0x6e, 1);
                u.set16(0x48, 0xffff);
            };
            reset();
            w.link_member(s, team, -1, i);
            reset();
            if (s.field_78bd70 == i) s.field_78bd70 = s.field_858514 = 0xffff;
            if (r.field_6df160[0] == i) r.field_6df160[0] = 0xffff;
            for (int j = 0; j < std::int16_t(r.field_6dd208); ++j) {
                if (s.selection(j) != i) continue;
                s.field_78bd70 = s.field_858514 = 0xffff;
                s.set_selection(j, 0xffff);
                r.field_6dd208 = 0;
            }
            for (int j = 0; j <= last(); ++j) {
                auto& other = unit(j);
                if (other.i16(0) != team || other.i16(0x48) != i) continue;
                other.set16(0x48, 0xffff);
                other.set16(0x62, 0);
            }
        }
        break;
    }
    case 9: // 0x442b16. All teams in the square, one exit search per unit.
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!u.u16(0) || !u.u16(12) || immune(u) || !near(u, 256)) continue;
            const int hq = std::int16_t(s.team_rows.field_716d70.at(owner));
            auto point = hq == -1 ? 0u : production_exit(c, building(hq), 18);
            for (int j = 0; !point && j <= std::int16_t(s.field_83a402); ++j) {
                auto& b = building(j);
                if (b.i32(0) == unit(id).i16(0) && b.u32(8) && j != hq) point = production_exit(c, b, 18);
            }
            if (!point) continue;
            auto occupied = [&]() -> std::uint8_t& {
                return w.mission.grids.coordinate_types.at((u.i32(0x18) >> 21) * 128 + (u.i32(0x1c) >> 21));
            };
            if (occupied() == i + 1) occupied() = 0;
            u.set32(0x18, point << 16);
            u.set32(0x1c, point & 0xffff0000);
            for (int off : {0x62, 0x64, 0x78, 0x82}) u.set16(off, 0);
            for (auto& cell : c.step.field_9014a0)
                if (cell == i) cell = 0xffff;
            if (!occupied()) occupied() = std::uint8_t(i + 1);
        }
        break;
    case 10: case 51:
        w.create(11, 1, x, y);
        w.audio.positional_effect(3, std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e), x >> 5, y >> 5);
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if ((unit(id).i16(0) - u.i16(0) != -90 && !active(u)) || !u.u16(12) || immune(u)) continue;
            u.set32(0x10, std::uint32_t(u.i32(0x10) >> 1) - (kind == 51 ? 0x3c0000 : 0x1e0000));
            w.create(4, 1, u.i32(0x18) >> 16, u.i32(0x1c) >> 16);
        }
        if (std::int16_t(s.field_803c40) > 1) {
            for (int j = 0; j <= std::int16_t(s.field_83a402); ++j) {
                auto& b = building(j);
                if (!b.u32(0) || !b.u32(8) || b.i32(4) != 6) continue;
                b.set32(0x54, b.u32(0x54) - 0x640000);
                if (!(j & 3)) w.create(4, 1, b.i16(0x18) * 32, b.i16(0x1c) * 32);
            }
        }
        break;
    case 11:
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!active(u) || immune(u) || !near(u, 256)) continue;
            u.set32(0x688, u.u32(0x688) & 0x4000);
            u.set16(0x92, w.tables.units.at(u.i16(2)).u16(0x14));
            u.set16(0x652, 0);
            u.set16(0x654, 0);
        }
        s.reset.counters_40f5f6[1].at(owner) = 0;
        break;
    case 12: { // Skill Steal clears bit 3 on the source after the first copy.
        auto& src = unit(id);
        if (immune(src)) break;
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!u.u16(0) || !u.u16(12) || (u.u32(0x688) & 0x40000) || u.i16(0) != team || !near(u, 256)) continue;
            u.set32(0x688, src.u32(0x688));
            for (int off : {0x92, 0x652, 0x654}) u.set16(off, src.u16(off));
            src.set32(0x688, src.u32(0x688) & ~8u);
            for (int j = 0; j < 64; j += 2) u.set16(0x68c + j, src.u16(0x68c + j));
            if (src.u32(0x688) & 0x20) {
                u.set32(0x10, 60 << 16);
                u.set16(0x14, 60);
            }
        }
        auto& timers = s.reset.counters_40f5f6[1];
        src.set32(0x688, 0);
        timers.at(team) = timers.at(owner);
        timers.at(owner) = 0;
        src.set16(0x92, w.tables.units.at(src.i16(2)).u16(0x14));
        src.set16(0x652, 0);
        src.set16(0x654, 0);
        break;
    }
    case 13: {
        if (immune(unit(id))) break;
        std::uint32_t total = 0, count = 0;
        auto collect = [&](int hp, int maximum) {
            if (hp == maximum) return;
            total += std::uint32_t(maximum) - hp;
            ++count;
        };
        for (int i = 0; i <= last(); ++i) {
            const auto& u = unit(i);
            if (u.i16(0) == team && u.u16(12)) collect(u.i32(0x10) >> 16, u.i16(0x14));
        }
        for (int i = 0; i <= std::int16_t(s.field_83a402); ++i) {
            const auto& b = building(i);
            if (b.i32(0) == team && b.u32(8)) collect(b.i32(0x54) >> 16, b.i32(0x58));
        }
        if (count) total /= count; // unsigned DIV at 0x443242
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (active(u) && !immune(u)) u.set32(0x10, u.u32(0x10) - (total << 16));
        }
        for (int i = 0; i <= std::int16_t(s.field_83a402); ++i) {
            auto& b = building(i);
            if (b.i32(0) != unit(id).i16(0) || !b.u32(8)) continue;
            b.set32(0x54, b.u32(0x54) - (total << 16));
            if (!b.u32(4) && b.i32(0x54) <= 0) b.set32(0x54, 10 << 16);
        }
        break;
    }
    case 14: {
        if (immune(unit(id))) break;
        std::uint32_t amount = 4 << 16; // ESI changes each time a unit is healed.
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!u.u16(0) || !u.u16(12) || immune(u)) continue;
            if (near(u, 320) && u.i16(0) == owner) u.set32(0x10, u.u32(0x10) - amount);
            if (u.i16(0) == team && !(u.u32(0x688) & 0x40000) && (u.i32(0x10) >> 16) != u.i16(0x14)) {
                const auto hp = std::uint32_t(u.u16(0x14)) << 16;
                amount = hp - u.u32(0x10);
                u.set32(0x10, hp);
            }
        }
        s.reset.counters_40f5f6[1].at(owner) = 0;
        break;
    }
    case 15: case 20:
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!active(u) || (u.u32(0x688) & 0x40000) || !near(u, 256)) continue;
            if (kind == 15) {
                u.set32(0x688, u.u32(0x688) | 0x2000);
                u.set16(0x6a6, 20000);
                u.set16(0x26, 0);
            } else {
                u.set32(0x688, u.u32(0x688) | 0x1000);
                u.set16(0x6a4, 9000);
            }
        }
        break;
    case 16: { // 0x44349b, restore the complete old row after removal.
        auto& b = building(id);
        if (!b.u32(4)) break;
        const auto before = b;
        remove_building(c, id);
        if (std::int16_t(s.field_83a402) < id) ++s.field_83a402;
        b = before;
        b.set32(0, team);
        w.link_member(s, team, id, -1);
        b.set32(8, 1);
        b.set32(0x68, 0);
        const int key = 80 * team + b.i32(4);
        if (++s.team_rows.field_834a80.at(key) == 1) {
            s.team_rows.field_852b20.at(key) = std::uint16_t(id);
            unlock_production(s, w.tables, team, b.i32(4));
        }
        auto& g = w.mission.grids;
        for (int a = 0; a < b.i32(0x20); ++a) {
            for (int j = 0; j < b.i32(0x24); ++j) {
                const int cell = (b.i32(0x18) + a) * 128 + b.i32(0x1c) + j;
                s.grid_8352f0.at(cell) = 3;
                g.grid_672d80[2*cell] = 255;
                g.grid_672d80[2*cell+1] = 0;
                g.grid_66da10[cell] = 3;
                s.grid_8464f0[cell] = std::uint8_t(team);
                const auto packed = w.mission.inverse[cell];
                s.grid_78bdd0.at(std::int16_t(packed >> 16) * 128 + (packed & 0xfff)) = std::uint8_t(team);
            }
        }
        w.mark_rectangle(b.i16(0x18), b.i16(0x1c), b.i16(0x20), b.i16(0x24));
        break;
    }
    case 17:
        if (!immune(unit(id)) && unit(id).u16(0) == s.field_668ccc) s.field_4af678 = 7200;
        break;
    case 18:
        if (!immune(unit(id)) && std::int16_t(s.field_668ccc) == owner) {
            auto& p = c.step;
            p.field_4afbb4 = 3600;
            p.field_9094b0 = std::int16_t(p.field_66cd60);
            p.field_66cd60 = 3;
            if (p.palette_66cd44.size() < 768) throw std::runtime_error("Palette block missing at 0x4437f3");
            for (auto& value : p.palette_66cd44.first(768)) value >>= 2;
            w.flag_6df3d4 = 1; // 0x494ac0 returns immediately.
            for (auto& value : p.palette_66cd44.first(768)) value = std::uint8_t(value << 2);
        }
        break;
    case 19:
        if (immune(unit(id))) break;
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!active(u) || !near(u, 256)) continue;
            u.set32(0x688, u.u32(0x688) | 0x8000);
            u.set16(0x6aa, 4000);
            u.set16(0x14, 1);
            u.set32(0x10, 1 << 16);
        }
        break;
    case 21: case 22: {
        // 0x44398b scans columns and 0x443aa1 scans rows. A failed
        // queue attempt still counts against the limit of seven or nine.
        static constexpr int types[][8]{{33,34,34,34,34,38,33,34}, {14,15,21,14,15,21,14,15}};
        const bool dark = kind == 22;
        int count = 0;
        for (int a = 0; a < (dark ? 5 : 10); ++a) {
            for (int j = 0; j < (dark ? 10 : 5); ++j) {
                if (count > (dark ? 8 : 6)) return;
                const int tx = ((x - 160) >> 5) + (dark ? j : a);
                const int ty = ((y - 64) >> 5) + (dark ? a : j);
                if (tx < 0 || ty < 0 || tx >= 128 || ty >= 128) continue;
                const int cell = tx * 128 + ty;
                if (s.grid_8352f0[cell] != 1 || w.mission.grids.coordinate_types[cell]) continue;
                const auto type = types[dark][(tx + ty + (dark ? count : 0)) & 7] | (dark ? 0x400 : 0x300);
                ++count;
                s.reset.field_71667c = 1;
                w.create_unit(s, type, unit(id).i16(0), tx * 32, ty * 32, 0, c.options.mode, c.text, &c);
                s.reset.field_71667c = 0;
            }
        }
        break;
    }
    case 23:
        if (!immune(unit(id))) {
            s.reset.field_90a264 = 240;
            c.step.field_4afbb4 = 5000;
            c.step.field_9094b0 = std::int16_t(c.step.field_66cd60);
            c.step.field_66cd60 = 4;
        }
        break;
    case 24: {
        auto& u = unit(id);
        u.set32(0x10, std::uint32_t(w.tables.units.at(u.i16(2)).i16(10)) << 18);
        break;
    }
    case 25: {
        auto& u = unit(id);
        if (!(u.u32(0x688) & 0x40000)) {
            u.set32(0x688, u.u32(0x688) | 0x1000);
            u.set16(0x6a4, 9000);
        }
        break;
    }
    case 26: {
        auto& u = unit(id);
        if (immune(u)) break;
        u.set32(0x688, u.u32(0x688) | 0x800);
        u.set16(0x6a2, 3000);
        for (int off : {0x62, 0x64, 0x78, 0x82}) u.set16(off, 0);
        break;
    }
    case 27: case 49: break; // Joker can reach the default in the jump table.
    case 29:
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!active(u) || immune(u) || !near(u, 256)) continue;
            u.set32(0x688, u.u32(0x688) | 0x40000);
            u.set16(0x6b0, 9000);
        }
        break;
    case 32: {
        if (immune(unit(id))) break;
        const int teams = std::int16_t(s.field_834f88);
        if (!teams) throw std::runtime_error("Division by zero at 0x443dcc");
        auto& cash = s.team_rows.field_834a00;
        std::uint32_t total = 0;
        for (int i = 1; i <= teams; ++i) total += cash.at(i);
        for (int i = 1; i <= teams; ++i) cash[i] = std::uint32_t(std::int32_t(total) / teams);
        break;
    }
    case 33: case 34: case 35: case 36: {
        const int level = std::max(0, kind - 34);
        for (int i = 0; i <= last(); ++i) {
            auto& u = unit(i);
            if (!active(u) || (u.u32(0x688) & 0x40000) || !near(u, 256 + 32 * level)) continue;
            if (kind == 33) {
                u.set32(0x688, u.u32(0x688) | 0x20000);
                u.set16(0x6ae, 0);
            } else {
                u.set16(0x652, 1);
                u.set32(0x688, u.u32(0x688) | 0x10000);
                u.set16(0x6ac, level == 0 ? 5000 : level == 1 ? 8000 : 12000);
            }
        }
        break;
    }
    case 37:
        if (!(unit(id).u32(0x688) & 0x40000)) s.reset.counters_40f5f6[2].at(team) += 3000;
        break;
    case 38: case 39: {
        if (immune(unit(id))) break;
        auto& cash = s.team_rows.field_834a00;
        const int divisor = kind == 38 ? 4 : 2;
        cash.at(team) += std::int32_t(cash.at(owner)) / divisor;
        // 0x444004/0x44407b reads the source again even if both teams are the same.
        cash.at(owner) -= std::int32_t(cash.at(owner)) / divisor;
        break;
    }
    case 40:
        building(id).set32(0x54, 0xffc00000);
        break;
    case 41: case 47: case 48:
        building(id).set32(0xdc, 2000 | ((kind == 41 ? 1 : kind - 45) << 16));
        break;
    case 42: case 45:
        if (!(unit(id).u32(0x688) & 0x40000) && owner >= 1 && owner <= std::int16_t(s.field_834f88)) {
            auto& timers = s.reset.counters_40f5f6;
            timers[5].at(team) = 3500;
            if (kind == 45) timers[7].at(team) = 1;
            timers[6].at(team) = owner;
        }
        break;
    case 43: case 44:
        if (kind == 43 && immune(unit(id))) break;
        for (int i = kind == 43 ? owner : 0; i <= (kind == 43 ? owner : 7); ++i) {
            for (int j = 0; j < 5; ++j) {
                const int card = w.deck.i16(w.field_4afad8 * 2);
                s.field_75ba20.at(i * 8 + j) = std::uint16_t(substitute_card(card, s.field_803c40));
                if (++w.field_4afad8 >= 64) w.field_4afad8 = 0;
            }
        }
        break;
    case 46:
        if (!immune(unit(id))) s.reset.counters_40f5f6[4].at(unit(id).u16(0) & 7) = 2000;
        break;
    default: throw std::runtime_error("Card pointer outside 0x4afae0 at 0x4443a5");
    }
}
} // namespace

void apply_card(StepContext& c, int target, int card, int team) {
    Card{c, c.s, c.world, target, card, team}.resolve();
}
}
