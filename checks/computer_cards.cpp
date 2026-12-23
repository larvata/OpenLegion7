#include "battle_cards.hpp"
#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_computer_cards(const char* reference, const char* app) {
    auto f = std::make_unique<check::StepFixture>(app);
    auto& s = f->start;
    auto& w = f->world.objects;
    auto& step = f->step;
    auto& q = s.commands;
    s.field_834f88 = 2;
    s.field_803c40 = 1;
    s.field_5bcd74 = 2;
    s.team_rows.field_716640[2] = s.team_rows.field_716660[2] = 1;
    s.rows_5bbd40[1].set32(12, 0x5bdbf0 + 200);
    s.rows_5bbd40[2].set32(8, 0x5bdbf0);
    s.rows_5bbd40[2].set32(12, 0x5bdbf0 + 100);
    for (unsigned i = 0; i < 5; ++i) w.buildings[i].set32(4, i < 3 ? 5 : 4 * i - 3);
    w.units[0].set16(0, 2);
    w.units[5].set16(0, 1);
    Reference trace(reference);
    legion::Record<4> count;
    trace.read(count.bytes);
    if (!count.u32(0)) throw std::runtime_error("Empty AI hand reference");
    unsigned played = 0;
    for (unsigned i = 0; i < count.u32(0); ++i) {
        legion::Record<48> a;
        trace.read(a.bytes);
        for (unsigned j = 0; j < 6; ++j) trace.read(s.pool[j].bytes);
        s.list_4c2350.fill(0);
        q.field_671a20.bytes.fill(0);
        step.command_773410.bytes.fill(0);
        s.field_8750c0.fill(0);
        s.field_8750e0 = s.field_8753c8 = 0;
        s.field_875160[2] = 7;
        s.field_4c4204 = 1;
        for (auto& row : s.rows_875170)
            for (unsigned j = 0; j < 12; j += 4) row.set32(j, 0x12345678);
        q.field_4af798 = q.field_4af79c = step.field_9e2d80 = q.field_668910 = q.field_66ccf0 = 0;
        for (unsigned j = 0; j < 5; ++j) s.field_75ba20[16 + j] = a.u16(2 * j);
        f->world.cursors.main.set_state(a.u16(10));
        s.field_8750d0[2] = a.u16(12);
        f->options.mode = a.u16(14);
        s.team_rows.field_716640[1] = s.team_rows.field_716660[1] = a.u16(16);
        s.rows_5bbd40[2].set16(4, a.u16(18));
        q.field_834f94 = a.u16(20) ? 0 : 2;
        s.reset.counters_40f5f6[4][2] = a.u32(24);
        s.team_rows.field_834a00[2] = a.u32(28);
        s.rows_5bbd40[2].set32(20, a.u32(32));
        s.rows_5bbd40[1].set32(20, a.u32(36));
        w.units[0].set32(0x688, a.u32(40));
        legion::play_computer_cards(f->context);
        const auto tag = "hand " + std::to_string(i) + " ";
        trace.check(f->world.cursors.main.state(), 4, tag + "cursor");
        trace.check(s.field_8753c8, 4, tag + "choice");
        for (auto v : {q.field_4af798, q.field_4af79c, step.field_9e2d80, std::uint32_t(s.field_4c4204)})
            trace.check(v, 4, tag + "command state");
        for (auto v : {s.field_8750e0, s.field_875160[2], q.field_66ccf0, q.field_668910})
            trace.check(v, 2, tag + "turn state");
        for (auto v : s.field_8750c0) trace.check(v, 2, tag + "cards");
        trace.rows(s.rows_875170, tag + "rows");
        for (unsigned j = 0; j < 8; ++j) trace.check(s.list_4c2350[j], 4, tag + "nodes");
        trace.bytes(q.field_671a20.bytes, tag + "ring");
        trace.bytes(step.command_773410.bytes, tag + "packet");
        trace.rows(std::span(s.pool).first(6), tag + "pool");
        played += q.field_66ccf0;
    }
    trace.finish();
    std::cout << "Matched " << count.u32(0) << " computer hands and " << played << " card orders\n";
    return 0;
}
