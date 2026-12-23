#include "objects.hpp"
#include "fixed.hpp"
#include "unit_update.hpp"
#include "music_playback.hpp"
#include "battlefield.hpp"
#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace legion {
namespace {
[[noreturn]] void unknown_dispatch(std::uint32_t address) {
    char message[64];
    std::snprintf(message, sizeof message, "Unported object callback at 0x%06x", unsigned(address));
    throw std::runtime_error(message);
}

bool advance_frame(Object& s, std::int16_t delta) {
    s.set32(0x38, s.u32(0x38) + delta);
    if (s.i32(0x38) < s.i32(0x34)) return false;
    s.set32(0x38, s.u32(0x38) - s.u32(0x34));
    s.set32(0x30, s.u32(0x30) + 1);
    return true;
}

// 0x45c380 (metal) and 0x45c980 (unit parts). Allocation can reuse a
// slot below the parent or append a child to the current update pass.
void fragment(StepContext& c, int index, std::int16_t dt, bool metal) {
    auto& w = c.world;
    auto& s = w.slots.at(index);
    const int kind = s.i32(4);
    const auto detail = std::int16_t(c.settings.field_5474a0);
    auto& rng = c.cursors.effects;
    if (!s.i32(0x58)) {
        s.set32(0x58, (index & 7) + 1);
        s.set32(0x88, 135 + rng.mask(31));
        s.set32(0x64, (128 - rng.mask(15)) << 8);
    }
    if (s.i32(0x58) == 1) {
        const int angle = ((index & 15) * 16 + rng.mask(31) * (metal ? 1 : 8)) & 255;
        const int divisor = int(rng.mask(3));
        const auto x = w.tables.sine.u32(angle * 4) * 3;
        const auto y = 0u - w.tables.cosine.u32(angle * 4) * 3;
        int dx = std::int32_t((x - y) << 4) / 16;
        int dy = std::int32_t((x + y) << 3) / 16;
        dx += dx / (metal ? 2 : 4);
        dy += dy / (metal ? 2 : 4);
        s.set32(0x40, divisor ? dx / divisor : dx);
        s.set32(0x44, divisor ? dy / divisor : dy);
        s.set32(0x38, rng.mask(1));
        s.set32(0x34, rng.mask(1) + (metal ? 1 : 2));
        if (metal) {
            s.set32(0x30, index & 15);
            s.set32(0x7c, (angle - 15) >> 5);
            s.set32(0x3c, s.i32(0x7c) > 3 ? -1 : 1);
        } else {
            s.set32(0x30, (index & 15) + rng.mask(7));
            s.set32(0x3c, s.i32(0x44) < 0 ? -1 : 1);
        }
        s.set32(0x5c, ((metal ? 64 : 44) - rng.mask(7)) << 10);
        s.set32(0x58, -1);
    }
    if (s.i32(0x58) > 1) {
        s.set32(0x58, std::max(1, std::int32_t(s.u32(0x58) - dt)));
        return;
    }
    if (s.i32(0x58) != -1 && s.i32(0x58) != -2) return;
    c.step.field_6dd174 = std::uint16_t(std::max(0, int(dt)));
    for (int n = 0; n < dt; ++n) {
        s.set32(0x10, s.u32(0x10) + s.u32(0x40));
        s.set32(0x14, s.u32(0x14) + s.u32(0x44));
        s.set32(0x40, s.u32(0x40) - s.i32(0x40) / 64);
        s.set32(0x44, s.u32(0x44) - s.i32(0x44) / 64);
        s.set32(0x5c, s.u32(0x5c) + s.u32(0x64));
        s.set32(0x64, s.u32(0x64) - 0x400);
    }
    s.set32(0x88, s.u32(0x88) - dt);
    if (s.i32(0x88) < 115 && s.i32(0x58) == -1) {
        for (int at : {0x40, 0x44})
            s.set32(at, metal ? 3 * (s.i32(at) / 4) : s.i32(at) / 2);
        s.set32(0x58, -2);
    }
    const int x = s.i16(0x12), y = s.i16(0x16);
    const bool splits = metal ? (kind == 5 || kind == 7) : (kind >= 22 && kind <= 24);
    if (s.i32(0x5c) < 0) {
        s.set32(0x64, 0u - s.u32(0x64) - 0x3000);
        s.set32(0x5c, s.u32(0x64));
        if (!metal || s.i32(0x64) > 0) s.set32(0x34, s.u32(0x34) + 1);
        if (s.i32(0x64) <= (metal ? 0x800 : 0x100)) {
            s.set32(0x88, 0);
            w.release(index);
            return;
        }
        if (metal ? s.i32(0x88) > 0 : splits) {
            if (splits) {
                for (bool first : {true, false}) {
                    const int child = w.create(metal ? (first ? 9 : 8) : (first ? 25 : 21), 1, x, y);
                    if (child < 0) continue;
                    auto& part = w.slots.at(child);
                    for (int at : {0x88, 0x58, 0x5c, 0x64, 0x34}) part.set32(at, s.u32(at));
                    if (metal) {
                        for (int at : {0x40, 0x44}) part.set32(at, first ? 0u - s.u32(at) : s.u32(at));
                        part.set32(0x7c, first ? (s.u32(0x7c) + 4) & 7 : s.u32(0x7c));
                    } else {
                        part.set32(0x40, s.u32(first ? 0x44 : 0x40));
                        part.set32(0x44, std::int32_t(s.u32(0x40) + s.u32(0x44)) / 2);
                    }
                    const int step = first ? child & 15 : -(child & 7);
                    part.set32(0x30, (part.u32(0x30) + step) & (metal ? 15 : 31));
                }
                if (!metal) burst(c, x, y);
            }
            w.release(index);
            return;
        }
    }
    s.set32(0x38, s.u32(0x38) + dt);
    if (s.i32(0x38) >= s.i32(0x34)) {
        s.set32(0x38, s.u32(0x38) - s.u32(0x34));
        s.set32(0x30, s.u32(0x30) + s.u32(0x3c));
        const int frames = metal ? 16 : 32;
        if (s.i32(0x30) >= frames) s.set32(0x30, 0);
        if (s.i32(0x30) < 0) s.set32(0x30, frames - 1);
    }
    if (s.i32(0x88) <= 0) {
        if (detail > 2) {
            bool emit = metal;
            if (!metal) {
                const int cell = (x >> 5) * 128 + (y >> 5);
                for (int a : {-128, 0, 128})
                    for (int b : {-1, 0, 1})
                        emit |= c.s.grid_8352f0.at(cell + a + b) != 0;
            }
            if (emit) burst(c, x, y);
        }
        w.release(index);
        return;
    }
    const bool trail = metal ? ((index & 3) == 1 && (kind == 5 || (kind == 8 && w.mission.terrain != 3)))
                             : ((index & 1) && splits && w.mission.terrain != 3);
    if (trail && detail == 3 && !(s.u32(0x88) & 3)) {
        const int child = w.create(13, 1, x, y);
        if (child >= 0) w.slots.at(child).set32(0x5c, s.u32(0x5c));
    }
}

// 0x45d0e0. Both types consume the divisor draw. Type 30 forces it
// to three and stops at the first bounce instead of rebounding.
void debris(StepContext& c, int index, std::int16_t dt) {
    auto& s = c.world.slots[index];
    if (!s.i32(0x58)) {
        auto& rng = c.cursors.effects;
        const auto offset = rng.mask(255) * 4;
        int divisor = int(rng.mask(3));
        const auto x = c.world.tables.sine.u32(offset) * 2;
        const auto y = 0u - c.world.tables.cosine.u32(offset) * 2;
        const int dx = std::int32_t((x - y) << 4) / 16;
        const int dy = std::int32_t((x + y) << 3) / 16;
        if (s.i32(4) == 30) divisor = 3;
        s.set32(0x40, divisor ? dx / divisor : dx);
        s.set32(0x44, divisor ? dy / divisor : dy);
        s.set32(0x30, 1);
        s.set32(0x5c, 0);
        s.set32(0x60, 0x20000);
        s.set32(0x38, rng.mask(3));
        s.set32(0x34, s.u32(0x34) + rng.mask(3) - 2);
        s.set32(0x58, 1);
    }
    c.step.field_6dd174 = std::uint16_t(std::max(0, int(dt)));
    for (int n = 0; n < dt; ++n) {
        s.set32(0x10, s.u32(0x10) + s.u32(0x40));
        s.set32(0x14, s.u32(0x14) + s.u32(0x44));
        s.set32(0x40, s.u32(0x40) - s.i32(0x40) / 32);
        s.set32(0x44, s.u32(0x44) - s.i32(0x44) / 32);
        s.set32(0x5c, s.u32(0x5c) + s.u32(0x60));
        s.set32(0x60, s.u32(0x60) - 0x1000);
        if (s.i32(0x5c) >= 0) continue;
        s.set32(0x5c, 0);
        s.set32(0x60, 0u - s.u32(0x60) - 0x2000);
        if (s.i32(4) == 30)
            for (auto at : {0x60, 0x40, 0x44}) s.set32(at, 0);
    }
    if (s.i32(0x58) < 30) s.set32(0x58, s.u32(0x58) + dt);
    else if (advance_frame(s, dt) && s.i32(0x30) > 19) c.world.release(index);
}

// 0x45d4b0. Lift-off returns immediately, even on a catch-up frame.
// Steering then advances one tick at a time, adding smoke on even ticks.
void rocket(StepContext& c, int index, std::int16_t dt) {
    auto& w = c.world;
    auto& o = w.slots.at(index);
    auto& tick = c.step.field_6dd174;
    tick = 0;
    while (std::int16_t(tick) < dt) {
        o.set32(0x88, o.u32(0x88) - 1);
        o.set32(0x10, o.u32(0x10) + o.u32(0x40));
        o.set32(0x14, o.u32(0x14) + o.u32(0x44));
        const int x = o.i16(0x12), y = o.i16(0x16);
        if (!(o.u32(0x88) & 1) && std::int16_t(c.settings.field_5474a0) > 1) {
            const int sx = x + int(c.cursors.effects.mask(3)) - 1;
            const int sy = y + int(c.cursors.effects.mask(3)) - 2;
            w.create(13, 1, sx, sy);
        }
        if (o.i32(0x5c) < 0x100000 && o.i32(0x60) <= 0x2000) {
            o.set32(0x58, 0);
            o.set32(0x5c, o.u32(0x5c) + 0x2000);
            o.set32(0x14, o.u32(0x14) - 0x2000);
            o.set32(0x60, 0x2000);
            return;
        }
        int speed = std::min(0x30000, std::int32_t(o.u32(0x60) + 0x800));
        const int tx = o.i16(0x68), ty = o.i16(0x6c);
        const int desired = w.tables.direction(std::int16_t(tx - x), std::int16_t(2*(y - ty))) >> 10;
        int angle = o.i16(0x5a);
        if (angle != desired) {
            const int turn = ((angle - desired + 32) & 63) - 32;
            angle = (angle + (turn < 0) - (turn > 0)) & 63;
            o.set32(0x58, angle << 16);
            if (speed >= 0x10000 && turn) speed -= 0x1000;
        }
        o.set32(0x60, speed);
        auto velocity = [&](const auto& table) {
            return std::uint32_t((std::int64_t(table.i32(16 * angle)) * speed) >> 16);
        };
        o.set32(0x40, velocity(w.tables.sine));
        o.set32(0x44, 0u - velocity(w.tables.cosine));
        // 0x45d6ca uses an absolute address, 0x71ba20, for X.
        if (distance(w.slots[1].i16(0x12), y, tx, ty) < 16)
            o.set32(0x5c, std::max(0x10000, std::int32_t(o.u32(0x5c) - 0x10000)));
        auto abs16 = [](int value) { return std::int16_t(std::abs(int(std::int16_t(value)))); };
        if (abs16(x - tx) <= 6 && abs16(y - ty) <= 6) {
            w.release(std::int16_t(index));
            const int blast = w.create(11, 1, x, y);
            w.audio.positional_effect(3, w.camera_x, w.camera_y, x >> 5, y >> 5);
            w.audio.channel_sources.at(MissionEffects::channel(3)) = blast;
            for (int i = 0; i <= std::int16_t(c.s.field_83a402); ++i) {
                auto& b = w.buildings[i];
                if (b.u32(0) && b.u32(8) && distance(x, y, b.i16(24)*32, b.i16(28)*32) <= 85 && !b.u32(0xb4))
                    b.set32(0x54, b.u32(0x54) - 0x320000);
            }
            for (int i = 0; i <= std::int16_t(c.s.field_6e5b38); ++i) {
                auto& u = w.units[i];
                if (u.u16(0) && u.u16(12) && distance(x, y, u.i16(26), u.i16(30)) <= 85 && !u.u16(0x650))
                    u.set32(0x10, u.u32(0x10) - 0x320000);
            }
            return;
        }
        ++tick;
    }
}

// 0x45f080. A flag follows the first carrier or eligible nearby unit.
// An opposing base ends the mission before the pickup scan.
void flag(StepContext& c, int index, std::int16_t delta) {
    auto& w = c.world;
    auto& o = w.slots.at(index);
    o.set32(0x38, o.u32(0x38) + delta);
    if (o.i32(0x38) >= 3) {
        o.set32(0x38, o.u32(0x38) - 3);
        o.set32(0x30, (o.u32(0x30) + 1) & 7);
    }
    const int x = o.i16(0x12), y = o.i16(0x16);
    const int cell = (x >> 5) * 128 + (y >> 5);
    const int tile = w.layers.t.at(2*cell) + w.layers.t.at(2*cell+1)*256;
    const bool base = tile == 0x491 || tile == 0x492 || tile == 0x49b || tile == 0x49c;
    const int side = c.s.grid_8464f0.at(cell) & 15;
    auto center = [&] {
        o.set32(0x10, std::uint32_t((x & ~31) + (tile == 0x491 || tile == 0x49b ? 32 : 0)) << 16);
        o.set32(0x14, std::uint32_t((y & ~31) + (tile == 0x491 || tile == 0x492 ? 32 : 0)) << 16);
    };
    const bool captured = base && o.i32(0) != side;
    if (captured) c.s.field_9e2d84 = std::int16_t(c.s.field_668ccc) == side ? 1 : 0xffffffff;
    for (int i = 0; i <= std::int16_t(c.s.field_6e5b38); ++i) {
        auto& u = w.units[i];
        if (!u.u16(0) || !u.u16(12)) continue;
        if (captured) {
            if (u.i16(0xc2) == index) u.set16(0xc2, 0xffff);
            continue;
        }
        const bool home = base && u.i16(0) == o.i32(0);
        if (u.i16(0xc2) == index) {
            if (home) {
                u.set16(0xc2, 0xffff);
                center();
            } else {
                o.set32(0x10, u.u32(0x18));
                o.set32(0x14, u.u32(0x1c));
            }
            return;
        }
        if (std::abs(u.i16(26) - x) < 20 && std::abs(u.i16(30) - y) < 20) {
            u.set16(0xc2, home ? 0xffff : index);
            return;
        }
    }
    if (captured) center();
}

// 0x42f570. Draw the beam afresh from its start, not from the
// previous endpoint. An impact turns it into a non-damaging tail.
void beam(StepContext& c, int index, DrawQueue& q) {
    auto& w = c.world;
    auto& o = w.slots.at(index);
    auto& random = c.cursors.effects;
    const int life = w.tables.effects.at(o.i32(4)).i16(8);
    if (o.i32(0x88) == life) {
        o.set32(0x50, o.u32(0x10));
        o.set32(0x54, o.u32(0x14));
        o.set32(0x5c, random.mask(1));
        o.set32(0x3c, random.mask(15) + 7);
        o.set32(0x88, o.u32(0x88) - 1);
        o.set32(0x64, 0);
        o.set32(0x70, 0);
    }
    o.set32(0x10, o.u32(0x50));
    o.set32(0x14, o.u32(0x54));
    const int shooter = o.i32(0x90);
    if (shooter != -1) {
        if (unsigned(shooter) >= w.units.size()) throw std::runtime_error("Beam source outside 0x67fe10 at 0x42f64e");
        auto& u = w.units[shooter];
        const auto k = 128*u.i16(2) + 2*(u.i16(0x52) & ~1);
        o.set32(0x10, u.u32(0x18) + (std::uint32_t(c.s.offsets.w1ox.u16(k)) << 16));
        o.set32(0x14, u.u32(0x1c) + (std::uint32_t(c.s.offsets.w1oy.u16(k)) << 16));
    }
    int bends = 0;
    bool skip = false;
    for (int remaining = life; o.i32(0x88) < remaining; --remaining) {
        const auto base = o.u32(0x58);
        const auto angle = (base + (o.u32(0x5c) ? 0u - o.u32(0x3c) : o.u32(0x3c))) & 255;
        const auto dx = w.tables.sine.i32(4 * angle), dy = -w.tables.cosine.i32(4 * angle);
        o.set32(0x10, o.u32(0x10) + dx);
        o.set32(0x14, o.u32(0x14) + dy);
        const auto sx = std::clamp(dx, -1, 1), sy = std::clamp(dy, -1, 1);
        const int x = o.i16(0x12) - 32*w.camera_x, y = o.i16(0x16) - 32*w.camera_y;
        const bool draw = x >= 1 && y >= 1 && x < w.width*32-1 && y < w.height*32-1 && !skip;
        if (draw) {
            q.pixel(x, y, 1);
            q.pixel(x + sy, y - sx, 60);
            q.pixel(x - sy, y + sx, 60);
        }
        if (c.settings.field_5474a4 == 1) skip = !skip;
        o.set32(0x40, sx);
        o.set32(0x44, sy);
        o.set32(0x38, o.u32(0x38) + random.mask(15) + 2);
        if (o.i32(0x38) > 60) {
            o.set32(0x5c, 1u - o.u32(0x5c));
            o.set32(0x3c, random.mask(15) + 7);
            ++bends;
            o.set32(0x38, 0);
            if (draw) {
                const int cell = (o.i32(0x10) >> 21) * 128 + (o.i32(0x14) >> 21);
                w.mission.grids.grid_668cf0.at(cell) = 2;
                w.mission.grids.grid_70e620.at(cell) = 3;
                if (c.settings.field_50748c == 1 && bends >= 2) {
                    const int bit = w.random.draw() & 1;
                    q.glow(x, y, bit + 7, 6 - bit, 60);
                }
            }
        }
        if (!o.u32(0x70)) check_impact(c, std::int16_t(index));
        if (!o.u32(0)) {
            o.set32(0x70, 1);
            o.set32(0x64, o.u32(0x64) + 1);
            o.set32(0, 1);
            o.set32(0x58, base);
            if (w.last < index) w.last = std::int16_t(index);
            break;
        }
    }
    const auto elapsed = std::uint32_t(std::int16_t(c.s.field_6df0f8)) << 3;
    if (o.u32(0x64)) o.set32(0x64, o.u32(0x64) + elapsed);
    else o.set32(0x88, o.u32(0x88) - elapsed);
    if (o.i32(0x90) != -1) w.units[o.i32(0x90)].set16(0x96, life / 3);
    if (o.i32(0x88) < 0 || o.i32(0x64) > life) w.release(std::int16_t(index));
}
}

// 0x45b430. Newly allocated objects above the current index can run
// immediately. Re-read the high index after each callback.
void ObjectWorld::update(std::int16_t delta, StepContext* frame) {
    if (last < 0) return;
    flag_9d6304 = 0;
    for (int i = 0; i <= last; ++i) {
        auto& slot = slots.at(i);
        if (!slot.i32(0)) continue;
        if (slot.i32(0xac) > 0) {
            delayed(i, delta);
            continue;
        }
        switch (slot.u32(0x9c)) {
        case 0x45bc70: case 0x45bcd0: case 0x45d450: {
            const int end = slot.u32(0x9c) == 0x45bc70 ? 24 : slot.u32(0x9c) == 0x45bcd0 ? 28 : 17;
            if (advance_frame(slot, delta) && slot.i32(0x30) >= end) release(i);
            break;
        }
        case 0x45c1f0: {
            slot.set32(0x38, slot.u32(0x38) + delta);
            if ((i & 3) == 2 && !(random.draw() & 1))
                create(26, 1, std::int16_t(slot.u16(0x12) + slot.u32(0x38)), slot.i16(0x16));
            if (advance_frame(slot, 0) && slot.i32(0x30) > 4) release(i);
            break;
        }
        case 0x45d3e0:
            if (mission.terrain != 3) {
                if (!renderer) unknown_dispatch(0x495e50);
                renderer->camera_x = camera_x;
                renderer->camera_y = camera_y;
                renderer->emit(*this, slot.i16(0x12), slot.i16(0x16) + 10, 2);
            }
            release(i);
            break;
        case 0x45d4b0:
            if (!frame) unknown_dispatch(0x45d4b0);
            rocket(*frame, i, delta);
            break;
        case 0x45d8d0:
            if (advance_frame(slot, delta) && slot.i32(0x30) > 1) release(i);
            break;
        case 0x45da60: case 0x45edf0: break; // RET
        case 0x45da70:
            if (!frame) unknown_dispatch(0x45da70);
            update_power_up(*frame, i, delta);
            break;
        case 0x45f080:
            if (!frame) unknown_dispatch(0x45f080);
            flag(*frame, i, delta);
            break;
        case 0x45ed70:
            if (slot.i32(0x40) > 0) {
                slot.set32(0x40, std::max(0, std::int32_t(slot.u32(0x40) - delta)));
            } else if (advance_frame(slot, delta) && slot.i32(0x30) >= 62) release(i);
            break;
        case 0x45ed00: {
            auto speed = slot.u32(0x44);
            if (!slot.u32(0x40)) {
                slot.set32(0x40, 1);
                speed = 0x20000;
            }
            slot.set32(0x14, slot.u32(0x14) - speed);
            slot.set32(0x44, speed - (std::int32_t(speed) >> 5));
            slot.set32(0x88, slot.u32(0x88) - delta);
            if (slot.i32(0x88) <= 0) release(i);
            break;
        }
        case 0x45bd30: case 0x45bd70: case 0x45be60: case 0x45bf90: case 0x45d930:
            if (!frame) unknown_dispatch(slot.u32(0x9c));
            update_shot(*frame, i, delta);
            break;
        case 0x45c380: case 0x45c980:
            if (!frame) unknown_dispatch(slot.u32(0x9c));
            fragment(*frame, i, delta, slot.u32(0x9c) == 0x45c380);
            break;
        case 0x45d0e0:
            if (!frame) unknown_dispatch(0x45d0e0);
            debris(*frame, i, delta);
            break;
        case 0x45d340:
            if (advance_frame(slot, delta)) {
                if (mission.terrain == 3) slot.set32(0x34, 3);
                if (slot.i32(0x30) > (mission.terrain == 3 ? 12 : 10)) release(i);
            }
            // The two stores at 0x45d3bd and 0x45d3d3 follow release.
            slot.set32(0x10, slot.u32(0x10) + slot.u32(0x40));
            slot.set32(0x14, slot.u32(0x14) + slot.u32(0x44));
            break;
        case 0x45ee00:
            if (mission.terrain == 3) {
                if (!frame) unknown_dispatch(0x45ee34);
                const int cell = (slot.i32(0x10) >> 21) * 128 + (slot.i32(0x14) >> 21);
                if (frame->s.grid_8352f0.at(cell) == 64) {
                    burst(*frame, slot.i16(0x12), slot.i16(0x16));
                    release(i);
                }
            }
            break;
        case 0x45eea0: {
            if (!frame) unknown_dispatch(0x45eea0);
            if (!slot.i32(0x5c)) {
                slot.set32(0x58, i & 3);
                slot.set32(0x5c, 1);
                slot.set32(0x30, 0);
                slot.set32(0x88, (slot.u16(0x12) & 15) + (i & 15) + 40);
            }
            if (slot.i32(0x5c) == 1) {
                slot.set32(0x88, slot.u32(0x88) - 1);
                if ((field_6df3b0 & 12) == 8 && (slot.u32(0x88) & 32))
                    slot.set32(0x58, (slot.u32(0x58) + 1) & 3);
                // 0x4b9d50 and 0x4b9d60. The terrain test adds the
                // integer pixel step to the current cell on each axis.
                const auto angle = slot.u32(0x58);
                const int dx = angle < 2 ? -98304 : 98304;
                const int dy = angle == 0 || angle == 3 ? 98304 : -98304;
                const int a = (slot.i32(0x10) >> 21) + (dx >> 16);
                const int b = (slot.i32(0x14) >> 21) + (dy >> 16);
                if (terrain_byte(*frame, a * 128 + b, "Unknown terrain at 0x45ef72") != 1 || slot.i32(0x88) <= 0) {
                    slot.set32(0x5c, 2);
                    slot.set32(0x30, 0);
                    slot.set32(0x88, ((a + b + i) & 63) + 90);
                    break;
                }
                slot.set32(0x10, slot.u32(0x10) + dx);
                slot.set32(0x14, slot.u32(0x14) + dy);
            }
            if (slot.i32(0x5c) == 1 || slot.i32(0x5c) == 2) {
                slot.set32(0x38, slot.u32(0x38) + delta);
                if (slot.i32(0x38) <= 4) break;
                slot.set32(0x38, slot.u32(0x38) - 4);
                slot.set32(0x30, slot.u32(0x30) + 1);
                if (slot.i32(0x5c) == 1 && slot.i32(0x30) > 11) slot.set32(0x30, 0);
                if (slot.i32(0x5c) == 2 && slot.i32(0x30) > 13) {
                    slot.set32(0x30, 13);
                    slot.set32(0x88, slot.u32(0x88) - 4);
                    if (slot.i32(0x88) < 0) release(i);
                }
            }
            break;
        }
        case 0x45ee60:
            slot.set32(0x88, slot.u32(0x88) - delta);
            if (slot.i32(0x88) < 0) release(i);
            break;
        case 0x45b5a0: update_type29(i, delta, frame); break;
        case 0x45c290: update_type4(i, delta); break;
        case 0x45cff0: update_type11(i, delta); break;
        default: unknown_dispatch(slot.u32(0x9c));
        }
    }
}

void ObjectWorld::delayed(int index, std::int16_t delta) {
    auto& slot = slots[index];
    auto unit = slot.u32(0x90), building = slot.u32(0x94);
    if (unit != 0xffffffff) {
        if (unit >= units.size()) throw std::runtime_error("Missing delayed unit at 0x45b47c");
        if (!units[unit].i16(0) || !units[unit].i16(12)) return release(index);
    }
    if (building != 0xffffffff) {
        if (building >= buildings.size()) throw std::runtime_error("Missing delayed building at 0x45b4ad");
        if (!buildings[building].i32(0) || !buildings[building].i32(8)) return release(index);
    }
    auto delay = std::int32_t(slot.u32(0xac) - delta);
    slot.set32(0xac, std::max(0, delay));
    if (delay > 0) return;
    int sound = tables.effects.at(slot.i32(4)).i16(28);
    if (sound == -1) return;
    int x = slot.i32(0x10), y = slot.i32(0x14);
    audio.positional_effect(sound, camera_x, camera_y, x >> 21, y >> 21);
    audio.channel_sources.at(MissionEffects::channel(sound)) = index;
    if (unit != 0xffffffff)
        units[unit].set32(0x9c, (x & 0xffff0000u) | std::uint32_t(y >> 16));
}

// 0x45c290. The second random draw is conditional on the first.
void ObjectWorld::update_type4(int index, std::int16_t delta) {
    auto& s = slots[index];
    if (!s.i32(0x38) && !s.i32(0x30)) {
        s.set32(0x40, 0);
        s.set32(0x30, index & 7);
        s.set32(0x34, s.u32(0x34) - (index & 1));
        if (!(random.draw() & 1)) {
            s.set32(0x98, 0x7ffed8);
            s.set32(0x40, 1);
        } else if (!(random.draw() & 1)) {
            s.set32(0x98, 0x804710);
            s.set32(0x44, 1);
        }
    }
    s.set32(0x38, s.u32(0x38) + delta);
    if (s.i32(0x38) < s.i32(0x34)) return;
    s.set32(0x38, s.u32(0x38) - s.u32(0x34));
    s.set32(0x30, s.u32(0x30) + 1);
    if (s.i32(0x30) >= (s.i32(0x40) ? 76 : 79)) release(index);
}

// 0x45cff0, installed [debug] WinDirect=0.
void ObjectWorld::update_type11(int index, std::int16_t delta) {
    auto& s = slots[index];
    field_4e0c0c = 0;
    s.set32(0x38, s.u32(0x38) + delta);
    field_4e0c08 = 1 - std::clamp(field_4e0c08, 0, 1);
    if (s.i32(0x38) >= s.i32(0x34)) {
        s.set32(0x38, s.u32(0x38) - s.u32(0x34));
        s.set32(0x30, s.u32(0x30) + 1);
        if (s.i32(0x30) > 75) {
            release(index);
            if (win_direct) unknown_dispatch(0x44e540);
            return;
        }
    }
    if (s.i32(0x30) <= 30 && win_direct) unknown_dispatch(0x44e540);
}

// 0x42de70 and 0x430ab0. Objects with a nonzero +0x98 are sorted
// even when the camera is far away; the others are plotted as pixels.
void ObjectWorld::collect(DrawList& list, DrawQueue& queue, const EffectsView& view) {
    queue.bottom(std::int16_t(origin_y + height * 32));
    for (int i = 0; i <= last; ++i) {
        const auto& s = slots.at(i);
        if (!s.i32(0) || s.i32(0xac) > 0) continue;
        const auto type = s.i32(4);
        if (type == 16 && !view.radar_mode) {
            // 0x42deef: a radar dot in the owner's colour where the cell is seen.
            const auto cx = s.i32(0x10) >> 21, cy = s.i32(0x14) >> 21;
            if (cx >= 0 && cy >= 0 && cx < 128 && cy < 128 && view.radar_shown) {
                const auto cell = std::size_t(cx * 128 + cy);
                if (mission.grids.grid_66da10[cell] & 1) {
                    const auto e = mission.inverse[cell];
                    const auto owner = s.u32(0);
                    if (owner >= teams.bytes.size())
                        throw std::runtime_error("Owner colour outside 0x4b0ca0 at 0x42df3d");
                    const auto colour = std::uint16_t((owner & 0xff00) | teams.bytes[owner]);
                    queue.pixel(std::int16_t(e >> 16) + std::int16_t(view.radar_x),
                                std::int16_t(e & 0xffff) + std::int16_t(view.radar_y), colour);
                }
            }
        }
        if (s.i32(0x98)) {
            auto x = s.i32(0x10) >> 16;
            auto y = s.i32(0x14) >> 16;
            if (type == 19) y += 96;
            if (type == 28 || type == 44) y += 640;
            list.append(0, std::int16_t(i), std::int16_t(x), std::int16_t(y));
            continue;
        }
        // 0x42df88: on screen, a pixel at the object's height and a redraw.
        const auto sx = (s.i32(0x10) >> 16) - camera_x * 32;
        const auto sy = (s.i32(0x14) >> 16) - camera_y * 32;
        if (sx < 0 || sy < 0) continue;
        const auto right = (width - 1) * 32, bottom = (height - 1) * 32;
        if (sx >= right || bottom <= sy) continue;
        const auto x = sx + origin_x, y = sy + origin_y;
        const auto top = y - (s.i32(0x5c) >> 18);
        if (x >= 1 && top >= 1 && x < right && top < bottom) {
            if (type == 30) {
                queue.pixel(x, top, 11);
                if (i & 1) queue.pixel(x - 1, top, 12);
                if (i & 3) queue.pixel(x - 1, top - 1, 13);
                if (i & 7) queue.pixel(x, top - 1, 11);
            } else {
                queue.pixel(x, top, std::uint16_t(s.u32(0x30)));
            }
            mark_rectangle(std::int16_t((x >> 5) + camera_x), std::int16_t((top >> 5) + camera_y), 1, 1);
        }
        if (view.players == 3 && type != 30 && x >= 0 && y >= 0 && right > x && bottom > y)
            queue.pixel(x, y, 0x13);
    }
}

// Effect portion of 0x431040, after sorting at 0x4189e9.
void ObjectWorld::draw(const DrawList& list, DrawQueue& queue, std::uint16_t players, StepContext* frame) {
    queue.bottom(origin_y + height * 32);
    for (int i = 0; i < list.count; ++i) {
        auto entry = list.order[i];
        if (list.kind.at(entry) == 1) unknown_dispatch(0x431298);
        if (list.kind[entry] == 2) unknown_dispatch(0x4318bd);
        if (list.kind[entry]) continue;
        auto& s = slots.at(list.index[entry]);
        if (!s.i32(0)) continue;
        if (!s.i32(0x98)) unknown_dispatch(0x43118e);
        draw_callback(list.index[entry], queue, players, frame);
        int type = s.i32(4);
        if (type != 11 && type != 32 && type != 4) mark_cells(s);
    }
}

void ObjectWorld::draw_callback(std::int16_t index, DrawQueue& queue, std::uint16_t players, StepContext* frame) {
    auto& s = slots.at(std::size_t(index));
    switch (s.u32(0xa0)) {
    case 0x42e2f0: case 0x42e340: break; // coordinate tests only
    case 0x42e5c0: {
        int x = std::int16_t(s.i16(0x12) - camera_x * 32);
        int y = std::int16_t(s.i16(0x16) - camera_y * 32);
        if (x < -32 || y < -32 || x >= (width + 1) * 32 || y >= (height + 1) * 32) return;
        // The colour at 0xaa2930 stays zero in the 0x495d70 display
        // path. Its only writer, 0x492d60, belongs to the unused driver.
        if (!frame) unknown_dispatch(0x42e6f9);
        x += origin_x - 6;
        y += origin_y - 6;
        if (players == 1) queue.animation(frame->panels.bang2, s.i16(0x30), x, y);
        else queue.animation7(frame->panels.bang2, s.i16(0x30), x, y);
        break;
    }
    case 0x42f450: {
        if (s.i32(0x40) > 0) return;
        int x = std::int16_t(s.i16(0x12) - camera_x * 32);
        int y = std::int16_t(s.i16(0x16) - camera_y * 32);
        if (x - 48 >= -96 && y - 184 >= -188 && x - 48 < (width + 4)*32 && y - 184 < (height + 6)*32) {
            const auto it = std::find_if(bank_variables.begin(), bank_variables.end(),
                                         [&](auto& v) { return v.first == s.u32(0x98); });
            if (it == bank_variables.end()) unknown_dispatch(0x42f508);
            x = std::int16_t(x + origin_x);
            y = std::int16_t(y + origin_y);
            queue.animation7(it->second, s.i16(0x30), x - 48, y - 184);
        }
        // 0x42f513 uses the already adjusted coordinates if drawn.
        x = (x - 48) >> 5;
        y = (y - 184) >> 5;
        if (x > -4 && y > -6 && x < width && y < height)
            mark_rectangle(x + camera_x, y + camera_y, 4, 6);
        break;
    }
    case 0x42ecd0: case 0x42edd0: {
        const bool flash = s.u32(0xa0) == 0x42edd0;
        const int x = std::int16_t(s.i16(0x12) - 32*camera_x);
        const int y = std::int16_t(s.i16(0x16) - 32*camera_y);
        const int lower = flash ? -64 : -32, margin = flash ? 3 : 1;
        if (x >= lower && y >= lower && x < (width + margin)*32 && y < (height + margin)*32) {
            const auto bank = std::find_if(bank_variables.begin(), bank_variables.end(),
                                           [&](auto entry) { return entry.first == s.u32(0x98); });
            if (bank == bank_variables.end()) unknown_dispatch(flash ? 0x42ee81 : 0x42ed83);
            if (flash) {
                auto place = [&](int dx, int dy) {
                    auto write = players == 3 ? &DrawQueue::animation7 : &DrawQueue::animation;
                    (queue.*write)(bank->second, s.i16(0x30), x + origin_x + dx - 32, y + origin_y + dy - 32);
                };
                place(0, 0);
                place(-128, 0);
                place(128, 0);
                place(0, 128);
                place(0, 128); // repeated at 0x42ef08 and 0x42ef8e
            } else {
                const int dx = x + origin_x - 10, dy = y + origin_y - 10;
                queue.animation(bank->second, s.i16(0x5a), dx, dy);
                queue.animation4(bank->second, s.i16(0x5a), dx + s.i16(0x5e), dy + s.i16(0x5e));
            }
        }
        if (flash) release(index);
        break;
    }
    case 0x42f0c0: release(index); break;
    case 0x42f570:
        if (!frame) unknown_dispatch(0x42f570);
        beam(*frame, index, queue);
        break;
    case 0x430340: {
        const int x = s.i16(0x12) - 32*camera_x, y = s.i16(0x16) - 32*camera_y;
        if (x < -32 || y < -32 || x >= (width + 1)*32 || y >= (height + 1)*32) return;
        if (!frame) unknown_dispatch(0x430340);
        const auto& p = frame->panels;
        const std::array banks{p.ctfblue_839310, p.ctfblue, p.ctfred, p.ctfgreen,
                               p.ctfyel, p.ctfblack, p.ctfwhite, p.ctfblue_83932c};
        queue.animation(std::uint32_t(banks.at(s.u32(0))), s.i16(0x30), x + origin_x - 14, y + origin_y - 30);
        break;
    }
    case 0x42f2e0: {
        int x = s.i16(0x12) - 32 * camera_x - 20, y = s.i16(0x16) - 32 * camera_y - 5;
        if (x < 4 || y < 4 || x >= (width - 2) * 32 || y >= (height - 1) * 32) return;
        if (!frame) unknown_dispatch(0x42f3c4);
        x += origin_x;
        y += origin_y;
        int life = s.i32(0x88), reward = s.i32(0x5c);
        if (life < 31) x += (15 - life / 2) * 1024;
        if (life >= 269) x += ((life - 269) / 2) * 1024;
        const auto& step = frame->step;
        if (reward >= 0 && reward <= 12) {
            auto label = std::span(tables.reward_labels.bytes).subspan((12 - reward) * 8, 8);
            queue.text(step.fonts, label, step.bank_6683e0, x, y);
        }
        if (reward == 999) {
            static constexpr std::uint8_t rank[]{'r', 'a', 'n', 'k', 0};
            queue.text(step.fonts, rank, step.bank_6683e0, x, y);
        }
        if (reward >= 500 && reward <= 550) {
            const auto& row = frame->text.rows.at(reward < 525 ? reward - 289 : reward - 123);
            std::span<const std::uint8_t> label{reinterpret_cast<const std::uint8_t*>(row.data()), row.size()};
            queue.text(step.fonts, label, step.bank_66cdb8, x + 20 - text_width(step.fonts, label) / 2, y + 5000);
        }
        break;
    }
    case 0x42e390: case 0x42e3b0: case 0x42eb70: case 0x430290: case 0x42f010:
        if (!frame) unknown_dispatch(s.u32(0xa0));
        draw_shot(*frame, index, queue);
        break;
    case 0x42e870: {
        if (s.i32(0x58) >= 0) return;
        if (!frame) unknown_dispatch(0x42e870);
        const auto& p = frame->panels;
        int offset = s.i32(0x28) / 2;
        std::size_t bank;
        if (s.i32(4) >= 5 && s.i32(4) <= 10) {
            offset = 9;
            const std::size_t banks[]{p.frag1, p.frag2, p.frag3, p.frag4,
                                        p.frag1a, p.frag2a, p.frag3a, p.frag4a};
            bank = banks[(s.u32(0x7c) & 3) + (s.i32(4) >= 8 ? 4 : 0)];
        } else {
            switch (s.u32(0x98)) {
            case 0x716650: bank = p.unitfr1; break;
            case 0x6df3d0: bank = p.unitfr2; break;
            case 0x80342c: bank = p.unitfr3; break;
            case 0x7ffe80: bank = p.unitfr4; break;
            case 0x773404: bank = p.unitfr5; break;
            default: unknown_dispatch(0x42e8b1);
            }
        }
        const int x = s.i16(0x12) - camera_x * 32, y = s.i16(0x16) - camera_y * 32;
        auto submit = [&](int row) {
            if (x >= -32 && row >= -32 && x < (width + 1) * 32 && row < (height + 1) * 32)
                queue.animation(bank, s.i16(0x30), x + origin_x - offset, row + origin_y - offset);
        };
        if (std::int16_t(players) > 2) submit(y); // 0x4938d0 ignores its fifth argument
        submit(y - (s.i32(0x5c) >> 13) - 1);
        break;
    }
    case 0x42ec20: {
        auto x = std::int16_t(s.i16(0x12) - camera_x * 32);
        auto y = std::int16_t(s.i16(0x16) - camera_y * 32);
        if (x < -32 || y < -32 || x >= (width + 1) * 32 || y >= (height + 1) * 32) return;
        const auto it = std::find_if(bank_variables.begin(), bank_variables.end(),
                                     [&](auto& v) { return v.first == s.u32(0x98); });
        if (it == bank_variables.end()) unknown_dispatch(0x42ecb5);
        queue.animation(it->second, s.i16(0x30), x + origin_x - 8, y + origin_y - 8);
        break;
    }
    case 0x4301a0: {
        field_4b652c = (field_4b652c + 1) & 3;
        const int x = s.i16(0x12) - camera_x * 32, y = s.i16(0x16) - camera_y * 32;
        if (x < -52 || y < -43 || x >= (width + 2) * 32 || y >= (height + 2) * 32) return;
        if (!frame) unknown_dispatch(0x430271);
        int image = s.i32(0x30);
        if (s.i32(0x5c) == 1) image += 56 + 24 * s.i32(0x58);
        if (s.i32(0x5c) == 2) image += 14 * s.i32(0x58);
        queue.animation(frame->panels.burn, image, x + origin_x - 26, y + origin_y - 18);
        break;
    }
    case 0x430120: {
        const int x = s.i16(0x12) - camera_x * 32, y = s.i16(0x16) - camera_y * 32;
        if (x >= 0 && y >= 0 && x < width * 32 && y < height * 32) queue.pixel(x, y, 0x84);
        break;
    }
    case 0x42e130: draw_type29(s, queue); break;
    case 0x42e780: draw_type4(s); break;
    case 0x42ea20: break; // RET
    case 0x42ea30: draw_type13(s, queue, players); break;
    case 0x42fac0: case 0x42fda0:
        if (!frame) unknown_dispatch(s.u32(0xa0));
        draw_projectile(*frame, index, queue);
        break;
    case 0x42f150: draw_type27(s, queue); break;
    default: unknown_dispatch(s.u32(0xa0));
    }
}

// 0x42ea30, for types 13 and 26. Type 26 (smoke) stops after the
// bounds test; type 13 draws from the bank its +0x98 points at.
void ObjectWorld::draw_type13(const Object& s, DrawQueue& queue, std::uint16_t players) {
    auto x = std::int16_t((s.i32(0x10) >> 16) - std::int16_t(camera_x << 5));
    auto y = std::int16_t((s.i32(0x14) >> 16) - (s.i32(0x5c) >> 13));
    y = std::int16_t(y - std::int16_t(camera_y << 5) - 1);
    auto frame = s.i32(0x30);
    if (s.i32(4) == 26 && frame < 4) frame = 4;
    if (x < -32 || y < -32 || (width + 1) * 32 <= x || (height + 1) * 32 <= y) return;
    x = std::int16_t(x + origin_x);
    y = std::int16_t(y + origin_y);
    if (s.i32(4) == 26) return;
    const auto found = std::find_if(bank_variables.begin(), bank_variables.end(),
                                    [&](const auto& entry) { return entry.first == s.u32(0x98); });
    if (found == bank_variables.end()) {
        char message[64];
        std::snprintf(message, sizeof message, "Unknown bank variable 0x%06x at 0x42eb0d", unsigned(s.u32(0x98)));
        throw std::runtime_error(message);
    }
    const auto bank = found->second;
    if (std::int16_t(mission.terrain) == 3)
        queue.animation(bank, std::int16_t(frame), std::int16_t(x - 22), std::int16_t(y - 17)); // 0x493970
    else if (std::int16_t(players) < 2)
        queue.animation(bank, std::int16_t(frame), std::int16_t(x - 6), std::int16_t(y - 10));
    else
        queue.animation7(bank, std::int16_t(frame), std::int16_t(x - 6), std::int16_t(y - 10)); // 0x4939c0
}

// 0x42f150, for the power-up (type 27): +0x90 & 3 picks the bank
// variable (1: 0x78fdd0, 2: 0x79fde0, otherwise 0x71b320); frame 3 is
// queued as command type 4 (0x493790), then the +0x30 frame (0x493970).
void ObjectWorld::draw_type27(const Object& s, DrawQueue& queue) {
    auto x = std::int16_t((s.i32(0x10) >> 16) - std::int16_t(camera_x << 5));
    auto y = std::int16_t((s.i32(0x14) >> 16) - std::int16_t(camera_y << 5));
    if (x < -32 || y < -32 || (width + 1) * 32 <= x || (height + 1) * 32 <= y) return;
    x = std::int16_t(x + origin_x);
    y = std::int16_t(y + origin_y);
    const auto pick = s.u32(0x90) & 3;
    const std::uint32_t variable = pick == 1 ? 0x78fdd0 : pick == 2 ? 0x79fde0 : 0x71b320;
    const auto found = std::find_if(bank_variables.begin(), bank_variables.end(),
                                    [&](const auto& entry) { return entry.first == variable; });
    if (found == bank_variables.end()) {
        char message[64];
        std::snprintf(message, sizeof message, "Unknown bank variable 0x%06x at 0x42f150", unsigned(variable));
        throw std::runtime_error(message);
    }
    y = std::int16_t(y - 16);
    x = std::int16_t(x - 22);
    queue.animation4(found->second, 3, x, y);
    queue.animation(found->second, std::int16_t(s.i32(0x30)), x, y);
}

// 0x42e130. The null animation path creates an extra object on the
// first draw. The new entry did not participate in this frame's sort.
void ObjectWorld::draw_type29(Object& s, DrawQueue& queue) {
    if (s.i32(0x88) > 0) return;
    int x = s.i32(0x10) >> 16, y = s.i32(0x14) >> 16;
    if (!animation_4afbe4) {
        if (!s.i32(0x30)) create(11, 1, x, y);
        s.set32(0x30, s.u32(0x30) + 2);
        return;
    }
    int left = std::int16_t(x - (camera_x + 10) * 32);
    int top = std::int16_t(y - (camera_y + 8) * 32);
    if (left < -640 || left > 640 || top < -500 || top > 512) {
        s.set32(0x30, s.u32(0x30) + 1);
        return;
    }
    if (s.i32(0x30) >= 71) return;
    queue.animation(animation_4afbe4, s.i32(0x30), left, top);
    s.set32(0x30, s.u32(0x30) + 1);
    for (int dx = 0; dx < 640; dx += 32) {
        for (int dy = 0; dy < 512; dy += 32) {
            int a = ((left + dx) >> 5) + camera_x;
            int b = ((top + dy) >> 5) + camera_y;
            if (a >= 0 && a < 128 && b >= 0 && b < 128)
                mission.grids.grid_668cf0[a * 128 + b] = 2;
        }
    }
}

// 0x42e780. Screen offsets apply only inside the extended bounds.
// Both branches invalidate a rectangle, including offscreen objects.
void ObjectWorld::draw_type4(const Object& s) {
    auto x = std::int16_t((s.i32(0x10) >> 16) - camera_x * 32);
    auto y = std::int16_t((s.i32(0x14) >> 16) - camera_y * 32);
    if (x >= -92 && y >= -106 && x < (width + 4) * 32 && y < (height + 4) * 32) {
        x = std::int16_t(x + origin_x);
        y = std::int16_t(y + origin_y);
    }
    if (s.i32(0x40))
        mark_rectangle(((x - 16) >> 5) + camera_x, ((y - 60) >> 5) + camera_y - 1, 6, 7);
    else
        mark_rectangle(((x - 46) >> 5) + camera_x, ((y - 90) >> 5) + camera_y, 5, 5);
}
}
