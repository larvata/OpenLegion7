#include "step_fixture.hpp"
#include "unit_update.hpp"
#include "reference.hpp"
#include <iostream>

int verify_order_alias(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& s = f->start;
    s.field_803c40 = 1;
    auto& u = f->world.units[0];
    u.set16(0, 2);
    u.set16(2, 4);
    u.set16(12, 1);
    u.set32(24, 43 * 32 * 65536);
    u.set32(28, 55 * 32 * 65536);
    u.set16(0xd6, 0xffff);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Missing kept-order cases");
    unsigned changed = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<8> a;
        trace.read(a.bytes);
        const int x = a.i16(0), y = a.i16(2);
        const unsigned address = 0x8352f0 + x*128 + y;
        const unsigned occupancy = 0x6d3920 + x*128 + y;
        auto& text = f->text.rows;
        auto& deps = f->world.tables.vdepend.bytes;
        auto& fire = f->step.fire_852510.bytes;
        auto& overlay = f->world.map.layers.ovl;
        const auto row = (address - 0x85ef60) / 80;
        if (row < text.size()) text[row].at((address - 0x85ef60) % 80) = char(a.bytes[4]);
        else if (address - 0x8532e0 < deps.size()) deps[address - 0x8532e0] = a.bytes[4];
        else if (address - 0x852510 < fire.size()) fire[address - 0x852510] = a.bytes[4];
        else if (address - 0x8464f0 < s.grid_8464f0.size()) s.grid_8464f0[address - 0x8464f0] = a.bytes[4];
        else if (address - 0x84a500 < overlay.size()) overlay[address - 0x84a500] = a.bytes[4];
        else if (address - 0x83a4d0 < s.grid_83a4d0.size()) s.grid_83a4d0[address - 0x83a4d0] = a.bytes[4];
        else if (address - 0x83e4e0 < s.grid_83e4e0.bytes.size()) s.grid_83e4e0.bytes[address - 0x83e4e0] = a.bytes[4];
        else if (address - 0x85a760 < s.grid_85a760.size()) s.grid_85a760[address - 0x85a760] = a.bytes[4];
        else if (a.bytes[4]) throw std::runtime_error("Nonzero byte in unused work area");
        if (a.bytes[4] == 1) {
            if (occupancy < 0x6e75c0) f->step.editor.macro_land.bytes.at(occupancy - 0x6d7990) = a.bytes[5];
            else s.rows_6e75c0.at((occupancy - 0x6e75c0) / 0x2ef4).bytes.at((occupancy - 0x6e75c0) % 0x2ef4) = a.bytes[5];
        }
        s.grid_8352f0.fill(a.bytes[6]);
        u.set16(0x82, 0xffff);
        legion::keep_vehicle_order(f->context, 0, 1, -1, -1, x, y);
        trace.bytes(u.bytes, "kept order " + std::to_string(i));
        changed += u.i16(0x7a) != x || u.i16(0x7c) != y;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " kept orders and " << changed << " destination searches\n";
    return 0;
}
