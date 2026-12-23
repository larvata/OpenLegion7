#include "unit_update.hpp"
#include "fixed.hpp"

namespace legion {
namespace {
// 0x44e8d0. The aim point for chasing a building is distributed across
// its footprint. The route itself still targets the stored cell.
struct Motion {
    StepContext& c;
    Unit& u;
    std::int16_t id;
    const Record<76>& rule;
    std::int16_t target_x, target_y;
    int speed;
    bool fast;
    int x{}, y{}, cursor{}, error{};

    Motion(StepContext& context, std::int16_t slot)
        : c(context), u(c.world.units[std::size_t(slot)]), id(slot),
          rule(c.world.tables.units.at(u.u16(2))),
          target_x(u.i16(0x40)), target_y(u.i16(0x42)),
          speed(std::int32_t(rule.u32(0x24) + (std::uint32_t(u.i16(0xae)) << 13))),
          fast(speed >= 65536) {
        if (u.i16(0x46) != -1) {
            target_x = target_y = -1;
            const auto k = u.u16(0x46);
            if (k >= c.world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x44e929");
            const auto& b = c.world.buildings[k];
            if (b.i32(0) && b.i32(8)) {
                auto aim = [](int pos, int size, int salt) {
                    const auto width = size * 32;
                    return std::int16_t(pos * 32 + salt % ((width - 16) / 2) + (16 - width) / 4 + width / 2);
                };
                target_x = aim(b.i32(24), b.i32(32), k + id * 4);
                target_y = aim(b.i32(28), b.i32(36), k + id * 4 + u.i16(2));
            }
        }
        if (u.i16(0x48) != -1) {
            target_x = target_y = -1;
            const auto k = u.u16(0x48);
            if (k >= c.world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x44ea10");
            const auto& v = c.world.units[k];
            if (v.i16(0) && v.i16(12)) {
                target_x = std::int16_t((v.u16(0x1a) & 0xffe0) + 16);
                target_y = std::int16_t((v.u16(0x1e) & 0xffe0) + 16);
            }
        }
    }

    void release() { release_unit_slot(c.s, u, "Search row outside 0x6e75c0 at 0x44eac3"); }

    void stop() {
        u.set32(0x2c, 0);
        u.set32(0x30, 0);
    }

    void resume() {
        u.set16(0x62, u.u16(0x64));
        stop();
        u.set16(0xd4, 0);
        release();
    }

    void retry() {
        u.set16(0xd0, 0);
        u.set16(0xd4, 0);
        stop();
        release();
        u.set16(0x62, 5);
    }

    // Additional per-waypoint words begin at +0x5b8, so a long route
    // at 0x44ecfb can address the next unit record.
    int path_word(int offset) const {
        const auto at = std::size_t(id * 0x6d0 + offset + 2 * cursor);
        if (at / 0x6d0 >= c.world.units.size()) throw std::runtime_error("Path word outside 0x67fe10 at 0x44ecfb");
        return c.world.units[at / 0x6d0].i16(at % 0x6d0);
    }

    void store_waypoint() {
        u.set16(0xf8, cursor);
        u.set16(0xe2, x);
        u.set16(0xe4, y);
        u.set16(0xf6, error);
    }

    int occupant(int a, int b, bool require_team) const {
        const int k = c.world.mission.grids.coordinate_types.at(std::size_t(a * 128 + b)) - 1;
        if (k == id || k < 0) return -1;
        if (std::size_t(k) >= c.world.units.size()) throw std::runtime_error("Occupant outside 0x67fe10 at 0x44ec0f");
        const auto& v = c.world.units[std::size_t(k)];
        if ((!require_team || v.i16(0)) && v.u16(0) != u.u16(0) && rule.i16(0x1c) &&
            !c.world.tables.units.at(v.u16(2)).i16(0x1c)) return -1;
        return k;
    }

    bool walkable(int a, int b) const {
        const auto kind = c.s.grid_8352f0.at(std::size_t(a * 128 + b));
        return kind == 1 || kind == 2;
    }

    void wall() {
        resume();
        if (c.s.grid_8352f0.at(std::size_t(x * 128 + y)) != 4) return;
        int found = -1;
        for (int i = 0; i <= std::int16_t(c.s.field_83a402); ++i) {
            if (std::size_t(i) >= c.world.buildings.size()) throw std::runtime_error("Wall outside 0x805df0 at 0x44f806");
            const auto& b = c.world.buildings[std::size_t(i)];
            if (b.i32(0) && b.i32(8) && b.i32(0) != u.i16(0) && b.i32(4) == 6 && b.i32(24) == x && b.i32(28) == y)
                found = i;
        }
        if (found != -1 && u.i16(0) > std::int16_t(c.s.field_803c40))
            keep_vehicle_order(c, id, 2, std::int16_t(found), -1, -1, -1);
    }

    // 0x44eff4, 0x44f108. The turret turns half as fast. A turn rate
    // of -1 snaps the hull, but generally still rotates the turret.
    bool turn(unsigned at, int angle) {
        if ((u.i32(at) >> 16) == angle) return false;
        const auto dt = std::int16_t(c.s.field_6df0f8);
        c.step.field_6dd174 = std::uint16_t(std::max(0, int(dt)));
        const int rate = rule.i16(0x28);
        for (int k = 0; k < dt; ++k) {
            auto v = u.u32(at);
            const int delta = int(((v >> 16) - std::uint32_t(angle) + 32) & 63) - 32;
            if (rate == -1 && (at == 0x34 || u.i16(2) == 19)) v = std::uint32_t(angle) << 16;
            else {
                const auto increment = rate == -1 ? 0x8000u >> fast
                    : std::uint32_t(rate) << (12 - int(fast) - int(at == 0x50));
                if (delta < 0) v += increment;
                if (delta > 0) v -= increment;
            }
            u.set32(at, v & 0x3ff000);
        }
        return dt > 0;
    }

    void steer() {
        auto toward = [&] { return cell_direction(c.world.tables, u, x * 32 + 16, y * 32 + 16); };
        if (u.i16(0x44) == -1) {
            const auto dir = toward();
            if (dir != -1) u.set16(0x44, dir * 8);
        }
        const bool turning = turn(0x34, u.i16(0x44));
        turn(0x50, u.i32(0x54));
        if (turning && !u.i32(0x2c) && !u.i32(0x30)) return;
        const int dir = toward();
        const int facing = dir == -1 ? u.i16(0x36) : dir * 8;
        // 0x4af638 and 0x4af658 are the same two vectors of eight
        // signed dwords as 0x4b9e48 and 0x4b9e68. IMUL at 0x4463a0
        // retains bits 16..47, then the second pass flag halves them.
        const auto offset = unsigned((facing & -7) >> 1);
        auto velocity = [&](unsigned at) {
            const auto axis = c.world.tables.steps_4b9e48.i32(at);
            return std::uint32_t(std::int32_t((std::int64_t(axis) * speed) >> 16) >> fast);
        };
        u.set32(0x2c, velocity(offset));
        u.set32(0x30, velocity(offset + 32));
        u.set16(0x44, facing);
    }

    // 0x44f468. The temporary target is restored even though the
    // attack routine may have changed other order fields.
    void fire_while_moving() {
        if (u.i16(0x62) == 3) return;
        u.set16(0x70, 0);
        const auto team = u.i16(0);
        const bool computer = team > std::int16_t(c.s.field_803c40);
        if (u.i16(0x6e) != 5 && u.i16(0x6e) != 8 && !computer) return;
        if (!rule.i16(0x1c)) return;
        for (int i = 0; i <= std::int16_t(c.s.field_6e5b38); ++i) {
            if (std::size_t(i) >= c.world.units.size()) throw std::runtime_error("Target outside 0x67fe10 at 0x44f4c8");
            const auto& v = c.world.units[std::size_t(i)];
            const auto other = v.i16(0);
            if (!other || other == 99 || (computer && other >= 90) || !v.i16(12) || other == team || i == id) continue;
            if (v.i16(0x654) >= 120 && !c.s.reset.counters_40f5f6[2][team & 7]) continue;
            if (distance(u.i16(0x1a), u.i16(0x1e), v.i16(0x1a), v.i16(0x1e)) >= u.i16(0x92)) continue;
            const auto saved = u.u16(0x48);
            u.set16(0x70, 1);
            u.set16(0x48, i);
            fire_weapon(c, id, std::int16_t((v.i16(0x1a) & ~31) + 16), std::int16_t((v.i16(0x1e) & ~31) + 16));
            u.set16(0x48, saved);
            break;
        }
        u.set16(0x70, 0);
    }

    void reached() {
        u.set16(0x5bc, 0);
        u.set16(0x8c, 1);
        u.set16(0xe2, x);
        u.set16(0xe4, y);
        if (!u.i16(0xd8)) {
            const int branch = error >= 0 ? 2 : 0;
            x += path_word(0x5b0 + branch);
            y += path_word(0x5b4 + branch);
            error += path_word(0x5ac + branch);
        } else {
            ++cursor;
            x = path_word(0xfa);
            y = path_word(0x352);
        }
        if (u.i16(0xe2) == x && u.i16(0xe4) == y) {
            u.set16(0x62, u.u16(0x64));
            stop();
            return;
        }
        store_waypoint();
        face_cell(c.world.tables, u, x, y, false);
        if (!u.i16(0x70)) u.set32(0x54, std::uint32_t(u.i16(0x44)));
        switch (u.i16(0x64)) {
        case 7:
            u.set16(0x62, 0);
            stop();
            break;
        case 1:
            // 0x44fb70 tests the next X itself, then current Y minus goal Y.
            if (x || (u.i32(0x1c) >> 21) != u.i16(0xe0)) break;
            if (u.i16(0xd0)) return retry();
            if (c.s.field_4aee00 == 1) order_vehicle(c, id, 666, -1, -1, u.i16(0x1a), u.i16(0x1e));
            break;
        case 2:
            if (!u.i16(0xd0)) {
                int range = distance(u.i16(0x1a), u.i16(0x1e), target_x, target_y);
                if (u.i16(0x46) != -1) {
                    const auto& b = c.world.buildings[u.u16(0x46)];
                    range -= std::int32_t(b.u32(0x20) + b.u32(0x24)) / 4;
                }
                if (u.i16(0x92) >= range) u.set16(0x62, 3);
            } else if ((u.i32(0x18) >> 21) == u.i16(0xde) && (u.i32(0x1c) >> 21) == u.i16(0xe0)) retry();
            break;
        }
    }

    // Only a fallthrough to 0x44f5e1 permits the second pass.
    bool advance() {
        release();
        u.set16(0x8c, 0);
        if ((u.u16(0xda) == u.u16(0xde) && u.u16(0xdc) == u.u16(0xe0)) || !u.i16(0xd4))
            u.set16(0x64, 7);
        if (u.i16(0x64) == 7) {
            stop();
            u.set16(0x62, 0);
            return false;
        }
        cursor = u.i16(0xf8);
        if (cursor >= u.i16(0x5aa)) {
            u.set16(0xd4, 0);
            u.set16(0x62, u.u16(0x64));
            if (u.i16(0x62) == 6) u.set16(0x64, 7);
            return true;
        }
        x = u.i16(0xe2);
        y = u.i16(0xe4);
        error = u.i16(0xf6);
        const int cx = u.i32(0x18) >> 21, cy = u.i32(0x1c) >> 21;
        const int slot = cx == x && cy == y ? -1 : occupant(x, y, true);
        if (slot >= 0) {
            const auto& other = c.world.units[std::size_t(slot)];
            if (!other.i16(0)) resume();
            else if (u.u16(0) != other.u16(0) && c.world.mission.terrain == 3)
                keep_vehicle_order(c, id, 3, -1, std::int16_t(slot), -1, -1);
            else if (!other.i32(0x2c) && !other.i32(0x30)) resume();
            else stop();
            return false;
        }
        if (!walkable(x, y)) {
            resume();
            return false;
        }
        if (path_word(0xfc) == x && path_word(0x354) == y && !u.i16(0x5bc)) {
            ++cursor;
            x = path_word(0xfa);
            y = path_word(0x352);
            error = path_word(0x5b8);
            store_waypoint();
            if (x == 9999) {
                resume();
                return false;
            }
            face_cell(c.world.tables, u, x, y, !u.i16(0x70));
            if (unsigned(x) >= 128 || unsigned(y) >= 128 || cursor > u.i16(0x5aa)) {
                resume();
                return false;
            }
            if (occupant(x, y, false) >= 0 || !walkable(x, y)) {
                wall();
                return false;
            }
        }
        if (!u.i16(0xd8)) {
            int delta = std::abs(u.i16(0x1a) - x * 32 - 16);
            if (!delta) delta = u.i16(0x1e) - y * 32 - 16;
            if (delta > 32 && (u.u16(0x1a) & 31) == 16 && (u.u16(0x1e) & 31) == 16) {
                if (occupant(cx, cy, false) >= 0 || !walkable(cx, cy)) {
                    retry();
                    return false;
                }
                if (!u.i16(0x70)) u.set32(0x54, (u.i16(0x44) + 32) & 63);
            }
        }
        steer();
        auto& ticks = c.step.field_6dd174;
        ticks = 0;
        const auto dt = std::int16_t(c.s.field_6df0f8);
        const auto tolerance = (speed >> 16) >> fast;
        while (std::int16_t(ticks) < dt) {
            if (std::abs(u.i16(0x1a) - x * 32 - 16) <= tolerance &&
                std::abs(u.i16(0x1e) - y * 32 - 16) <= tolerance) {
                reached();
                return false;
            }
            u.set32(0x18, u.u32(0x18) + u.u32(0x2c));
            u.set32(0x1c, u.u32(0x1c) + u.u32(0x30));
            fire_while_moving();
            ++ticks;
        }
        return true;
    }
};
}

void move_ground(StepContext& c, std::int16_t id) {
    Motion m(c, id);
    if (m.advance() && m.fast) m.advance();
}
}
