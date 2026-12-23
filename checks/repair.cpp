#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_repair(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& s = f->start;
    auto& b = f->world.buildings[0];
    auto units = std::span(f->world.units).first(16);
    s.field_668ccc = 1;
    s.field_6df0f8 = 4;
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty service reference");
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<12> args;
        trace.read(args.bytes);
        trace.read(b.bytes);
        for (auto& u : units) trace.read(u.bytes);
        const auto t = b.u32(0);
        auto& rows = s.team_rows;
        rows.field_834a00.at(t) = args.u32(0);
        f->world.objects.field_6df3b0 = args.u32(4);
        rows.field_763380[t] = args.u16(8);
        rows.field_6683d0[t] = 50;
        s.field_6e5b38 = args.u16(10);
        s.field_83a400 = s.field_773408 = s.field_805a54 = s.field_83a3f0 = 0;
        s.field_6df1b0 = {};
        legion::building_callback(f->context, 0, 0x458275);
        const auto tag = "repair " + std::to_string(i) + " ";
        trace.bytes(b.bytes, tag + "building");
        trace.rows(units, tag + "unit");
        trace.check(rows.field_834a00[t], 4, tag + "cash");
        trace.check(s.field_83a400, 2, tag + "panel");
        trace.check(s.field_773408, 2, tag + "status");
        trace.check(s.field_805a54, 2, tag + "duration");
        trace.check(s.field_83a3f0, 2, tag + "visible");
        trace.bytes(s.field_6df1b0.bytes, tag + "status");
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " service callbacks, unit rows, balances and messages\n";
    return 0;
}
