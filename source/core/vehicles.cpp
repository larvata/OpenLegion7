#include "mission_step.hpp"
#include "game_text.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
// 0x467bd0. Each record participates in both the team list and a list by kind.
void ObjectWorld::link_member(MissionStart& s, std::int16_t team, std::int16_t building,
                              std::int16_t unit) {
    const auto address = s.head_665680;
    if (!address) throw std::runtime_error("Unported CRT exit(0) at 0x467be1");
    bool special = static_cast<std::int16_t>(s.field_803c40) - team == -91;
    if (special) team -= 90;
    if (team >= 90 && team <= 99) special = true;
    if (team < 1 || team > static_cast<std::int16_t>(s.field_834f88)) return;
    const bool structure = building != -1;
    if (structure && static_cast<unsigned>(building) >= buildings.size())
        throw std::runtime_error("Invalid building index at 0x467c4e");
    if (structure && buildings[building].u32(4) == 6) return;
    if (!structure && static_cast<unsigned>(unit) >= units.size())
        throw std::runtime_error("Invalid unit index at 0x467d61");
    auto& row = s.rows_5bbd40.at(team);
    const unsigned offset = address - 0x5bdbf0;
    if (offset % 100) throw std::runtime_error("Invalid pool link at 0x467c61");
    auto& node = s.pool.at(offset / 100);
    s.head_665680 = node.u32(0);
    node.bytes[54] = structure;
    node.set16(18, 0);
    node.set16(16, structure ? building : unit);
    for (unsigned field : {20, 32, 24, 36, 28, 40}) node.set32(field, 0);
    node.bytes[96] = 0;
    node.bytes[55] = 0;
    node.set32(60, 0);
    node.bytes[56] = special ? 6 : 2;
    node.bytes[76] = 0xff;
    node.set32(12, structure ? 0x805df0 + building * 0xe0 : 0x67fe10 + unit * 0x6d0);
    node.set32(0, row.u32(8));
    node.set32(4, row.u32(structure ? 12 : 16));
    row.set32(8, address);
    if (structure) {
        row.set32(12, address);
        row.set16(0, row.u16(0) + 1);
        s.field_8750d0.at(s.field_5bcd74) = 200;
        node.set16(18, tables.building_values.u16(2 * buildings[building].u32(4)));
    } else {
        row.set32(16, address);
        row.set16(2, row.u16(2) + 1);
        node.set16(18, tables.unit_values.u32(4 * units[unit].i16(2)));
    }
    row.set16(4, row.u16(4) + 1);
}

// 0x424c20. Admission and the initial reservation are shared by direct
// placement and command 2. A queued creation reserves a second slot.
std::uint16_t ObjectWorld::create_unit(MissionStart& s, std::uint16_t type, std::int16_t team,
                                       std::int16_t x, std::int16_t y, std::int32_t cost,
                                       std::uint32_t mode, const GameText& text, StepContext* frame) {
    s.field_6e5b38 = 178;
    auto& r = s.team_rows;
    const auto original_team = team;
    const auto players = static_cast<std::int16_t>(s.field_803c40);
    const auto teams_count = static_cast<std::int16_t>(s.field_834f88);
    const bool forced = team != 9991 && type == 0xa6;
    if (team != 9991 && !forced && team != 99) {
        if (team >= 90) team -= 90;
        if ((type & 255) > 43) return 1;
        if (teams_count <= 0) throw std::runtime_error("Invalid team count at 0x424c97");
        const int limit = team <= players ? 180 / teams_count :
            static_cast<std::int16_t>(8 + 8 * s.profile.difficulty_507484);
        if (static_cast<std::int16_t>(r.field_804700.at(team)) >= limit) {
            if (team == s.field_668ccc) {
                s.field_773408 = 1;
                const auto& message = text.rows[282]; // 0x864780
                s.field_6df1b0.bytes.fill(0);
                std::copy(message.begin(), std::find(message.begin(), message.end(), 0),
                          s.field_6df1b0.bytes.begin());
                s.field_805a54 = 150;
                s.field_4b5b3c = 150;
                s.field_4b5b40 = 15;
                s.field_79fde4 = 0;
            }
            return 1;
        }
        if (type == 38 && r.field_6df140[team] == 1) type = 43;
    }
    auto reserve = [&]() -> std::int16_t {
        const auto teams = std::int32_t(std::int16_t(s.field_834f88));
        if (!teams) throw std::runtime_error("Divide error at 0x424d46");
        auto per = 0xb4 / teams;
        auto start = (std::int32_t(team) - 1) * per;
        if (std::int16_t(s.field_803c40) == 1 || team == 0x2707) {
            start = 0;
            per = 0xb2;
        }
        for (auto k = start; k < start + per - 1; ++k) {
            if (k < 0 || std::size_t(k) >= units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x424d86");
            auto& u = units[std::size_t(k)];
            if (!u.i16(0) && !u.u32(8)) {
                s.field_6e5b38 = 0xb2;
                u.set32(8, std::uint32_t(std::int32_t(std::int16_t(s.field_803c48)) + 10));
                return std::int16_t(k);
            }
        }
        return -1;
    };
    if (!s.field_6e5a60) {
        const auto slot = reserve();
        if (slot < 0) return 1;
        s.field_4b5650 = slot;
    }
    if (s.reset.field_71667c == 1) {
        if (!frame) throw std::runtime_error("Missing command queue at 0x424df4");
        auto& step = frame->step;
        bool send = team == std::int16_t(s.field_668ccc);
        if (std::int16_t(s.field_803c40) < team && s.field_4aee00 == 1) send = true;
        if (forced) send = true;
        if (!send) return 0;
        const auto slot = reserve(); // 0x424e2e
        if (slot < 0) return 1;
        auto& o = step.command_773410;
        o.bytes.fill(0); // rep stosl x9, stosw
        step.field_9e2d80 = 0x26;
        o.set16(0, type);
        o.set16(2, std::uint16_t(team));
        o.set16(4, std::uint16_t(x));
        o.set16(6, std::uint16_t(y));
        o.set32(8, std::uint32_t(cost));
        if (team > 0 && team <= 6) o.set32(0xc, s.team_rows.field_834a00[std::size_t(team)]);
        o.set16(0x16, std::uint16_t(slot));
        o.set16(0x10, std::uint16_t(s.field_4b5bb0));
        o.set16(0x12, std::uint16_t(s.field_4b5bb4));
        o.set16(0x14, std::uint16_t(s.field_4b5bb8));
        push_command(s.commands, o, 2, "Command ring entry outside 0x671a20 at 0x424f8d");
        return 0;
    }
    if (type == 0xa6) {
        if (!frame) throw std::runtime_error("Missing report ring at 0x424fd2");
        self_destruct_report(*frame, team);
        return 0;
    }
    if (team == 9991) throw std::runtime_error("Unknown unit counters for team 9991 at 0x4250fd");
    const auto flags = type >> 8;
    type &= 255;
    const auto& rule = tables.units.at(type);
    const auto index = static_cast<std::int16_t>(s.field_4b5650);
    s.field_4b5650 = -1;
    if (index < 0) {
        s.field_4b5bb0 = -1;
        s.field_4b5bb4 = -1;
        return 1;
    }
    if (static_cast<unsigned>(index) >= units.size())
        throw std::runtime_error("Short unit table at 0x425150");
    auto& u = units[index];
    if (team != 99) {
        ++r.field_804700[team];
        if (type <= 1) ++r.field_672d60[team];
        ++r.field_6724b0.at(80 * team + type);
        u.set16(14, ++r.field_6df3e0.at(50 * team + type));
    }
    if (flags == 2) {
        s.field_835040.at(s.field_8349f0) = index;
        ++s.field_8349f0;
    }
    u.set16(0x66a, 4);
    u.set16(0, team);
    u.set16(38, 0);
    u.set16(12, 1);
    u.set16(2, type);
    // Team 99 reads 0x6df140 + 198, inside the message buffer.
    u.set16(4, team == 99 ? s.field_6df1b0.u16(0x56) : r.field_6df140.at(team));
    u.set32(8, static_cast<std::int16_t>(s.field_803c48) + 10);
    if (s.head_665680) link_member(s, original_team, -1, index);
    if (original_team >= 90 && original_team < 99)
        u.set16(4, 1 - r.field_6df140.at(s.field_668ccc));

    u.set32(24, std::uint32_t(x) << 16);
    u.set32(28, std::uint32_t(y) << 16);
    u.set16(32, rule.u16(0));
    u.set16(34, rule.u16(2));
    u.set16(0x662, rule.u16(6));
    u.set16(0x664, rule.u16(8));
    u.set16(0x666, rule.i16(6) - rule.i16(6) / 4);
    u.set16(0x668, rule.i16(8) - rule.i16(8) / 4);
    u.set16(36, rule.u16(4));
    for (unsigned field : {44, 48, 52, 88}) u.set32(field, 0);
    u.set32(92, 0x8000);
    u.set16(96, 0);
    const int base = rule.i16(10);
    u.set32(16, std::uint32_t(base) << 16);
    u.set16(20, base);
    if (flags == 1 || flags == 2) u.set32(16, u.i32(16) / 2);
    if (flags == 3) {
        u.set32(16, 0x2000);
        u.set16(20, 1);
    }
    if (type == 20 && players == 1 && mode == 0) {
        const int value = team == s.field_668ccc && team <= 1 ? base * 4 : base / 2;
        u.set32(16, std::uint32_t(value) << 16);
        u.set16(20, value);
    }
    u.set32(56, 0);
    u.set32(156, 0);
    u.set32(200, rule.u32(60));
    u.set32(204, rule.u32(64));
    for (unsigned field : {98, 100, 102, 142}) u.set16(field, 0);
    u.set16(144, 1);
    u.set16(120, 0xffff);
    u.set16(130, 0xffff);
    u.set16(140, 1);
    for (unsigned field : {70, 72, 64, 66}) u.set16(field, 0xffff);
    u.set16(76, 0);
    u.set16(78, 0);
    u.set16(160, 0xffff);
    u.set16(162, 0xffff);
    u.set16(112, 0);
    u.set16(106, x >> 5);
    u.set16(108, y >> 5);
    for (unsigned field : {0x672, 168, 170, 172, 208, 112}) u.set16(field, 0);
    u.set16(110, 1);
    for (unsigned i = 0; i < 8; ++i) u.set16(178 + i * 2, 0xffff);
    u.set16(194, 0xffff);
    for (unsigned field : {174, 176, 40, 196}) u.set16(field, 0);
    u.set32(0x648, 0);
    u.set32(0x64c, 0);
    for (unsigned field : {0x66c, 0x66e, 0x670}) u.set16(field, 0);
    u.set32(0x67c, 0);
    for (unsigned field : {0x652, 0x654, 0x6cc}) u.set16(field, 0);
    u.set16(146, rule.u16(20));
    u.set16(150, rule.u16(26));
    u.set16(148, rule.u16(22));
    if (u.u16(148) == 2 && u.u16(4) == 1) {
        u.set16(148, 39);
        const int value = u.i16(150);
        u.set16(150, value / 2 + value / 4);
    }
    u.set16(152, 2 * (index & 15));
    u.set16(212, 0);
    u.set16(214, 0xffff);
    u.set32(0x5e0, 0xffffffff);
    u.set32(0x688, 0);
    for (unsigned i = 0; i < 32; ++i) u.set16(0x68c + 2 * i, 0);
    if (mode_83e4d0 == 2) u.set32(0x688, 1);
    if (flags == 4) u.set32(0x688, 0x4000);
    u.set16(0x656, 0);
    u.set16(0x680, 0);
    u.set16(0x682, 0xffff);
    u.set16(0x684, 0);
    u.set16(0x674, 0);
    u.set16(0x676, 0);
    u.set16(0x678, 20);
    if (team != 99)
        r.field_834a00[team] -= static_cast<std::int32_t>(r.field_7533e0[team]) > 0 ? cost / 2 : cost;
    mission.grids.coordinate_types.at(128 * (x >> 5) + (y >> 5)) = index + 1;
    if (original_team >= 90) u.set16(0, original_team);
    if (u.i16(0) < 8) ++s.reset.counters_40f5c0[3][u.u16(0) & 7];
    const auto tx = s.field_4b5bb0, ty = s.field_4b5bb4;
    if (tx != -1 && ty != -1) {
        u.set16(64, std::uint32_t(tx) << 5);
        u.set16(66, std::uint32_t(ty) << 5);
        u.set16(98, 1);
        for (int i = 0; i <= static_cast<std::int16_t>(s.field_83a402); ++i) {
            if (static_cast<unsigned>(i) >= buildings.size())
                throw std::runtime_error("Short building table at 0x42571f");
            const auto& b = buildings[i];
            if (!b.u32(0) || !b.u32(8) || b.i32(0) == u.i16(0)) continue;
            if (tx < b.i32(24) || ty < b.i32(28)) continue;
            if (tx >= static_cast<std::int32_t>(b.u32(24) + b.u32(32)) ||
                ty >= static_cast<std::int32_t>(b.u32(28) + b.u32(36))) continue;
            u.set16(70, i);
            u.set16(64, 0xffff);
            u.set16(66, 0xffff);
            u.set16(98, 2);
            break;
        }
        if (u.u16(98) == 1) {
            u.set16(64, u.u16(64) + 32 * tables.destination_x.u16(2 * s.field_4b5bb8));
            u.set16(66, u.u16(66) + 32 * tables.destination_y.u16(2 * s.field_4b5bb8));
        }
    }
    s.field_4b5bb0 = -1;
    s.field_4b5bb4 = -1;
    s.field_6e5b38 = 178;
    return 0;
}
}
