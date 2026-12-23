#include "unit_update.hpp"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace legion {
namespace {
// Common flight arithmetic in 0x452f30 (ore carriers) and 0x457740
// (air transport). +0x34 and +0x38 are 16.16 facing and height.
struct Carrier {
    StepContext& c;
    MissionStart& s;
    ObjectWorld& w;
    Unit& u;
    int id;
    std::int16_t dt;
    std::uint16_t& tick;

    int x() const { return u.i16(0x1a); }
    int y() const { return u.i16(0x1e); }
    int dx() const { return u.i16(0x40) - x(); }
    int dy() const { return u.i16(0x42) - y(); }
    int direction() const { return w.tables.direction(std::int16_t(dx()), std::int16_t(-2*dy())) >> 10; }
    bool close(int limit) const {
        auto absolute = [](int value) { return std::int16_t(std::abs(int(std::int16_t(value)))); };
        return absolute(dx()) < limit && absolute(dy()) < limit;
    }

    int error(int wanted) const { return ((u.i16(0x36) - wanted + 32) & 63) - 32; }
    int turn(int wanted, bool snap) {
        const int difference = error(wanted);
        if (difference) {
            u.set32(0x34, u.u32(0x34) + (difference < 0 ? 0x8000 : -0x8000));
            if (snap && (difference < 0 ? error(wanted) >= 0 : error(wanted) <= 0))
                u.set32(0x34, std::uint32_t(wanted) << 16);
        }
        u.set32(0x34, u.u32(0x34) & 0x3ff000);
        return difference;
    }

    void fly(int wanted) {
        u.set16(0x44, wanted);
        int divisor = 1;
        if (u.i16(0x36) != wanted && std::abs(turn(wanted, false)) > 2) divisor = 4;
        const int at = u.i16(0x36) * 16;
        u.set32(0x2c, w.tables.sine.i32(at) / divisor);
        u.set32(0x30, -(w.tables.cosine.i32(at) / divisor));
        u.set32(0x18, u.u32(0x18) + u.u32(0x2c));
        u.set32(0x1c, u.u32(0x1c) + u.u32(0x30));
    }

    void stop() {
        u.set32(0x2c, 0);
        u.set32(0x30, 0);
    }

    int lift() const { return std::int32_t(u.u32(0x38) & 0xffff00ff) >> 8; }
    void rise() { u.set32(0x38, u.u32(0x38) + std::uint32_t(0xa00 - lift()) * dt); }
    bool approach(int step) {
        bool moving = false;
        for (int off : {0x18, 0x1c}) {
            const int to = u.i16(0x40 + (off - 0x18) / 2);
            if (to < u.i16(off + 2)) {
                moving = true;
                u.set32(off, u.u32(off) - step);
            }
            if (to > u.i16(off + 2)) {
                moving = true;
                u.set32(off, u.u32(off) + step);
            }
        }
        return moving;
    }

    // 0x457740. Passengers receive the position before the hull moves.
    void transport() {
        if (u.i16(0x64) == 7) u.set16(0x62, 0);
        for (int off = 0xb2; off < 0xba; off += 2) {
            const int passenger = u.i16(off);
            if (passenger == -1) continue;
            if (unsigned(passenger) >= w.units.size()) throw std::runtime_error("Passenger outside 0x67fe10 at 0x4577a0");
            auto& p = w.units[passenger];
            p.set16(0xc2, 1);
            p.set32(0x18, u.u32(0x18));
            p.set32(0x1c, u.u32(0x1c));
            p.set32(0x38, std::max(0, std::int32_t(u.u32(0x38) - 2)));
        }
        switch (u.i16(0x62)) {
        case 0:
            u.set16(0x64, 0);
            if (u.i16(0x3a) > 2) {
                const int rate = (std::max(1, u.i16(0x3a) - 6) + 4) << 8;
                u.set32(0x38, u.u32(0x38) - std::uint32_t(rate) * dt);
            }
            break;
        case 1:
            if (u.i16(0x3a) < 6) return rise();
            for (tick = 0; std::int16_t(tick) < dt; ++tick) {
                fly(direction());
                if (std::abs(dx()) < 4 && std::abs(dy()) < 4) {
                    u.set16(0x62, 0);
                    return;
                }
            }
            break;
        case 2:
            for (int off = 0xb2; off < 0xba; off += 2)
                if (u.i16(off) == -1) return;
            u.set16(0x62, 0);
            break;
        }
    }

    Building& building(int index) {
        if (unsigned(index) >= w.buildings.size()) throw std::runtime_error("Carrier target outside 0x805df0 at 0x453820");
        return w.buildings[index];
    }

    bool occupied(int index, bool mine) const {
        for (int j = 0; j <= std::int16_t(s.field_6e5b38); ++j) {
            const auto& v = w.units[j];
            if (j == id || v.u16(0) != u.u16(0) || v.i16(0x46) != index) continue;
            // 0x453706 requires active units. 0x45308e and 0x453f12
            // still reserve the refinery for an inactive carrier.
            if (mine && (!v.u16(0) || !v.u16(12))) continue;
            if (v.u16(2) <= 1) return true;
        }
        return false;
    }

    // 0x452fdb and 0x453e54 search for the first usable refinery.
    // 0x453673 searches mines on a different clock.
    void search(bool mine, bool loaded = false) {
        const auto clock = mine ? w.field_6df3b0 : s.field_8351d0;
        if ((clock ^ id) & 7) return;
        const int load = w.tables.buildings[3].i16(0x1e);
        for (int j = 0; j <= std::int16_t(s.field_83a402); ++j) {
            const auto& b = building(j);
            if (b.i32(0) != u.i16(0) || !b.u32(8) || b.i32(4) != (mine ? 3 : 4)) continue;
            if (mine) {
                if (b.i32(0xa0) < load) continue;
            } else if (b.i32(0x68) == 1 || b.u32(0x6c) ||
                       std::int32_t(b.u32(0xa0) + load) > w.tables.buildings[4].i16(0x1e)) continue;
            if (occupied(j, mine)) continue;
            const bool alternate = b.i32(0x10) == 1;
            const int left = mine ? (alternate ? 54 : 22) : (alternate ? 88 : loaded ? 48 : 56);
            if (mine) u.set16(0x66, 0);
            if (s.field_4aee00 == 1)
                order_vehicle(c, id, mine ? 11 : 13, j, -1, b.i16(0x18)*32 + left,
                              (b.i16(0x1c) + b.i16(0x24))*32 + 15);
            if (!mine) u.set16(0x66, 0);
            return;
        }
    }

    // 0x45318a. The test at 0x453264 requires the other unit's type
    // to equal both 0 and 1, so the first active type 20 always wins.
    void wait_for_mine() {
        if (u.i16(2) != 1) {
            if (!u.u16(0x64)) {
                u.set16(0x46, 0xffff);
                int base = -1, tx = std::int16_t(4096 - x()) > x() ? -96 : 4192, ty = y();
                for (int j = 0; j <= std::int16_t(s.field_83a402); ++j) {
                    const auto& b = building(j);
                    if (!b.u32(8) || b.i32(0) != u.i16(0) || b.i32(4) != 20) continue;
                    base = j;
                    tx = (b.i16(0x18) + 1)*32;
                    ty = (b.i16(0x1c) + 1)*32;
                    break;
                }
                if (s.field_4aee00 == 1) order_vehicle(c, id, 10, base, -1, tx, ty);
            } else {
                const int dest = u.i16(0x46);
                if (dest != -1 && (!building(dest).u32(0) || !building(dest).u32(8))) {
                    u.set16(0x62, 0);
                    return;
                }
                for (tick = 0; std::int16_t(tick) < dt; ++tick) {
                    const int angle = direction();
                    u.set16(0x44, angle);
                    if (close(4)) {
                        if (u.i16(0x36) != 32) turn(32, false);
                        else {
                            if (u.i32(0x38) > 0x4000) u.set32(0x38, u.u32(0x38) - 0x1000);
                            approach(0x10000);
                            stop();
                        }
                    } else if (u.i16(0x3a) < 6) {
                        rise();
                        stop();
                    } else fly(angle);
                }
            }
        }
        search(true);
    }

    // 0x453802 / 0x454002. Type 1 temporarily runs a ground order.
    // Save only the words restored by 0x453942 and 0x454135.
    void travel(bool mine) {
        if (u.u16(2) == 1) {
            if (close(64)) {
                u.set16(0x44, (direction() + 32) & 63);
                u.set16(0x62, mine ? 12 : 14);
                if (mine) u.set16(0x66, 0);
                u.set16(0xa8, 0);
                return;
            }
            const auto order = u.u16(0x62), resume = u.u16(0x64), target = u.u16(0x46);
            if (!u.u16(0x66)) u.set16(0x66, 1);
            u.set16(0x62, u.u16(0x66));
            u.set16(0x64, 0);
            u.set16(0x46, 0xffff);
            u.set16(0x90, 0);
            update_ground_unit(c, id);
            u.set16(0x66, u.u16(0x62));
            u.set16(0x62, order);
            u.set16(0x64, resume);
            u.set16(0x46, target);
            return;
        }
        if (u.i16(0x3a) < 6) {
            rise();
            if (!mine) stop();
            return;
        }
        for (tick = 0; std::int16_t(tick) < dt; ++tick) {
            fly(direction());
            if (close(4)) {
                u.set16(0x44, mine ? 40 : 30);
                u.set16(0x62, mine ? 12 : 14);
                if (mine) u.set16(0xa8, 0);
                return;
            }
        }
    }

    // 0x453b6f / 0x454389. A tick that finishes turning does not
    // descend. A tick that finishes descending cannot transfer ore.
    void dock(Building& b, bool mine) {
        tick = 0;
        if (!mine && dt <= 0) return;
        while (std::int16_t(tick) < dt) {
            if (u.i16(0x36) != u.i16(0x44)) turn(u.i16(0x44), true);
            else {
                const bool descending = u.i32(0x38) > 0x4000;
                if (descending) u.set32(0x38, u.u32(0x38) - lift() - 0x400);
                const bool ground = u.i16(2) == 1;
                if (ground) u.set16(0x44, (direction() + 32) & 63);
                if (!approach(ground ? 0xc000 : 0x10000) && !descending) break;
            }
            ++tick;
            if (std::int16_t(tick) >= dt) return;
        }
        if (!mine) {
            const auto cargo = u.i16(0xc4);
            u.set16(0xc4, 0);
            u.set16(0x62, 0);
            u.set16(0x66, 0);
            u.set16(0x46, 0xffff);
            b.set32(0xa0, b.u32(0xa0) + cargo);
            b.set32(0x6c, 120);
            return;
        }
        if (u.i16(0xa8) < 20) {
            u.set16(0xa8, u.u16(0xa8) + dt);
            return;
        }
        if (b.u32(0xa0) && !u.u16(0xc4)) u.set16(0xc4, b.u16(0xa0));
        b.set32(0xa0, 0);
        w.mark_rectangle(b.i16(0x18), b.i16(0x1c), b.i16(0x20), b.i16(0x24));
        search(false, true);
    }

    // 0x454654, indexed by order. Other orders run the shared routine
    // directly or turn into a move before the call at 0x45317a.
    void ore() {
        switch (u.i16(0x62)) {
        case 0:
            u.set16(0x46, 0xffff);
            u.set16(0x48, 0xffff);
            u.set16(0x66, 0);
            if (u.u16(0xc4)) return search(false);
            if (s.field_4aee00 == 1) order_vehicle(c, id, 10, -1, -1, -1, -1);
            u.set16(0x66, 0);
            return;
        case 2: case 3: case 7:
            u.set16(0x62, 1);
            u.set16(0x64, 0);
            [[fallthrough]];
        case 1: case 5: case 6:
            return update_ground_unit(c, id);
        case 10: return wait_for_mine();
        case 11: case 12: case 13: case 14: {
            const int target = u.i16(0x46);
            if (target == -1 || !building(target).u32(0) || !building(target).u32(8)) {
                u.set16(0x62, 0);
                return;
            }
            const int order = u.i16(0x62);
            if (order & 1) return travel(order == 11);
            return dock(building(target), order == 12);
        }
        }
    }
};
}

void update_carrier(StepContext& c, std::int16_t id) {
    auto& u = c.world.units[id];
    u.set16(0x8c, 1);
    u.set32(0x64c, 0);
    u.set32(0x648, 0);
    Carrier carrier{c, c.s, c.world, u, id, std::int16_t(c.s.field_6df0f8), c.step.field_6dd174};
    if (u.u32(0xc8) == 0x457740) carrier.transport();
    else carrier.ore();
}
}
