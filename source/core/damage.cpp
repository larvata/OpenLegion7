#include "mission_step.hpp"
#include "fixed.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
namespace {
// 0x42ca11. Every ally with this active attack order shares experience.
void award(StepContext& c, int team, int building, int unit, int value) {
    auto& totals = c.s.reset.counters_40f5c0;
    for (int i = 0; i <= std::int16_t(c.s.field_6e5b38); ++i) {
        if (unsigned(i) >= c.world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x42ca32");
        auto& u = c.world.units[i];
        if (!u.u16(0) || !u.u16(0xc) || u.i16(0) != team || u.i16(0x62) != 3) continue;
        int hits = (unit != -1 && u.i16(0x48) == unit) + (building != -1 && u.i16(0x46) == building);
        if (!hits) continue;
        u.set16(0xb0, u.u16(0xb0) + hits * (value / 3 + 1));
        static constexpr int threshold[]{6, 20, 50, 100}; // 0x4af820
        const auto level = u.u16(0xae);
        if (level >= 4 || u.i16(0xb0) < threshold[level]) continue;
        u.set16(0xae, level + 1);
        const auto slot = c.world.create(28, 1, u.i16(0x1a), std::int16_t(u.i16(0x1e) + 8));
        if (slot != -1) c.world.slots.at(slot).set32(0x5c, 999);
        u.set16(0x14, u.u16(0x14) + 2);
        const auto maximum = std::int32_t(std::uint32_t(u.u16(0x14)) << 16);
        u.set32(0x10, std::min(maximum, std::int32_t(u.u32(0x10) + maximum / 2)));
        if (team <= 8) {
            auto& best = totals[5].at(team);
            if (std::int32_t(best) < level + 1) best = level + 1;
        }
    }
    if (team <= 8) {
        ++totals[1].at(team);
        ++totals[2].at(team);
        if (c.world.mode_83e4d0 == 2) ++totals[6].at(team);
    }
}
}

// 0x445d11. Apply the effects even when the sender computed a
// different health value (e.g. a shield, or the low-health smoke).
void receive_damage(StepContext& c, int building, int unit, std::uint32_t amount, std::uint32_t remaining) {
    apply_damage(c, building, unit, amount);
    if (building != -1) c.world.buildings[building].set32(0x54, remaining);
    if (unit != -1) c.world.units[unit].set32(0x10, remaining);
}

// 0x42bd90. The order carries both the requested amount and the HP
// computed before shields. The receiver writes that HP after the call.
void apply_damage(StepContext& c, int building, int unit, std::uint32_t amount) {
    c.world.damage(&c, building, unit, amount);
}

void ObjectWorld::damage(StepContext* frame, int building, int unit, std::uint32_t amount) {
    auto& w = *this;
    auto unit_at = [&](int i) -> Unit& {
        if (unsigned(i) >= w.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x42be25");
        return w.units[i];
    };
    auto building_at = [&](int i) -> Building& {
        if (unsigned(i) >= w.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x42bdad");
        return w.buildings[i];
    };
    auto* b = building == -1 ? nullptr : &building_at(building);
    auto* u = unit == -1 ? nullptr : &unit_at(unit);
    int owner = -1;
    std::int32_t left = 0;
    if (b) {
        if (b->i32(0x54) <= 0 || !b->i32(0) || !b->i32(8)) return;
        if (w.mode_83e4d0 == 1 && !b->i32(4)) return;
        owner = b->i16(0);
        left = std::int32_t(b->u32(0x54) - amount);
    }
    if (u) {
        if (u->i32(0x10) <= 0 || !u->i16(0) || !u->i16(0xc)) return;
        owner = u->i16(0);
        left = std::min(std::int32_t(u->u32(0x10) - amount), std::int32_t(std::uint32_t(u->u16(0x14)) << 16));
    }
    if (owner == -1) return;
    if (frame && frame->s.reset.field_71667c == 1) {
        auto& c = *frame;
        auto& s = c.s;
        const bool computer = std::int16_t(s.field_803c40) < owner && s.field_4aee00 == 1;
        if (!computer && owner != std::int16_t(s.field_668ccc)) return;
        auto& order = c.step.command_773410;
        order.bytes.fill(0);
        order.set16(0, building);
        order.set16(2, unit);
        order.set32(4, amount);
        order.set32(8, left);
        c.step.field_9e2d80 = 0x26;
        push_command(s.commands, order, 14, "Command ring entry outside 0x671a20 at 0x42bf0b");
        return;
    }
    auto context = [&]() -> StepContext& {
        if (!frame) throw std::runtime_error("Missing attacker context at 0x42c0d7");
        return *frame;
    };
    bool killed = false;
    int shooter = -1, tower = -1, victim = 0, x = 0, y = 0;
    std::int32_t maximum = 0;
    if (b) {
        maximum = std::int32_t(b->u32(0x58) << 16);
        b->set32(0x54, std::min(std::int32_t(b->u32(0x54) - amount), maximum));
        killed = b->i32(0x54) <= 0;
        tower = b->i16(0x80);
        shooter = b->i16(0x7c);
        victim = b->i16(0);
        x = std::int16_t((b->u32(0x18) << 5) + (b->u32(0x20) << 4));
        y = std::int16_t((b->u32(0x1c) << 5) + (b->u32(0x24) << 4));
        if (killed && !b->u16(0x28) && victim != owner && owner && shooter != -1) {
            const int team = unit_at(shooter).i16(0);
            if (team >= 1 && team <= 6) kill_progress(context(), team, b);
        }
    }
    if (u) {
        const bool smoke = w.reduce_health(*u, std::int32_t(amount));
        shooter = u->i16(0xa4);
        tower = u->i16(0xa6);
        // 0x42c531 uses the attacker's unit index for the comparison
        // with the victim's team here, even before HP has reached zero.
        if (smoke && shooter != -1) {
            killed = true;
            owner = shooter;
        }
        if (u->i32(0x10) <= 0) killed = true;
        if (u->i16(0x656) > 500 && u->i16(0x656) != 915) killed = false;
        victim = u->i16(0);
        x = u->i16(0x1a);
        y = u->i16(0x1e);
        maximum = std::int32_t(std::uint32_t(u->u16(0x14)) << 16);
        if (u->i32(0x10) > maximum) u->set32(0x10, maximum);
        if (killed && shooter != -1 && !u->i16(0x28) && victim != owner && owner) {
            const int team = unit_at(shooter).i16(0);
            if (team <= 8) kill_progress(context(), team, nullptr);
        }
    }
    if (!killed || (u && u->u16(0x28)) || (b && b->u16(0x28))) return;
    if (u) u->set16(0x28, 1);
    if (b) b->set16(0x28, 1);
    if (shooter == -1 && tower == -1) return;
    auto& c = context();
    auto& s = c.s;
    int value = std::clamp((fixed_divide(maximum, amount ? std::int32_t(amount) : 0x1f40000) >> 16) / 4, 0, 12);
    if (!u && b) value /= 2;
    int team = 0;
    if (tower != -1) team = building_at(tower).i16(0);
    if (shooter != -1) {
        team = unit_at(shooter).i16(0);
        auto& g = c.step.globals;
        // 0x42c95b. Neutral attackers (e.g. team 92 in G4) read
        // beyond the eight jobs, inside the 0x9d63b0 command state.
        const auto& jobs = s.reset.counters_40f5f6[10];
        std::uint32_t job;
        if (unsigned(team) < jobs.size()) job = jobs[team];
        else if (team >= 28 && team < 156) job = s.commands.field_9d63b0.u32(4 * (team - 28));
        else throw std::runtime_error("Unknown job address at 0x42c95b");
        if (job == 1 || job == 2) {
            if (unsigned(team) >= g.field_90aad0.size()) throw std::runtime_error("Unknown target address at 0x42c976");
            const bool target = std::int32_t(g.field_90aad0[team]) == victim;
            if (job == 1 && target && b && g.field_9e2d90[team] == b->u32(4)) g.field_9dbbd0[team] = 0;
            if (job == 2 && u && (target || (victim >= 90 && victim < 99))) --g.field_9dbbd0[team];
        }
        if (victim == team) return;
        award(c, team, building, unit, value);
    }
    if (!team || victim == team) return;
    const auto slot = w.create(28, 1, x, y);
    if (slot != -1) {
        static constexpr int cash[]{100, 250, 300, 400, 500, 600, 700, 800, 1000, 1250, 1500, 1750, 2000}; // 0x4af7e0
        w.slots.at(slot).set32(0x5c, value);
        auto& rows = s.team_rows;
        if (unsigned(team) < rows.field_834a00.size()) rows.field_834a00[team] += cash[value];
        else if (team >= 32 && team < 352) {
            // 0x42cc6c. The same dword write aliases two unit counts.
            auto& counts = rows.field_834a80;
            const auto index = 2 * (team - 32);
            const auto sum = counts[index] + (std::uint32_t(counts[index + 1]) << 16) + cash[value];
            counts[index] = std::uint16_t(sum);
            counts[index + 1] = std::uint16_t(sum >> 16);
        } else throw std::runtime_error("Unknown credits address at 0x42cc4e");
    }
}
}
