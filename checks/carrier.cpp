#include "step_fixture.hpp"
#include "unit_update.hpp"
#include "reference.hpp"
#include <iostream>

int verify_carrier(const char* reference, const char* app) {
    auto fixture = std::make_unique<check::StepFixture>(app);
    auto& f = *fixture;
    auto& w = f.world.objects;
    auto& s = f.start;
    auto& q = s.commands;
    auto& step = f.step;
    auto& g = w.mission.grids;
    s.field_668ccc = s.field_75ba10 = 1;
    s.field_6e5b38 = 5;
    s.field_83a402 = 4;
    s.grid_8352f0.fill(1);
    w.layers.t.fill(0);
    Reference trace(reference);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty carrier reference");
    unsigned orders = 0, deliveries = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<16> a;
        trace.read(a.bytes);
        f.loop.history.fill({});
        f.loop.history_index = 0;
        g.grid_668cf0.fill(0);
        g.grid_70e620.fill(0);
        g.coordinate_types.fill(0);
        s.rows_6e75c0[2].set16(0, 8);
        q.field_671a20.bytes.fill(0);
        step.command_773410.bytes.fill(0);
        q.field_4af798 = q.field_4af79c = step.field_9e2d80 = 0;
        q.field_66ccf0 = q.field_668910 = 0;
        step.field_6dd174 = 17;
        w.field_6df3b0 = a.u32(0);
        s.field_8351d0 = a.u16(4);
        s.field_6df0f8 = a.u16(6);
        s.reset.field_71667c = a.u16(8);
        s.field_803c40 = a.u16(10);
        s.field_4aee00 = a.u16(12);
        w.random.seed(a.u16(14));
        f.world.cursors.seed(a.u16(14));
        for (auto& u : w.units.first(6)) trace.read(u.bytes);
        for (auto& b : w.buildings.first(5)) trace.read(b.bytes);
        auto& u = w.units[3];
        const auto tag = "case " + std::to_string(i) + " type " + std::to_string(u.i16(2))
                       + " order " + std::to_string(u.i16(0x62)) + " ";
        legion::update_carrier(f.context, 3);
        for (auto v : {w.random.state(), f.world.cursors.effects.state(), f.world.cursors.main.state(),
                       q.field_4af798, q.field_4af79c, step.field_9e2d80})
            trace.check(v, 4, tag + "state");
        for (auto v : {s.rows_6e75c0[2].u16(0), f.loop.history_index, q.field_66ccf0,
                       q.field_668910, step.field_6dd174})
            trace.check(v, 2, tag + "index");
        trace.bytes(std::span(q.field_671a20.bytes).first(168), tag + "orders");
        trace.bytes(step.command_773410.bytes, tag + "packet");
        trace.rows(w.units.first(6), tag + "unit");
        trace.rows(w.buildings.first(5), tag + "building");
        trace.bytes(g.grid_668cf0, tag + "redraw");
        trace.bytes(g.grid_70e620, tag + "delay");
        trace.bytes(g.coordinate_types, tag + "occupancy");
        for (auto& entry : f.loop.history) trace.bytes(std::span(entry).first(256), tag + "history");
        orders += q.field_66ccf0;
        deliveries += w.buildings[1].u32(0x6c) == 120;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " carrier cases with " << orders << " orders and "
              << deliveries << " refinery deliveries\n";
    return 0;
}
