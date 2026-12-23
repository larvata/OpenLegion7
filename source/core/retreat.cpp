#include "unit_update.hpp"
#include "fixed.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
namespace {
// 0x43c0c0 is called only from 0x45652f, with order 1, state 9,
// a stopped hull and the current cell in +0x5e8/+0x5ea.
struct Retreat {
    StepContext& c;
    Unit& u;
    int id, x, y, tx, ty;
    const Record<76>& rule;
    int depth{}; // 0x4dd300, shared across both sides of the search

    // Word steps at 0x4b6760 and identical dwords at 0x4b6780.
    static constexpr int dx[]{0, 1, 1, 1, 0, -1, -1, -1};
    static constexpr int dy[]{-1, -1, 0, 1, 1, 1, 0, -1};

    int direction(int a, int b) const {
        const int n = std::clamp(tx - a, -1, 1) + 3 * std::clamp(ty - b, -1, 1) + 4;
        return c.world.tables.direction_4b5ed0.i16(2 * n);
    }

    bool clear(int a, int b) const {
        const unsigned cell = a * 128 + b;
        if (cell >= c.s.grid_8352f0.size()) throw std::runtime_error("Retreat outside 0x8352f0 at 0x43cce0");
        if (c.s.grid_8352f0[cell] != 1) return false;
        const int other = c.world.mission.grids.coordinate_types[cell] - 1;
        if (other == id || other == -1) return true;
        if (unsigned(other) >= c.world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x43cd30");
        const auto& v = c.world.units[other];
        return v.i16(0) != u.i16(0) && rule.i16(0x1c) && !c.world.tables.units.at(v.u16(2)).i16(0x1c);
    }

    // 0x43d000. Each blocked side recurses from the previous cell.
    // 0x4dd300 isn't restored on return. A tie selects the minus side.
    int detour(int a, int b, int dir, int level) {
        depth = level;
        int plus = (dir + 1) & 7, minus = (dir - 1) & 7;
        int ax = a + dx[plus], ay = b + dy[plus], bx = a + dx[minus], by = b + dy[minus];
        auto step = [&](int& px, int& py, int& d) {
            if (clear(px, py)) {
                d = direction(px, py);
                px += dx[d];
                py += dy[d];
            } else {
                // 0x43d23f and 0x43d3a3 do not mask the updated
                // direction. The two adjacent dwords are read as steps.
                auto word = [](int slot) {
                    if (slot >= 0 && slot < 8) return dx[slot];
                    if (slot >= 8 && slot < 16) return dy[slot - 8];
                    constexpr int adjacent[]{65536, 65537, -65536, -1, -1, 65536, 65537, -65536};
                    if (slot >= -8 && slot < 24) return adjacent[slot & 7];
                    throw std::runtime_error("Unknown retreat direction at 0x43d216");
                };
                d += detour(px - word(d), py - word(d + 8), d, depth + 1);
            }
        };
        if (unsigned(ax) < 128 && unsigned(bx) < 128)
            for (int i = 0; i < 20 && depth <= 5; ++i) {
                if ((ax == tx && ay == ty) || (bx == tx && by == ty)) break;
                step(ax, ay, plus);
                step(bx, by, minus);
            }
        return distance(tx, ty, bx, by) > distance(tx, ty, ax, ay) ? 1 : -1;
    }

    bool wall(int a, int b) {
        if (c.s.grid_8352f0.at(a * 128 + b) != 4 || u.i16(0) <= std::int16_t(c.s.field_803c40)) return false;
        int found = -1;
        for (int i = 0; i <= std::int16_t(c.s.field_83a402); ++i) {
            if (unsigned(i) >= c.world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x43cdb4");
            const auto& r = c.world.buildings[i];
            if (r.i32(0) && r.i32(8) && r.i32(0) != u.i16(0) && r.i32(4) == 6 && r.i32(24) == a && r.i32(28) == b)
                found = i;
        }
        if (found == -1) return false;
        keep_vehicle_order(c, id, 2, found, -1, -1, -1);
        return true;
    }

    // 0x43cbac. Avoid the last twenty cells and remember each departure.
    void choose() {
        if (x == tx && y == ty) {
            u.set16(0x62, u.u16(0x64));
            u.set32(0x2c, 0);
            u.set32(0x30, 0);
            return;
        }
        int dir = direction(x, y);
        int previous = 1;
        for (int tries = 0; tries < 24; ++tries) {
            const int a = x + dx[dir], b = y + dy[dir];
            bool seen = false;
            for (int k = 0; k < 40; k += 2)
                if (u.i16(0x5ee + k) == a && u.i16(0x616 + k) == b) {
                    seen = true;
                    break;
                }
            if (seen) {
                if (previous == 1) dir = u.i16(0x5ec);
            } else if (clear(a, b)) {
                u.set16(0x5ec, dir);
                const auto k = u.u16(0x63e);
                if (k >= 20) throw std::runtime_error("Retreat history outside unit at 0x43cecc");
                u.set16(0x5ee + 2 * k, x);
                u.set16(0x616 + 2 * k, y);
                u.set16(0x63e, k == 19 ? 0 : k + 1);
                u.set16(0x5e8, a);
                u.set16(0x5ea, b);
                if (u.i16(0x640) > 0) u.set16(0x640, u.u16(0x640) - 1);
                face_cell(c.world.tables, u, a, b, false);
                return;
            } else if (wall(a, b)) return;
            previous = detour(x, y, dir, 0);
            dir = (dir + previous) & 7;
            if (!u.u16(0x640)) u.set16(0x640, 4);
        }
        u.set32(0x2c, 0);
        u.set32(0x30, 0);
        u.set16(0x62, 0);
        u.set16(0xd4, 0);
    }

    // 0x43c245. A hull turn with zero initial velocity delays movement
    // even if the last tick happens to finish the turn.
    void move() {
        const int speed = std::int32_t(rule.u32(0x24) + (std::uint32_t(u.i16(0xae)) << 13));
        const bool fast = speed >= 65536;
        const int dt = std::int16_t(c.s.field_6df0f8);
        const auto centered = [&] { return u.i16(0x1a) == 32*x + 16 && u.i16(0x1e) == 32*y + 16; };
        auto turn = [&](int at, int desired) {
            if (u.i16(at + 2) == desired || dt <= 0) return false;
            const auto rate = rule.i16(0x28);
            for (int k = 0; k < dt; ++k) {
                auto v = u.u32(at);
                const int error = int(((v >> 16) - desired + 32) & 63) - 32;
                if (at == 0x34 && rate == -1) v = std::uint32_t(desired) << 16;
                else {
                    const auto amount = rate == -1 ? 0x8000u >> fast
                        : std::uint32_t(rate) << (12 - int(fast) - int(at == 0x50));
                    if (error < 0) v += amount;
                    if (error > 0) v -= amount;
                }
                u.set32(at, v & 0x3ff000);
            }
            return true;
        };
        for (int pass = 0; pass <= int(fast) && !centered(); ++pass) {
            const auto angle = u.i16(0x44);
            bool turning = angle == -1;
            if (angle != -1) {
                if (!u.i16(0x70)) u.set32(0x54, angle);
                turning = turn(0x34, angle);
                turn(0x50, u.i32(0x54));
            }
            if (!turning || u.i32(0x2c) || u.i32(0x30)) {
                const int dir = cell_direction(c.world.tables, u, 32*x + 16, 32*y + 16);
                auto velocity = [&](unsigned at) {
                    const auto axis = c.world.tables.steps_4b9e48.i32(at + 4 * dir);
                    return std::int32_t((std::int64_t(axis) * speed) >> 16) >> fast;
                };
                u.set32(0x2c, velocity(0));
                u.set32(0x30, velocity(32));
            }
            auto& tick = c.step.field_6dd174;
            for (tick = 0; tick < dt; ++tick) {
                u.set32(0x18, u.u32(0x18) + u.u32(0x2c));
                u.set32(0x1c, u.u32(0x1c) + u.u32(0x30));
                if (centered()) break;
                u.set16(0x70, 0);
            }
        }
        if (!centered()) return;
        if (u.i16(0x64) == 1 && x == tx && y == ty) {
            u.set32(0x2c, 0);
            u.set32(0x30, 0);
            return;
        }
        if (u.i16(0x64) == 2 || u.i16(0x64) == 3) {
            auto d = distance(tx * 32, ty * 32, u.i16(0x1a), u.i16(0x1e));
            if (u.i16(0x46) != -1) {
                const auto& b = c.world.buildings[u.u16(0x46)];
                d = std::int16_t(d - std::int32_t(b.u32(0x20) + b.u32(0x24)) / 4);
            }
            if (u.i16(0x92) >= d) {
                u.set32(0x2c, 0);
                u.set32(0x30, 0);
                return;
            }
        }
        choose();
    }
};
}

void retreat(StepContext& c, std::int16_t id) {
    auto& u = c.world.units[id];
    const int tx = u.i16(0x6a), ty = u.i16(0x6c);
    if (unsigned(tx) >= 128 || unsigned(ty) >= 128) {
        u.set16(0x64, 7);
        return;
    }
    Retreat action{c, u, id, u.i16(0x5e8), u.i16(0x5ea), tx, ty, c.world.tables.units.at(u.u16(2))};
    if (u.u16(0x642)) action.move();
    else {
        u.set16(0x642, 1);
        action.choose();
    }
}
}
