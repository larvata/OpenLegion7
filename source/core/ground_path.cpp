#include "unit_update.hpp"
#include "fixed.hpp"
#include <array>

namespace legion {
namespace {
// 0x4b66e0 / 0x4b6700. Ties in both scans keep the first entry.
constexpr int dx[]{0, 1, 0, -1, -1, 1, 1, -1};
constexpr int dy[]{-1, 0, 1, 0, -1, -1, 1, 1};

using SearchRow = Record<0x2ef4>;
constexpr unsigned cell_at(int i) { return 2 + 2 * i; }
constexpr unsigned score_at(int i) { return 0xbbc + 4 * i; }
constexpr unsigned cost_at(int i) { return 0x232c + 2 * i; }

std::uint16_t pack(int x, int y) { return std::uint16_t((y * 256) | x); }

int find(const SearchRow& p, int last, std::uint16_t key) {
    for (int i = 0; i <= last; ++i)
        if (p.u16(cell_at(i)) == key) return i;
    return -1;
}

int lowest_score(const SearchRow& p, int last, std::uint32_t limit) {
    int choice = -1;
    for (int i = 0; i <= last; ++i) {
        const auto score = p.u32(score_at(i));
        if (score < limit) {
            limit = score;
            choice = i;
        }
    }
    return choice;
}

void finish(Unit& u, SearchRow& p, std::uint16_t phase) {
    u.set16(0xd4, phase);
    p.set16(0, 0xffff);
    u.set16(0xd6, 0xffff);
}

// 0x439b4c. No parent pointers. Walk from the goal to the cheapest
// visited neighbour, then reverse the two arrays of words in place.
void trace_route(Unit& u, SearchRow& p) {
    const int last = p.i16(0);
    int i = find(p, last, pack(u.i16(0xde), u.i16(0xe0)));
    if (i < 0) return finish(u, p, 9999);
    u.set16(0x5aa, 0);
    u.set16(0xd8, 1);
    int n = 0;
    for (;;) {
        const int x = p.u16(cell_at(i)) & 255, y = p.u16(cell_at(i)) >> 8;
        u.set16(0xfa + 2 * n, x);
        u.set16(0x352 + 2 * n, y);
        u.set16(0x5aa, ++n);
        if (n >= 299) return finish(u, p, 9999);
        if (x == u.i16(0xda) && y == u.i16(0xdc)) break;
        int best = 30000;
        i = -1;
        for (int dir = 0; dir < 8; ++dir) {
            const int k = find(p, last, pack(x + dx[dir], y + dy[dir]));
            if (k >= 0 && p.u16(cost_at(k)) < best) {
                best = p.u16(cost_at(k));
                i = k;
            }
        }
        if (i < 0) return finish(u, p, 9999);
    }
    for (int a = 0, b = n - 1; a < b; ++a, --b) {
        for (const auto start : {0xfa, 0x352}) {
            const auto tmp = u.u16(start + 2 * a);
            u.set16(start + 2 * a, u.u16(start + 2 * b));
            u.set16(start + 2 * b, tmp);
        }
    }
    finish(u, p, 3);
}

struct Search {
    StepContext& c;
    std::int16_t id;
    Unit& u;
    SearchRow& p;
    const Building* building{};

    // 0x43a133. Moving occupants and units awaiting their own paths
    // yield the cell. An enemy on foot can be overrun by a vehicle.
    bool blocked(int x, int y) const {
        const auto at = unsigned(x * 128 + y);
        const auto& world = c.world;
        const int slot = world.mission.grids.coordinate_types[at] - 1;
        if (slot >= 0 && slot != id && slot != u.i16(0x48)) {
            if (std::size_t(slot) >= world.units.size())
                throw std::runtime_error("Occupant outside 0x67fe10 at 0x43a177");
            const auto& other = world.units[std::size_t(slot)];
            const bool overrun = other.u16(0) != u.u16(0) && world.tables.units.at(u.u16(2)).i16(0x1c) &&
                                 !world.tables.units.at(other.u16(2)).i16(0x1c);
            if (!overrun && !other.i32(0x2c) && !other.i32(0x30) && other.i16(0x62) != 5) return true;
        }
        if (c.s.grid_8352f0[at] != 1 &&
            !(building && unsigned(x) >= building->u32(0x18) && unsigned(y) >= building->u32(0x1c) &&
              unsigned(x) < building->u32(0x18) + building->u32(0x20) &&
              unsigned(y) < building->u32(0x1c) + building->u32(0x24))) return true;
        const auto tile = world.layers.t[2 * at] | world.layers.t[2 * at + 1] << 8;
        return (tile == 0x3e5 || tile == 0x3e6) && (c.s.grid_8464f0[at] & 15) == u.i16(0);
    }

    // 0x43a2b4. The score is a dword ordered unsigned, the accumulated
    // cost a word. The latter matters only when tracing the route back.
    void consider(int& last, int x, int y, std::uint32_t cost) {
        if (unsigned(x) >= 128 || unsigned(y) >= 128 || blocked(x, y)) return;
        if (find(p, last, pack(x, y)) != -1) return;
        ++last;
        p.set16(cell_at(last), pack(x, y));
        p.set32(score_at(last), std::uint32_t(distance(x, y, u.i16(0xde), u.i16(0xe0))));
        p.set16(cost_at(last), std::uint16_t(cost + 1));
        if (u.i16(0x6e) != 6 && u.i16(0x6e) != 9) return;
        const auto at = unsigned((x & ~1) * 64 + (y & ~1));
        for (int t = 1; t <= 6; ++t) {
            if (u.i16(0) == t) continue;
            const auto influence = c.s.field_78fde0.i16(t * 8192 + at);
            p.set16(cost_at(last), p.u16(cost_at(last)) + influence);
            p.set32(score_at(last), p.u32(score_at(last)) + 4u * std::uint32_t(influence));
        }
    }

    void accept(int x, int y) {
        u.set16(0xde, x);
        u.set16(0xe0, y);
        u.set16(0xd4, 666);
    }

    void cancel() {
        finish(u, p, 0);
        u.set16(0x62, 0);
    }

    void advance() {
        if (u.i16(0x46) != -1) {
            if (u.u16(0x46) >= c.world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x439e72");
            building = &c.world.buildings[u.u16(0x46)];
            if (!building->i32(0) || !building->i32(8)) return cancel();
        }
        if (u.i16(0x48) != -1) {
            if (u.u16(0x48) >= c.world.units.size()) throw std::runtime_error("Target outside 0x67fe10 at 0x439ee8");
            const auto& enemy = c.world.units[u.u16(0x48)];
            if (!enemy.i16(0) || !enemy.i16(12)) return cancel();
        }
        if (u.i16(2) != 1 && u.i16(0x40) != -1 && u.i16(0x42) != -1) {
            const auto at = std::size_t((u.i16(0x40) >> 5) * 128 + (u.i16(0x42) >> 5));
            if (c.s.grid_8352f0.at(at) != 1) return cancel();
        }
        for (int iteration = 0; iteration < 15; ++iteration) {
            int last = p.i16(0);
            const int x = p.u16(0x2ee4), y = p.u16(0x2ee6);
            const auto cost = p.u32(0x2eec);
            if (last >= 1492) {
                // 0x43a48e excludes the last entry and accepts closed scores.
                const int best = lowest_score(p, last - 1, 30020);
                if (best < 0) return finish(u, p, 9999);
                return accept(p.u16(cell_at(best)) & 255, p.u16(cell_at(best)) >> 8);
            }
            if (x == u.i16(0xde) && y == u.i16(0xe0)) return accept(x, y);
            if (u.i16(0x64) == 2) {
                int range = distance(x * 32, y * 32, u.i16(0xde) * 32, u.i16(0xe0) * 32);
                if (building) range -= std::int32_t(building->u32(0x20) + building->u32(0x24)) / 4;
                if (u.i16(0x92) > range) return accept(x, y);
            }
            for (int dir = 0; dir < 8; ++dir) consider(last, x + dx[dir], y + dy[dir], cost);
            p.set16(0, last);
            const int best = lowest_score(p, last, 29998);
            if (best < 0) return finish(u, p, 9999);
            p.set16(0x2ee4, p.u16(cell_at(best)) & 255);
            p.set16(0x2ee6, p.u16(cell_at(best)) >> 8);
            p.set16(0x2ee8, p.u16(score_at(best)));
            p.set32(0x2eec, p.u16(cost_at(best)));
            p.set32(score_at(best), 30010);
        }
    }
};
}

// 0x438fb0, 0x439a00. The row stays allocated until path reconstruction,
// cancellation or failure. Reuse leaves unused entries untouched.
void search_path(StepContext& c, std::int16_t id) {
    auto& u = c.world.units[std::size_t(id)];
    auto& rows = c.s.rows_6e75c0;
    u.set16(0xd8, 1);
    if (u.i16(0xd4) == 1) {
        std::size_t i = 0;
        while (i < rows.size() && rows[i].i16(0) != -1) ++i;
        if (i == rows.size()) {
            u.set16(0xd4, 0);
            return;
        }
        auto& p = rows[i];
        const auto x = u.i16(0xda), y = u.i16(0xdc);
        const auto score = distance(x, y, u.i16(0xde), u.i16(0xe0));
        p.set16(0, 0);
        p.set16(2, pack(x, y));
        p.set32(0xbbc, std::uint32_t(score));
        p.set16(0x232c, 0);
        p.set16(0x2ef0, 0);
        p.set16(0x2ee4, x);
        p.set16(0x2ee6, y);
        p.set16(0x2ee8, score);
        p.set32(0x2eec, 0);
        u.set16(0xd6, std::uint16_t(i));
        u.set16(0x5e4, 0);
        u.set16(0x5aa, 0);
        u.set16(0xe2, x);
        u.set16(0xe4, y);
        u.set16(0xd4, 2);
    }
    if (u.u16(0xd6) >= rows.size()) throw std::runtime_error("Search row outside 0x6e75c0 at 0x439b79");
    auto& p = rows[u.u16(0xd6)];
    if (u.i16(0xd4) == 666) return trace_route(u, p);
    if (u.i16(0xd4) != 2) return finish(u, p, 9999);
    Search{c, id, u, p}.advance();
}
}
