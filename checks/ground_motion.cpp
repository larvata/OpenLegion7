#include "step_fixture.hpp"
#include "reference.hpp"
#include "unit_update.hpp"
#include <iostream>

int verify_ground_motion(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& s = f->start;
    auto& world = f->world;
    auto& u = world.units[3];
    for (unsigned k : {0, 1, 2, 4, 5}) {
        auto& other = world.units[k];
        other.set16(0, k == 4 ? 1 : 2);
        other.set16(2, k == 2 ? 13 : 4);
        other.set16(12, 1);
    }
    world.units[5].set32(0x2c, 32);
    world.units[1].set32(24, 47 << 21);
    world.units[1].set32(28, 55 << 21);
    auto& b = world.buildings[0];
    b.set32(0, 2);
    b.set32(8, 1);
    b.set32(24, 45);
    b.set32(28, 54);
    b.set32(32, 2);
    b.set32(36, 2);
    s.field_803c40 = s.field_668ccc = s.field_4aee00 = s.reset.field_71667c = 1;
    s.field_6e5b38 = 5;
    s.grid_8352f0.fill(1);
    legion::Record<4> header;
    trace.read(header.bytes);
    const auto count = header.u32(0);
    if (!count) throw std::runtime_error("Empty motion comparison");
    for (unsigned i = 0; i < count; ++i) {
        legion::Record<8> args;
        trace.read(args.bytes);
        trace.read(u.bytes);
        constexpr unsigned at = 43 * 128 + 55;
        s.field_6df0f8 = args.u16(0);
        world.mission->terrain = args.u16(2);
        world.mission->grids.coordinate_types[at] = std::uint8_t(args.u16(4));
        s.grid_8352f0[at] = std::uint8_t(args.u16(6));
        s.rows_6e75c0[2].set16(0, 8);
        f->step.field_6dd174 = 17;
        s.commands.field_66ccf0 = 0;
        s.commands.field_671a20 = {};
        legion::move_ground(f->context, 3);
        const auto tag = "motion " + std::to_string(i) + " type " + std::to_string(u.i16(2));
        trace.bytes(u.bytes, tag + " unit");
        trace.check(s.rows_6e75c0[2].u16(0), 2, tag + " slot");
        trace.check(f->step.field_6dd174, 2, tag + " ticks");
        trace.check(s.commands.field_66ccf0, 2, tag + " head");
        trace.bytes(std::span(s.commands.field_671a20.bytes).first(84), tag + " orders");
    }
    trace.finish();
    std::cout << "Matched " << count << " ground motion calls, routes, turns and orders\n";
    return 0;
}
