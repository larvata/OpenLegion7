#include "unit_update.hpp"
#include "fixed.hpp"
#include "music_playback.hpp"
#include <algorithm>
#include <stdexcept>
namespace legion {
// 0x42fac0 and 0x42fda0 advance the projectile while emitting its
// sorted draw commands. The streak is longer than a single movement.
void draw_projectile(StepContext& c, std::int16_t id, DrawQueue& queue) {
    auto& w = c.world;
    auto& o = w.slots.at(id);
    const int life = w.tables.effects.at(o.u32(4)).i16(8);
    const bool glow = o.u32(0xa0) == 0x42fda0;
    if (o.i32(0x88) == life) {
        o.set32(0x50, o.u32(0x10));
        o.set32(0x54, o.u32(0x14));
        o.set32(0x5c, c.cursors.effects.mask(1));
        o.set32(0x3c, 7 + c.cursors.effects.mask(15));
        o.set32(0x88, o.u32(0x88) - 1);
        o.set32(0x64, 0);
    }
    int flip = glow ? w.random.draw() & 1 : 0;
    for (int step = 0; step < std::int16_t(c.s.field_6df0f8); ++step) {
        o.set32(0x88, o.u32(0x88) - 1);
        const int length = glow ? std::clamp(std::int32_t(life - o.u32(0x88)) / 5, 5, 14) : 32;
        const auto angle = o.u32(0x58);
        const auto dx = w.tables.sine.u32(4 * angle), dy = 0u - w.tables.cosine.u32(4 * angle);
        o.set32(0x40, dx);
        o.set32(0x44, dy);
        const int sx = std::clamp(std::int32_t(dx), -1, 1), sy = std::clamp(std::int32_t(dy), -1, 1);
        auto px = o.u32(0x10), py = o.u32(0x14);
        for (int k = 0; k < length; ++k, px += dx, py += dy) {
            int x = (std::int32_t(px) >> 16) - w.camera_x * 32;
            int y = (std::int32_t(py) >> 16) - w.camera_y * 32;
            if (x >= 1 && y >= 1 && x < w.width * 32 - 1 && y < w.height * 32 - 1) {
                queue.pixel(x, y, 5);
                queue.pixel(x + sy, y - sx, 9);
                queue.pixel(x - sy, y + sx, 9);
            }
            if (glow && k == length / 2) {
                queue.glow(x, y, 4 - flip, 4 + flip, 7);
                flip = w.random.draw() & 1;
            }
        }
        o.set32(0x10, o.u32(0x10) + dx * 8);
        o.set32(0x14, o.u32(0x14) + dy * 8);
        check_impact(c, id);
        if (!o.u32(0)) return;
        if (o.i32(0x88) < 0) return w.release(id);
    }
}

namespace {
std::int32_t multiply(std::int32_t a, std::int32_t b) {
    return std::int32_t((std::int64_t(a) * b) >> 16);
}

int weapon_row(int kind) {
    // 0x42bcc0 and the selector bytes at 0x42bcfc.
    switch (kind) {
    case 2: return 1;
    case 15: return 2;
    case 20: return 3;
    case 31: return 4;
    case 33: return 5;
    case 34: return 6;
    case 35: return 7;
    case 38: return 8;
    case 39: return 9;
    case 40: return 10;
    case 41: return 11;
    case 42: return 12;
    case 43: return 13;
    default: return 0;
    }
}

int center(const Building& b, unsigned axis) {
    return std::int32_t((b.u32(axis) << 5) + (b.u32(axis + 8) << 4));
}

struct Impact {
    StepContext& c;
    ObjectWorld& w;
    Object& o;
    std::int16_t id, x, y;
    int kind, weapon, shooter, tower;
    int target{-1}, building{-1}, tx{-1}, ty{-1}, sound{-1};
    std::uint32_t scale{65536};

    Unit& unit(int n) {
        if (unsigned(n) >= w.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x42a36c");
        return w.units[n];
    }
    Building& structure(int n) {
        if (unsigned(n) >= w.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x42a2a1");
        return w.buildings[n];
    }

    bool aim() {
        int limit = -1, dist = 0, team = 0;
        if (tower != -1) {
            auto& b = structure(tower);
            limit = std::max(0, w.tables.buildings.at(b.u32(4)).i16(0x22) - 300) / 3;
            dist = distance(center(b, 0x18), center(b, 0x1c), x, y);
            team = b.i16(0);
            target = b.i16(0x8c);
        }
        if (shooter != -1) {
            auto& u = unit(shooter);
            limit = std::max(0, u.i16(0x92) - 300) / 4;
            dist = distance(u.i16(0x1a), u.i16(0x1e), x, y);
            if (tower == -1) team = u.i16(0);
            target = u.i16(0x48);
            building = u.i16(0x46);
            tx = u.i16(0x40);
            ty = u.i16(0x42);
            if (dist > u.i16(0x92) + 48) {
                target = building = -1;
                tx = x;
                ty = y;
            }
            if (kind == 42) {
                target = building = -1;
                tx = ty = 6400;
            }
        }
        if (kind != 18 && kind != 2 && kind != 42 && w.mission.terrain != 3 && limit != -1 && limit > dist)
            return false;
        if (building != -1 && (!structure(building).i32(8) || structure(building).i32(0x54) < 0)) return false;
        if (target != -1 && (!unit(target).u16(0xc) || unit(target).i32(0x10) < 0)) return false;
        if (team >= 1 && team <= 6) {
            const auto& r = c.s.team_rows;
            int level = 0;
            if (weapon == 0) level = std::int16_t(r.field_6dd180[team]);
            if (weapon == 1 || weapon == 9) level = std::int16_t(r.field_6dd2a0[team]);
            if (weapon == 2 || weapon == 3 || weapon == 5) level = std::int16_t(r.field_719f90[team]);
            scale = std::uint32_t(level + 2) << 15;
        }
        if (shooter != -1) {
            const auto& u = unit(shooter);
            scale += 12288 * u.i16(0xae);
            if (u.u32(0x688) & 128) scale *= 2;
            if (u.u32(0x688) & 1024) scale *= 2;
        }
        return true;
    }

    // 0x4308f0 inspects just the two supplied targets.
    unsigned hit(std::int16_t px, std::int16_t py) {
        unsigned packed = 0;
        if (std::int16_t(c.s.field_83a402) >= 0 && building != -1) {
            const auto& b = structure(building);
            const int inset = b.i32(0x20) > 1 && b.i32(0x24) > 1 ? 13 : 0;
            auto inside = [&](unsigned axis, int p) {
                int start = std::int16_t((b.u32(axis) << 5) + inset);
                return p >= start && p <= start + std::int16_t((b.u32(axis + 8) << 5) - 2 * inset);
            };
            if (b.i32(0) && b.i32(8) && inside(0x18, px) && inside(0x1c, py)) packed = building + 1;
        }
        if (std::int16_t(c.s.field_6e5b38) >= 0 && target != -1) {
            const auto& u = unit(target);
            int r = w.tables.units.at(u.u16(2)).i16(6) / 3;
            if (u.i16(0) && u.i16(0xc) && std::abs(std::int16_t(u.i16(0x1a) - px)) <= r &&
                std::abs(std::int16_t(u.i16(0x1e) - py)) <= r) packed |= unsigned(target + 1) << 16;
        }
        return packed;
    }

    int animation(bool tile = false) {
        int slot = w.create(tile ? 4 : 3, 1, x, y);
        if (slot != -1 && !tile) {
            // 0x42a927, 0x42b418 and 0x42b9fc reload the shot kind.
            // A repeated tick of type 41 can reuse its own freed slot.
            const auto current = o.i32(4);
            w.slots.at(slot).set32(0x3c, current == 34 ? 1 : current == 35 ? 2 : current == 2 ? 3 : current == 42 ? 999 : 0);
        }
        return slot;
    }

    void play(int slot) {
        if (sound == -1) return;
        w.audio.positional_effect(sound, std::int16_t(c.s.field_7168ce), std::int16_t(c.s.field_71693e), x >> 5, y >> 5);
        w.audio.channel_sources.at(MissionEffects::channel(sound)) = slot;
    }

    std::int32_t base(int armor) {
        return w.tables.field_4b5ee8.i32(4 * (weapon * 20 + armor));
    }

    // 0x42ad20. With no firing unit, the owner aliases the map's O layer.
    unsigned shooter_team() {
        if (shooter != -1) return unit(shooter).u16(0);
        constexpr int offset = 0x67f740 - 0x67bd90;
        const auto& layer = w.layers.o;
        return layer[offset] | layer[offset + 1] << 8;
    }

    int damage(int index, int range = -1, bool primary = false) {
        auto& u = unit(index);
        const auto& rule = w.tables.units.at(u.u16(2));
        const auto armor = rule.i16(0x1c);
        const auto& r = c.s.team_rows;
        const auto defense = std::int16_t((armor ? r.field_66d8f0 : r.field_8046d0)[u.u16(0) & 7]);
        auto factor = multiply(std::int32_t(std::uint32_t(6 - defense) << 16), 0x2aab);
        auto amount = multiply(scale, multiply(base(armor), factor));
        if (range >= 0) {
            const int adjusted = std::max(0, range + (10 - rule.i16(6) - rule.i16(8)) / 2);
            const int divisor = std::min(3, 1 + adjusted / 4);
            amount = std::max(primary ? 0x4000 : 0x2000, amount / (divisor * divisor));
        }
        u.set16(0xa0, shooter);
        u.set16(0xa2, tower);
        u.set16(0xa4, shooter);
        u.set16(0xa6, tower);
        // 0x42ac7b uses [ebp-2] as the unit index for Y velocity. With
        // no shooter 0x42a5dc leaves the firing building's owner here.
        const int row = shooter != -1 ? shooter : tower != -1 ? structure(tower).i16(0) : 0;
        if ((u.u16(0x688) & 64) && (u.i32(0x2c) || (primary ? unit(row).u32(0x30) : u.u32(0x30)))) amount = 0;
        apply_damage(c, -1, index, amount);
        return armor;
    }

    // 0x42a724. Hit the named unit first, then scan nearby enemies.
    void splash(int cell) {
        if (kind == 42) {
            tx = x;
            ty = y;
        }
        if (tx == -1 || ty == -1 || std::abs(x - tx) >= 8 || std::abs(y - ty) >= 8) return;
        if (kind != 41 && kind != 42) burst(c, x, y);
        auto* tile = &w.layers.t.at(2 * cell);
        int number = tile[0] | tile[1] << 8;
        bool change = number == 997 || number == 998;
        if (change) {
            static constexpr unsigned tiles[]{0xbbc, 0xbd0, 0xbe4, 0xbf8, 0xbe3, 0xbf7, 0xbf4, 0xbbc};
            number = tiles[((x >> 5) * (y >> 5)) & 7];
            tile[0] = std::uint8_t(number);
            tile[1] = std::uint8_t(number >> 8);
            w.mark_rectangle(x >> 5, y >> 5, 1, 1);
        }
        play(animation(change));
        auto range = [&](int i) { return distance(unit(i).i16(0x1a), unit(i).i16(0x1e), x, y); };
        if (target != -1 && range(target) < 64) {
            damage(target, range(target), true);
            scale = std::int32_t(scale) / 2;
        }
        for (int i = 0; i <= std::int16_t(c.s.field_6e5b38) && std::int32_t(scale) >= 256; ++i) {
            if (i == target || i == shooter) continue;
            const auto& u = unit(i);
            const auto team = shooter_team();
            if (!u.u16(0) || u.u16(0) == team || !u.i16(0xc) || u.i32(0x10) < 0 || u.i16(0x656) >= 900) continue;
            const int d = range(i);
            if (d <= 64) damage(i, d);
        }
        w.release(id);
    }

    void direct(bool wall) {
        auto result = hit(x, y);
        if (!result) {
            const auto px = std::int32_t(o.u32(0x10) - o.i32(0x40) / 2) >> 16;
            const auto py = std::int32_t(o.u32(0x14) - o.i32(0x44) / 2) >> 16;
            result = hit(px, py);
        }
        if (wall && (kind == 2 || kind == 15 || kind == 18 || kind == 33 || kind == 34 || kind == 35)) {
            for (int i = 0; i <= std::int16_t(c.s.field_83a402); ++i) {
                const auto& b = structure(i);
                if (!b.i32(0) || !b.i32(8) || b.i32(4) != 6 ||
                    b.i32(0x18) != (x >> 5) || b.i32(0x1c) != (y >> 5)) continue;
                building = i;
                target = -1;
                result = i + 1;
                break;
            }
        }
        if (!result || (target != -1 && unit(target).i16(0x656) >= 900)) return;
        if (building != -1 && int(result & 65535) == building + 1) {
            auto& b = structure(building);
            const int dx = std::abs(center(b, 0x18) - x), dy = std::abs(center(b, 0x1c) - y);
            if (dx < 32 && dy < 32) o.set32(0x8c, o.u32(0x8c) + 4 + (dx & 3));
            if (weapon == 0) o.set32(0x8c, 999);
            if (o.i32(0x8c) > 4) {
                auto armor = w.tables.buildings.at(b.u32(4)).i16(0x1c);
                b.set32(0x74, shooter);
                b.set32(0x78, tower);
                b.set32(0x7c, shooter);
                b.set32(0x80, tower);
                apply_damage(c, building, -1, multiply(scale, base(armor == -1 ? 2 : armor)));
                const auto owner = o.u16(0); // 0x42a1b3, before allocating the impact
                const int slot = animation();
                c.s.reset.field_4af814 = 0;
                if (o.i32(4) != 41) burst(c, x, y);
                play(slot);
                if (!b.u32(0xd8) && c.s.field_75ba10 == owner) reveal_building(c, b, true);
                return w.release(id);
            }
        }
        if (target == -1 || target == shooter || int(result >> 16) != target + 1) return;
        const auto& u = unit(target);
        const int armor = damage(target);
        int slot = animation();
        c.s.reset.field_4af814 = !armor;
        if (!armor) {
            x = u.i16(0x1a);
            y = u.i16(0x1e) - 8;
        }
        if (o.i32(4) != 41) burst(c, x, y);
        c.s.reset.field_4af814 = 0;
        if (u.i16(2) == 20) {
            x = u.i16(0x1a) + c.cursors.effects.mask(3) - 1;
            y = u.i16(0x1e) + c.cursors.effects.mask(3) - 10;
            slot = w.create(13, 1, x, y);
            if (slot != -1) {
                w.slots.at(slot).set32(0x40, o.i32(0x40) / 2);
                w.slots.at(slot).set32(0x44, o.i32(0x44) / 2);
            }
        }
        play(slot);
        w.release(id);
    }

    void run() {
        if (kind == 18 && (w.random.draw() & 31) == 4) sound = 13 + (w.field_6df3b0 & 1);
        if (!aim()) return;
        const int cell = (x >> 5) * 128 + (y >> 5);
        const bool wall = terrain_byte(c, cell, "Unknown terrain at 0x42a6f7") == 4;
        if (!wall && (kind == 42 || (kind != 18 && kind != 2 && tx != -1 && ty != -1))) splash(cell);
        else direct(wall);
    }
};
}

// 0x42a140. Each check re-reads the shooter's current target.
void check_impact(StepContext& c, std::int16_t index) {
    auto& o = c.world.slots.at(index);
    const auto kind = o.i32(4);
    Impact{c, c.world, o, index, o.i16(0x12), o.i16(0x16), kind, weapon_row(kind), o.i32(0x90), o.i32(0x94)}.run();
}
}
