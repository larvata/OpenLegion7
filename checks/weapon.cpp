#include "step_fixture.hpp"
#include "unit_update.hpp"
#include "reference.hpp"
#include <iostream>

int verify_weapon(const char* reference, const char* app) {
    auto fixture = std::make_unique<check::StepFixture>(app);
    auto& f = *fixture;
    auto& w = f.world.objects;
    auto& s = f.start;
    auto& q = s.commands;
    auto& step = f.step;
    s.offsets.load(app);
    s.field_668ccc = s.field_803c40 = s.field_4aee00 = s.reset.field_71667c = s.field_6e5b38 = 1;
    s.field_83a402 = 0;
    s.field_7168ce = w.camera_x = 40;
    s.field_71693e = w.camera_y = 30;
    w.width = 20;
    w.height = 15;
    w.layers.t.fill(0);
    step.globals.field_90aad0[1] = 2;
    Reference trace(reference);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty weapon reference");
    unsigned effects = 0, orders = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<32> a;
        trace.read(a.bytes);
        w.slots.fill({});
        w.last = -1;
        f.loop.history.fill({});
        f.loop.history_index = 0;
        w.audio.channel_sources.fill(-1);
        q.field_671a20.bytes.fill(0);
        q.field_66ccf0 = q.field_4af798 = q.field_4af79c = 0;
        step.command_773410.bytes.fill(0);
        step.field_9e2d80 = 0;
        step.alerts = {};
        step.globals.field_9dbbd0[1] = 7;
        s.rows_6e75c0[2].set16(0, 0);
        w.random.seed(a.u32(0));
        f.world.cursors.seed(a.u32(0));
        w.field_6df3b0 = a.u32(4);
        step.field_4afbe8 = a.u32(8);
        s.field_6df0f8 = a.u16(14);
        s.field_6cc940.fill(a.u16(20));
        s.reset.counters_40f5f6[10][1] = a.u16(22);
        step.field_6dd174 = 17;
        s.grid_8352f0.fill(a.bytes[24]);
        s.grid_8352f0[51 * 128 + 39] = a.bytes[26];
        w.mission.grids.coordinate_types[51 * 128 + 39] = a.bytes[28];
        for (auto& u : w.units.first(2)) trace.read(u.bytes);
        trace.read(w.buildings[0].bytes);
        auto& u = w.units[0];
        const auto tag = "case " + std::to_string(i) + " unit " + std::to_string(u.u16(2))
                       + " weapon " + std::to_string(u.u16(0x94)) + " ";
        if (a.u16(12)) legion::update_ground_unit(f.context, 0);
        else legion::fire_weapon(f.context, 0, a.i16(16), a.i16(18));
        for (auto v : {w.random.state(), f.world.cursors.effects.state(), f.world.cursors.main.state(),
                       step.field_4afbe8, q.field_4af798, q.field_4af79c, step.field_9e2d80,
                       step.globals.field_9dbbd0[1], step.alerts.write_92ab58})
            trace.check(v, 4, tag + "state");
        for (auto v : {s.rows_6e75c0[2].u16(0), std::uint16_t(w.last), q.field_66ccf0, f.loop.history_index, step.field_6dd174})
            trace.check(v, 2, tag + "index");
        for (auto v : w.audio.channel_sources) trace.check(v, 4, tag + "channel");
        for (auto v : s.field_6cc940) trace.check(v, 4, tag + "cooldown");
        trace.bytes(std::span(q.field_671a20.bytes).first(168), tag + "orders");
        trace.bytes(step.command_773410.bytes, tag + "packet");
        trace.bytes(step.alerts.ring_90a5c0.bytes, tag + "reports");
        trace.rows(w.units.first(2), tag + "unit");
        trace.bytes(w.buildings[0].bytes, tag + "building");
        trace.rows(std::span(w.slots).first(24), tag + "effect");
        for (auto& entry : f.loop.history) trace.bytes(std::span(entry).first(256), tag + "history");
        effects += w.last + 1;
        orders += q.field_66ccf0;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " weapon cases, " << effects << " effects and "
              << orders << " orders\n";
    return 0;
}
