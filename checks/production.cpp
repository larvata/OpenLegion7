#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_production(const char* reference, const char* app) {
    Reference trace(reference);
    auto fixture = std::make_unique<check::StepFixture>(app);
    auto& f = *fixture;
    auto& s = f.start;
    auto& step = f.step;
    auto& g = f.world.mission->grids;
    auto& r = s.team_rows;
    auto& q = s.commands;
    s.field_668ccc = s.field_4aee00 = s.reset.field_71667c = 1;
    s.field_834f88 = s.field_83a402 = 2;
    s.field_803c48 = 3;
    s.field_6df0f8 = 4;
    r.field_6df140[2] = 1;
    legion::Record<4> size;
    trace.read(size.bytes);
    const auto count = size.u32(0);
    if (!count) throw std::runtime_error("Empty production reference");
    for (unsigned i = 0; i < count; ++i) {
        legion::Record<24> args;
        trace.read(args.bytes);
        auto buildings = std::span(f.world.buildings).first(3);
        for (auto& b : buildings) trace.read(b.bytes);
        trace.read(s.grid_8352f0);
        const auto t = args.u16(14);
        r.field_834a00.at(t) = args.u32(0);
        f.world.objects.field_6df3b0 = args.u32(4);
        const std::array levels{&r.field_70db60, &r.field_6dd2a0, &r.field_719f90,
                                &r.field_6dd180, &r.field_8046d0, &r.field_66d8f0};
        for (auto* level : levels) (*level)[t] = args.u16(8);
        r.field_71b330[t] = 0;
        r.field_804700[t] = args.u16(10);
        s.field_7733fe = args.u16(12);
        s.field_773440[t] = 39;
        s.field_77b460[t] = 58;
        s.field_77b470[t] = 42;
        s.field_77b480[t] = 63;
        g.coordinate_types.fill(std::uint8_t(args.u16(16)));
        g.grid_668cf0.fill(0);
        g.grid_70e620.fill(0);
        f.world.units.fill({});
        q.field_834f94 = args.u16(18);
        q.field_671a20.bytes.fill(0);
        q.field_66ccf0 = q.field_668910 = 0;
        q.field_4af798 = q.field_4af79c = 0;
        s.field_803c40 = args.u16(20);
        s.field_83a400 = s.field_773408 = s.field_805a54 = s.field_83a3f0 = s.field_6e5b38 = 0;
        s.field_6df1b0 = {};
        s.field_4b5650 = s.field_4b5bb0 = s.field_4b5bb4 = -1;
        s.field_4b5bb8 = 0;
        step.message = {};
        step.scratch_4e0b98 = {};
        step.command_773410 = {};
        step.field_9e2d80 = 0;
        const auto tag = "case " + std::to_string(i) + " type " + std::to_string(buildings[0].i32(0xa4)) + " ";
        legion::building_callback(f.context, 0, 0x458275);
        auto value = [&](std::uint32_t v, const char* name) { trace.check(v, 4, tag + name); };
        trace.rows(buildings, tag + "building");
        value(r.field_834a00[t], "cash");
        for (auto* level : levels) value((*level)[t], "upgrade");
        value(r.field_71b330[t], "missiles");
        value(q.field_66ccf0, "head");
        value(q.field_668910, "last command");
        value(s.field_83a400, "redraw");
        value(s.field_773408, "status");
        value(s.field_805a54, "duration");
        value(s.field_83a3f0, "visible");
        value(step.message.length_8350e0, "message length");
        value(step.message.duration_859526, "message duration");
        value(s.field_6e5b38, "unit limit");
        value(q.field_4af798, "pushes");
        value(q.field_4af79c, "packets");
        value(step.field_9e2d80, "length");
        value(s.field_4b5650, "reserved slot");
        value(s.field_4b5bb0, "rally x");
        value(s.field_4b5bb4, "rally y");
        value(s.field_4b5bb8, "rally index");
        trace.bytes(q.field_671a20.bytes, tag + "ring");
        trace.bytes(step.command_773410.bytes, tag + "command");
        trace.bytes(s.field_6df1b0.bytes, tag + "status");
        trace.bytes(step.message.text_66d1a0.bytes, tag + "message");
        trace.bytes(step.scratch_4e0b98.bytes, tag + "format");
        trace.bytes(g.grid_668cf0, tag + "redraw");
        trace.bytes(g.grid_70e620, tag + "countdown");
        for (const auto& u : f.world.units) value(u.u32(8), "reservation");
    }
    trace.finish();
    std::cout << "Matched " << count << " factory callbacks, charges, messages, reservations and commands\n";
    return 0;
}
