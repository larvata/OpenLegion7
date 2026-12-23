#include "unit_update.hpp"
#include "fixed.hpp"
#include "music_playback.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
namespace {
template<std::size_t N>
void note(StepContext& c, const char (&s)[N]) {
    c.loop.record({reinterpret_cast<const std::uint8_t*>(s), N});
}

// 0x4954f0 initializes a ten-step trace using signed division.
void initialize_trace(Object& o) {
    o.set32(0x30, o.u32(0x10));
    o.set32(0x3c, o.u32(0x14));
    for (int at : {0x34, 0x38, 0x48, 0x4c}) o.set32(at, 0);
    o.set32(0x50, o.i32(0x40) / 10);
    o.set32(0x54, o.i32(0x44) / 10);
}

void shot_sound(StepContext& c, int sound, int id) {
    auto& w = c.world;
    const auto& o = w.slots.at(id);
    w.audio.positional_effect(sound, std::int16_t(c.s.field_7168ce), std::int16_t(c.s.field_71693e),
                              o.i32(0x10) >> 21, o.i32(0x14) >> 21);
    w.audio.channel_sources.at(MissionEffects::channel(sound)) = id;
}

// 0x43e280. Unit coordinates retain the fractional words until each
// muzzle has been calculated, including the middle barrel of type 8.
int launch(StepContext& c, int id, Unit& u, int mode, int tx, int ty) {
    auto& w = c.world;
    const auto& offsets = c.s.offsets;
    const int kind = u.i16(2), side = u.i16(4), weapon = u.i16(0x94);
    if (!u.i32(0x67c)) u.set32(0x67c, 1);
    if (!u.i16(0x670)) u.set16(0x670, 1);
    if (kind == 16 && u.i16(0x670) <= 12) return -1;
    note(c, "VehicleShoot:switchtype");
    const int hull = 64 * (kind == 2 && side == 1 ? 7 : kind);
    const int body = hull + (u.i16(0x36) & ~1);
    const int turret = 2 * (64 * kind + side + (u.i16(0x52) & ~1));
    if (unsigned(body) + 1 >= offsets.tox.bytes.size() || unsigned(turret) + 1 >= offsets.w1ox.bytes.size())
        throw std::runtime_error("Muzzle outside offset tables at 0x43e369");
    auto origin = [&](const auto& axis, int at) {
        return u.u32(at) + (std::uint32_t(axis.i16(body) - axis.i16(hull)) << 16);
    };
    const auto ox = origin(offsets.tox, 0x18);
    const auto oy = origin(offsets.toy, 0x1c);
    auto muzzle = [&](std::uint32_t base, const auto& axis) {
        return base + (std::uint32_t(axis.i16(turret)) << 16);
    };
    const auto x = muzzle(ox, offsets.w1ox);
    const auto y = muzzle(oy, offsets.w1oy);
    auto shoot = [&](int px, int py, int divisor, bool trace) {
        const bool extra = divisor != 0;
        const auto index = w.create(!extra && mode == 2 ? 41 : weapon, u.i16(0), px, py, -1, id);
        const int angle = w.tables.direction(std::int16_t(tx - px), std::int16_t(2 * (py / 2 - ty / 2))) >> 8;
        if (index == -1) return index;
        auto& o = w.slots.at(index);
        const auto speed = w.tables.effects.at(weapon).i16(10);
        o.set32(0x58, angle);
        o.set32(0x40, w.tables.sine.u32(4 * angle) * speed);
        o.set32(0x44, 0u - w.tables.cosine.u32(4 * angle) * speed);
        if (extra) o.set32(0xac, u.i16(0x96) / divisor);
        o.set32(0xb8, tx);
        o.set32(0xbc, ty);
        // 0x43e608 uses the two halved Y coordinates. 0x43ee73
        // recomputes the distance from full words for the last shot.
        o.set32(0xc0, extra ? distance(px, py / 2, tx, ty / 2) : distance(px, py, tx, ty));
        o.set32(0x20, px - u.i16(0x1a));
        o.set32(0x24, py - u.i16(0x1e));
        if (!extra) {
            if (weapon != 2 && weapon != 18 && weapon != 39)
                u.set32(0x9c, (std::uint32_t(px) << 16) | std::uint32_t(py));
            if (mode == 2) {
                const auto shift = (u.u32(0x98) & 1) << 17;
                o.set32(0x10, o.u32(0x10) + shift + 2 * o.u32(0x40));
                o.set32(0x14, o.u32(0x14) + shift + 2 * o.u32(0x44));
            }
        }
        if (trace || (!extra && o.i32(4) == 2)) initialize_trace(o);
        return index;
    };
    auto pixels = [](std::uint32_t v) { return std::int32_t(v) >> 16; };
    if (kind == 4 || kind == 8 || kind == 33 || kind == 34 || kind == 36) {
        // 0x43e499 skips the hull correction for the delayed mech
        // shot. 0x43e674 still applies it to the next muzzle.
        const bool corrected = kind == 4 || kind == 8;
        const auto x2 = muzzle(corrected ? ox : u.u32(0x18), offsets.w2ox);
        const auto y2 = muzzle(corrected ? oy : u.u32(0x1c), offsets.w2oy);
        if (kind == 8) {
            note(c, "VehicleShoot:htankadd");
            shoot(pixels(x2), pixels(y2), 8, false);
            note(c, "VehicleShoot:htankadd");
            shoot(pixels(x + std::int32_t(x2 - x) / 2), pixels(y + std::int32_t(y2 - y) / 2), 4, false);
        } else {
            note(c, "VehicleShoot:mechadd");
            shoot(pixels(x2), pixels(y2), 8, true);
        }
    }
    note(c, "VehicleShoot:add");
    if (kind != 17 || u.i16(0x676) <= 0) return shoot(pixels(x), pixels(y), 0, false);
    const int px = u.i16(0x1a), py = u.i16(0x1e);
    int index = -1;
    for (int n = 0; n < 20; ++n) {
        index = w.create(42, u.i16(0), px, py, -1, id);
        if (index == -1) continue;
        auto& o = w.slots.at(index);
        o.set32(0xac, 4 * n);
        o.set32(0x58, 0);
        o.set32(0x40, 0);
        o.set32(0xb0, px);
        o.set32(0xb4, py);
        o.set32(0x20, 0);
        o.set32(0x24, 0);
        o.set32(0xb8, tx);
        o.set32(0xbc, ty);
        if (!n) shot_sound(c, 71, index);
    }
    u.set16(0x98, u.u16(0x98) + u.u16(0x96) + 120);
    u.set16(0x676, u.u16(0x676) - 1);
    return index;
}

// 0x43f5cb. The cooldown belongs to the original sound even if the
// selected sample is replaced with one of the repeating gun sounds.
void play_weapon(StepContext& c, const Unit& u, int mode, bool first, int index) {
    note(c, "VehicleShoot:sfx");
    const int original = c.world.tables.effects.at(u.i16(0x94)).i16(0x1c);
    if (original == -1) return;
    int sound = mode == 2 ? 69 : original;
    auto& sequence = c.step.field_4afbe8;
    if (sound == 23) {
        if (u.i16(4) == 1) {
            sound = 67;
            sequence = (sequence + 1) & 15;
        } else {
            // 0x4b67e0
            constexpr int samples[]{23, 23, 55, 55, 55, 55, 55, 55, 55, 55, 56, 56, 56, 56, 56, 56};
            sequence = std::clamp(std::int32_t(sequence), 0, 15);
            sound = samples[sequence];
            sequence += 3;
        }
    } else --sequence;
    if ((sound == 69 && !first) || index == -1) return;
    shot_sound(c, sound, index);
    auto& cooldown = c.s.field_6cc940.at(original);
    if (!cooldown) cooldown = 50;
}
}

// VehicleShoot, 0x43efb0. The turret can arrive during the rotation
// loop, but firing still waits for another invocation.
void fire_weapon(StepContext& c, std::int16_t id, std::int16_t x, std::int16_t y) {
    note(c, "In VehicleShoot");
    auto& w = c.world;
    if (id < 0 || id > std::int16_t(c.s.field_6e5b38)) return;
    if (unsigned(id) >= w.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x43f018");
    auto& u = w.units[id];
    if (!u.i16(0) || !u.i16(12)) return;
    int tx = x, ty = y;
    const int target = u.i16(0x48), weapon = u.i16(0x94);
    if (target != -1) {
        note(c, "VehicleShoot:dv!=-1");
        if (target <= std::int16_t(c.s.field_6e5b38) && target >= int(w.units.size()))
            throw std::runtime_error("Target outside 0x67fe10 at 0x43f09d");
        if (target < 0 || target > std::int16_t(c.s.field_6e5b38) || !w.units[target].i16(0)
            || !w.units[target].i16(12) || w.units[target].i32(0x10) < 0) {
            for (int at : {0x48, 0x40, 0x42}) u.set16(at, 0xffff);
            return;
        }
        auto& v = w.units[target];
        tx = v.i16(0x1a);
        ty = v.i16(0x1e);
        note(c, "VehicleShoot:dv!=-1,istarg=60");
        v.set16(0x66e, 60);
        if (weapon != 18 && weapon != 2 && weapon != 34) {
            note(c, "VehicleShoot:calcmiss");
            if (u.i16(0x98) <= 0 && !(w.field_6df3b0 & 15)) {
                const int range = distance(u.i16(0x1a), u.i16(0x1e), tx, ty);
                int spread = std::clamp((range - (u.i16(0x92) >> 1)) >> 3, 1, 40);
                spread = std::max(1, spread >> (u.bytes[0xae] & 31));
                for (int at : {0x4c, 0x4e})
                    u.set16(at, c.cursors.main.remainder(spread) - spread / 2);
            }
            tx += u.i16(0x4c);
            ty += u.i16(0x4e);
            u.set16(0x40, tx);
            u.set16(0x42, ty);
        }
    }
    if (u.i16(0x46) != -1) {
        note(c, "VehicleShoot:db!=-1");
        if (u.u16(0x46) >= w.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x43f2db");
        const auto& b = w.buildings[u.u16(0x46)];
        if (!b.i32(0) || !b.i32(8)) return;
    }
    note(c, "VehicleShoot:fx=");
    const int px = u.i16(0x1a), py = u.i16(0x1e);
    const int angle = w.tables.direction(std::int16_t(tx - px), std::int16_t(2 * (py - ty))) >> 8;
    const int desired = (angle + 2) >> 2;
    u.set32(0x54, desired);
    const auto& rule = w.tables.units.at(u.i16(2));
    auto turn = std::uint32_t(rule.i16(0x28)) << 12;
    if (rule.i16(0x28) == -1) {
        if (!rule.i16(0x1c)) u.set32(0x50, desired << 16);
        else turn = 0x8000;
    }
    if (u.u32(0x688) & 0x400) u.set32(0x50, desired << 16);
    note(c, "VehicleShoot:rot2");
    if (u.i16(0x52) != desired) {
        for (int tick = 0; tick < std::int16_t(c.s.field_6df0f8); ++tick) {
            const int difference = ((u.i16(0x52) - desired + 32) & 63) - 32;
            const auto change = difference < 0 ? turn : difference > 0 ? 0u - turn : 0;
            u.set32(0x50, (u.u32(0x50) + change) & 0x3ff000);
            if (u.i16(0x70)) return;
        }
        return;
    }
    note(c, "VehicleShoot:reload<=0");
    int mode = u.i16(0x98) <= 0;
    bool first = false;
    if (u.i16(2) == 37 && u.i16(0x98) < 30 && distance(px, py, tx, ty) < 180) {
        mode = 2;
        first = u.i16(0x9a) >= 30;
    }
    if (mode) {
        const int index = launch(c, id, u, mode, tx, ty);
        if (u.i16(2) != 17 || u.i16(0x676) <= 0) play_weapon(c, u, mode, first, index);
        if (mode != 2 || u.i16(0x98) <= 0) {
            note(c, "VehicleShoot:reload");
            u.set16(0x98, u.u16(0x98) + u.u16(0x96) + (px & 7) * 4 - 16);
            if (u.i16(0x684)) u.set16(0x98, u.u16(0x98) - u.i16(0x96) / 4);
        }
    }
    note(c, "VehicleShoot:done!");
}

namespace {
// 0x495530. After impact the last segment stays active for one draw.
void laser_step(StepContext& c, int index, Object& o) {
    if (o.i32(0x34)) return;
    auto& w = c.world;
    const int x = o.i16(0x12), y = o.i16(0x16);
    if (o.i32(0x88) == w.tables.effects.at(o.u32(4)).i16(8)) initialize_trace(o);
    o.set32(0x88, o.u32(0x88) - 1);
    if (o.i32(0x88) <= 0) return w.release(index);
    check_impact(c, index);
    if (!o.i32(0)) {
        o.set32(0x34, 1);
        o.set32(0, 1);
        if ((w.random.draw() & 3) == 1) place_crater(c, x >> 5, y >> 5, false);
        return;
    }
    o.set32(0x10, o.u32(0x10) + o.u32(0x40));
    o.set32(0x14, o.u32(0x14) + o.u32(0x44));
    if (o.i32(0x38) < 15) {
        o.set32(0x38, o.u32(0x38) + 1);
        o.set32(0x48, o.u32(0x48) + o.u32(0x50));
        o.set32(0x4c, o.u32(0x4c) + o.u32(0x54));
    } else {
        o.set32(0x48, o.u32(0x40));
        o.set32(0x4c, o.u32(0x44));
    }
    o.set32(0x30, o.u32(0x30) + o.u32(0x48));
    o.set32(0x3c, o.u32(0x3c) + o.u32(0x4c));
    if (o.i32(0x88) >= 90)
        for (int at : {0x40, 0x44}) o.set32(at, o.u32(at) + (o.i32(at) >> 8));
}
}

// 0x45bd30, 0x45bd70, 0x45be60, 0x45bf90 and 0x45d930.
void update_shot(StepContext& c, std::int16_t index, std::int16_t delta) {
    auto& w = c.world;
    auto& o = w.slots.at(index);
    auto& tick = c.step.field_6dd174;
    const auto fn = o.u32(0x9c);
    if (fn == 0x45bd30) {
        for (tick = 0; tick < delta; ++tick) laser_step(c, index, o);
        return;
    }
    if (fn == 0x45bd70 || fn == 0x45be60) {
        o.set32(0x38, o.u32(0x38) + delta);
        if (o.i32(0x38) >= o.i32(0x34)) {
            o.set32(0x38, o.u32(0x38) - o.u32(0x34));
            o.set32(0x30, o.u32(0x30) + 1);
            if (o.i32(0x30) > 14) return w.release(index);
        }
        for (tick = 0; tick < delta; ++tick) {
            if (fn == 0x45bd70) {
                o.set32(0x88, o.u32(0x88) - 1);
                if (o.i32(0x88) <= 0) return w.release(index);
                check_impact(c, index);
                if (!o.i32(0)) continue;
                o.set32(0x10, o.u32(0x10) + o.i32(0x40) / 2);
                o.set32(0x14, o.u32(0x14) + o.i32(0x44) / 2);
            } else {
                const auto a = 4 * o.u32(0x58);
                const auto radius = std::int64_t(o.i32(0x40));
                const auto dx = (radius * w.tables.sine.i32(a)) >> 16;
                const auto dy = (-radius * w.tables.cosine.i32(a)) >> 16;
                o.set32(0x10, (o.u32(0xb0) << 16) + dx);
                o.set32(0x14, (o.u32(0xb4) << 16) + dy);
                const auto owner = o.u32(0);
                check_impact(c, index);
                if (!o.i32(0)) o.set32(0, owner);
                o.set32(0x40, o.u32(0x40) + 0xc000);
                o.set32(0x58, (o.u32(0x58) + 6) & 255);
            }
        }
        return;
    }
    auto advance = [&] {
        o.set32(0x10, o.u32(0x10) + o.u32(0x40));
        o.set32(0x14, o.u32(0x14) + o.u32(0x44));
        if (o.i32(0x88) > 126)
            for (int at : {0x40, 0x44}) o.set32(at, o.u32(at) + (o.i32(at) >> 8));
    };
    auto wall = [&] {
        if (w.mission.terrain == 3 && c.s.grid_8352f0.at((o.i32(0x10) >> 21) * 128 + (o.i32(0x14) >> 21)) == 64) {
            burst(c, o.i16(0x12), o.i16(0x16));
            w.release(index);
        }
    };
    if (fn == 0x45bf90 && o.i32(0x88) == w.tables.effects.at(o.u32(4)).i16(8)) o.set32(0x60, 40);
    for (tick = 0; tick < delta; ++tick) {
        o.set32(0x88, o.u32(0x88) - 1);
        if (o.i32(0x88) <= 0) return w.release(index);
        const auto x = o.i16(0x12), y = o.i16(0x16);
        check_impact(c, index);
        if (fn == 0x45d930) {
            if (o.i32(0)) {
                advance();
                wall();
            }
            continue;
        }
        wall();
        if (!o.i32(0)) {
            if (o.i32(4) == 31) {
                const auto effect = w.create(4, 1, x, y);
                w.audio.positional_effect(3, std::int16_t(c.s.field_7168ce), std::int16_t(c.s.field_71693e), x >> 5, y >> 5);
                w.audio.channel_sources.at(MissionEffects::channel(3)) = effect;
                place_crater(c, x >> 5, y >> 5, false);
            }
            return;
        }
        if ((o.i32(4) == 31 && !(o.u32(0x88) & 1)) || o.i32(4) == 38) {
            w.create(13, 1, std::int32_t(o.u32(0x10) - o.u32(0x40)) >> 16,
                     std::int32_t(o.u32(0x14) - o.u32(0x44)) >> 16);
        }
        if (o.i32(4) == 33) o.set32(0x30, (o.u32(0x30) + 1) & 255);
        advance();
    }
}

// 0x42e390, 0x42e3b0, 0x42eb70 and 0x430290.
void draw_shot(StepContext& c, std::int16_t index, DrawQueue& queue) {
    auto& w = c.world;
    auto& o = w.slots.at(index);
    const int left = w.camera_x * 32, top = w.camera_y * 32;
    int x = o.i16(0x12) - left, y = o.i16(0x16) - top;
    const auto angle = o.u32(0x58);
    if (o.u32(0xa0) == 0x42e390) {
        // 0x4956b0 builds four endpoint pairs per octant on the stack.
        constexpr int ends[8][8]{
            {-1, 1, 1, 1, -2, 2, 2, 2}, {-1, 0, 0, 1, -2, 0, 0, 2},
            {-1,-1,-1, 1, -2,-2,-2, 2}, { 0,-1,-1, 0,  0,-2,-2, 0},
            {-1,-1, 1,-1, -2,-2, 2,-2}, { 0,-1, 1, 0,  0,-2, 2, 0},
            { 1,-1, 1, 1,  2,-2, 2, 2}, { 0, 1, 1, 0,  0, 2, 2, 0}
        };
        if (o.i32(0x88) == w.tables.effects.at(o.u32(4)).i16(8)) {
            initialize_trace(o);
            o.set32(0x88, o.u32(0x88) - 1);
        }
        const int a = o.i16(0x32) - left, b = o.i16(0x3e) - top;
        const auto& d = ends[(((angle >> 4) - 1) & 14) >> 1];
        for (int k : {4, 6, 0, 2})
            queue.ray(a, b, x + d[k], y + d[k + 1], 0, k >= 4 ? 10 : 12, 60);
        queue.ray(a, b, x, y, 0, 16, 59);
        queue.ray(a, b, x, y, 0, 2, 1);
        if (o.u32(0x34)) o.set32(0, 0);
        return;
    }
    if (o.u32(0xa0) == 0x42f010) {
        if (x >= -32 && y >= -32 && x < (w.width + 1) * 32 && y < (w.height + 1) * 32)
            queue.animation(c.panels.tfire, ((angle >> 3) + 13) & 31, x + w.origin_x - 8, y + w.origin_y - 5);
        return;
    }
    const bool shell = o.u32(0xa0) == 0x42e3b0;
    if (!shell) {
        x = std::int16_t(x);
        y = std::int16_t(y);
    }
    if (x >= -32 && y >= -32 && x < (w.width + 1) * 32 && y < (w.height + 1) * 32) {
        x += w.origin_x;
        y += w.origin_y;
        if (!shell) {
            if (o.u32(0xa0) == 0x42eb70) queue.animation(c.panels.bang1, o.i16(0x30), x - 20, y - 20);
            else queue.animation7(c.panels.bang1, o.i16(0x30), x - 20, y - 20);
            return;
        }
        if (o.i32(4) == 31) {
            queue.animation(c.panels.rocket, ((angle >> 3) + 9) & 31, x - 18, y - 10);
            return;
        }
        if (o.i32(4) == 38 || o.i32(4) == 40) {
            queue.animation(c.panels.mmmiss, ((angle >> 3) + 13) & 31, x - 10, y - 8);
            return;
        }
    }
    if (!shell || o.i32(0x60) <= 1) return;
    if (o.i32(0x90) != -1 && o.u32(0x90) >= w.units.size())
        throw std::runtime_error("Shooter outside 0x67fe10 at 0x42e56a");
    if (o.i32(0x90) == -1 || w.units[o.u32(0x90)].i16(2) != 16) {
        // 0x495970, six pairs spreading from the muzzle and a centre ray.
        const auto bx = (o.u32(0xb0) - left) << 16;
        const auto by = (o.u32(0xb4) - top) << 16;
        auto px = bx, py = by, qx = bx, qy = by;
        const auto& sine = w.tables.sine;
        const auto& cosine = w.tables.cosine;
        const int a = std::int32_t(bx + o.u32(0x60) * sine.u32(angle * 4)) >> 16;
        const int b = std::int32_t(by - o.u32(0x60) * cosine.u32(angle * 4)) >> 16;
        const auto l = ((angle - 32) & 255) * 4, r = ((angle + 32) & 255) * 4;
        for (int i = 0; i < 6; ++i) {
            queue.ray(a, b, std::int32_t(px) >> 16, std::int32_t(py) >> 16, 15 - i, 0, 4);
            queue.ray(a, b, std::int32_t(qx) >> 16, std::int32_t(qy) >> 16, 15 - i, 0, 4);
            px += sine.u32(l);
            py -= cosine.u32(l);
            qx += sine.u32(r);
            qy -= cosine.u32(r);
        }
        queue.ray(a, b, std::int32_t(bx) >> 16, std::int32_t(by) >> 16, 3, 0, 1);
    }
    o.set32(0x60, std::max(1, o.i32(0x60) - 16));
}
}
