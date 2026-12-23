#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_demolition(const char* reference, const char* app) {
    auto fixture = std::make_unique<check::StepFixture>(app);
    auto& f = *fixture;
    auto& s = f.start;
    auto& w = f.world.objects;
    auto& q = s.commands;
    auto& r = s.team_rows;
    auto& g = w.mission.grids;
    auto& step = f.step;
    auto& alerts = step.alerts;
    auto& line = step.message;
    s.field_668ccc = s.field_75ba10 = s.field_803c40 = 1;
    s.field_834f88 = 2;
    s.field_803c48 = 3;
    s.field_6df0f8 = 4;
    s.field_71693e = w.camera_y = 30;
    w.width = 20;
    w.height = 15;
    r.names[1].set32(0, 0x646552);
    r.names[2].set32(0, 0x6e7553);
    for (unsigned i = 0; i < 16384; ++i) w.mission.inverse[i] = ((i & 127) << 16) | (i >> 7);
    auto& variant = f.world.tables.buildings[22];
    variant.set16(256, 0xffff);
    variant.set16(296, 6);
    variant.set16(298, 7);
    Reference trace(reference);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty demolition reference");
    unsigned orders = 0, reports = 0, effects = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<40> a;
        trace.read(a.bytes);
        const int action = a.u16(4), kind = a.u16(6), team = a.u16(8);
        const auto tag = "case " + std::to_string(i) + " type " + std::to_string(kind) + " ";
        g.grid_668cf0.fill(0);
        g.grid_70e620.fill(0);
        s.grid_78bdd0.fill(2);
        s.grid_8464f0.fill(2);
        s.grid_8352f0.fill(3);
        w.layers.t.fill(0);
        w.slots.fill({});
        f.loop.calls[0].fill(0);
        f.loop.calls_index = 0;
        q.field_671a20.bytes.fill(0);
        q.field_66ccf0 = q.field_668910 = q.field_4af798 = q.field_4af79c = 0;
        step.command_773410.bytes.fill(0);
        step.field_9e2d80 = 0;
        r.field_834a80.fill(0);
        r.field_852b20.fill(0xffff);
        r.field_716d70.fill(0xffff);
        r.field_85e7d0.fill(0);
        r.field_77b490.fill(0);
        w.audio.channel_sources.fill(0);
        alerts = {};
        alerts.field_7733f8 = 123;
        line = {};
        line.timer_834f80 = 8;
        s.field_909590.fill(0);
        s.field_909ef0.fill(0);
        s.field_909bd0.fill(0);
        s.field_9098b0.fill(9999);
        std::fill_n(s.field_9098b0.begin(), a.u16(30), 0);
        for (unsigned j = 0; j < 16384; ++j) {
            g.grid_672d80[2*j] = 7;
            g.grid_672d80[2*j+1] = 0;
        }
        s.field_83a3f0 = s.field_83a3f2 = f.graphics.screen.field_4c1dac = 0;
        w.last = -1;
        s.field_83a402 = 2;
        w.field_6df3b0 = a.u32(0);
        w.random.seed(a.u32(0));
        f.world.cursors.seed(a.u32(0));
        r.field_85e7d0.at(team) = a.u16(24);
        if (a.u16(26)) r.field_716d70[team] = 1;
        r.field_852b20.at(80*team + kind) = 1;
        r.field_834a80.at(80*team + kind) = 3;
        w.mission.terrain = a.u16(12);
        f.settings.field_5474a0 = a.u16(14);
        w.mode_83e4d0 = a.u16(16);
        s.reset.field_71667c = a.u16(18);
        s.field_7168ce = w.camera_x = a.u16(20);
        alerts.field_8464ec = a.u16(36);
        s.field_4aee00 = a.u16(38);
        constexpr int cell = 48*128 + 39;
        auto tile = [&](int offset, int v) {
            w.layers.t[2*(cell+offset)] = std::uint8_t(v);
            w.layers.t[2*(cell+offset)+1] = std::uint8_t(v >> 8);
        };
        tile(0, a.u16(32));
        for (int offset : {-1, 1, -128, 128}) tile(offset, a.u16(34));
        for (auto& b : w.buildings.first(3)) trace.read(b.bytes);
        for (int j = 0; j < 3; ++j) tile(j*128 + w.buildings[1].i32(36), 6+j);
        if (!action) legion::clear_building_tiles(f.context, 1);
        else if (action == 1) legion::remove_building(f.context, 1);
        else legion::destroy_building(f.context, 1);
        for (auto v : {w.random.state(), f.world.cursors.effects.state(), f.world.cursors.main.state(),
                       q.field_4af798, q.field_4af79c, step.field_9e2d80, std::uint32_t(alerts.field_773400),
                       alerts.field_7733f8, alerts.read_9d5a44, alerts.write_92ab58, alerts.text_909500})
            trace.check(v, 4, tag + "state");
        for (auto v : {f.loop.calls_index, q.field_66ccf0, q.field_668910, f.graphics.screen.field_4c1dac,
                       s.field_83a3f0, line.length_8350e0, line.duration_859526, line.timer_834f80,
                       std::uint16_t(w.last), s.field_83a402, s.field_83a3f2, alerts.field_8464ec})
            trace.check(v, 2, tag + "flags");
        auto words = [&](const auto& row, const char* name) {
            for (auto v : row) trace.check(v, sizeof(v), tag + name);
        };
        words(alerts.field_719fb0, "threat");
        words(w.audio.channel_sources, "channel");
        trace.bytes(f.loop.calls[0], tag + "calls");
        trace.bytes(std::span(q.field_671a20.bytes).first(168), tag + "commands");
        trace.bytes(step.command_773410.bytes, tag + "order");
        trace.bytes(alerts.ring_90a5c0.bytes, tag + "reports");
        trace.bytes(line.text_66d1a0.bytes, tag + "message");
        trace.rows(w.buildings.first(3), tag + "building");
        trace.rows(std::span(w.slots).first(32), tag + "effect");
        words(r.field_834a80, "types");
        words(r.field_852b20, "representatives");
        words(r.field_716d70, "headquarters");
        words(r.field_85e7d0, "count");
        words(r.field_77b490, "type ten");
        words(s.field_909590, "wreck height");
        words(s.field_9098b0, "wreck X");
        words(s.field_909bd0, "wreck width");
        words(s.field_909ef0, "wreck Y");
        trace.bytes(w.layers.t, tag + "tiles");
        trace.bytes(g.grid_672d80, tag + "light");
        trace.bytes(s.grid_8352f0, tag + "ground");
        trace.bytes(s.grid_8464f0, tag + "owners");
        trace.bytes(s.grid_78bdd0, tag + "marks");
        trace.bytes(g.grid_668cf0, tag + "redraw");
        trace.bytes(g.grid_70e620, tag + "redraw delay");
        orders += q.field_66ccf0;
        reports += alerts.write_92ab58;
        effects += w.last+1;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " demolition cases with " << effects << " effects, "
              << orders << " orders and " << reports << " reports\n";
    return 0;
}
