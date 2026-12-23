#include "step_fixture.hpp"
#include "reference.hpp"
#include "unit_update.hpp"
#include <iostream>

int verify_ground_path(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& s = f->start;
    auto& world = f->world;
    auto& u = world.units[0];
    for (unsigned i = 1; i <= 5; ++i) {
        auto& other = world.units[i];
        other.set16(0, i == 3 ? 1 : 2);
        other.set16(2, i == 2 ? 13 : 4);
        other.set16(12, 1);
    }
    world.units[4].set32(0x2c, 32);
    world.units[5].set16(0x62, 5);
    auto& b = world.buildings[1];
    b.set32(0, 2);
    b.set32(24, 50);
    b.set32(28, 50);
    b.set32(32, 4);
    b.set32(36, 3);
    legion::Record<4> header;
    trace.read(header.bytes);
    const auto count = header.u32(0);
    if (!count) throw std::runtime_error("Empty ground path comparison");
    unsigned calls = 0, failed = 0, complete = 0;
    for (unsigned i = 0; i < count; ++i) {
        legion::Record<8> args;
        trace.read(args.bytes);
        world.units[1].set16(12, args.u16(4));
        b.set32(8, args.u16(4));
        for (unsigned k = 0; k < 64; ++k)
            s.field_78fde0.set16(2 * 8192 + 27 * 128 + 2 * k, args.u16(2));
        trace.read(u.bytes);
        trace.read(s.grid_8352f0);
        trace.read(world.mission->grids.coordinate_types);
        trace.read(world.map.layers.t);
        trace.read(s.grid_8464f0);
        const auto slots = args.u16(0);
        for (unsigned k = 0; k < s.rows_6e75c0.size(); ++k) {
            auto& row = s.rows_6e75c0[k];
            row.bytes.fill(0x55);
            row.set16(0, k < slots ? 0 : 0xffff);
        }
        for (unsigned n = 1; n <= 160; ++n) {
            ++calls;
            const auto tag = "path " + std::to_string(i) + " step " + std::to_string(n);
            legion::search_path(f->context, 0);
            trace.bytes(u.bytes, tag + " unit");
            trace.bytes(s.rows_6e75c0[std::min<unsigned>(slots, 12)].bytes, tag + " row");
            if (u.u16(0xd4) == 2 || u.u16(0xd4) == 666) continue;
            failed += u.u16(0xd4) == 9999;
            complete += u.u16(0xd4) == 3;
            break;
        }
    }
    trace.finish();
    std::cout << "Matched " << calls << " path calls in " << count << " searches, "
              << complete << " routes and " << failed << " failures\n";
    return 0;
}
