#include "step_fixture.hpp"
#include "reference.hpp"
#include <algorithm>
#include <iostream>

int verify_occupancy(const char* reference, const char* app) {
    auto f = std::make_unique<check::StepFixture>(app);
    auto& s = f->start;
    auto& air = s.grid_83a4d0;
    auto& ground = f->world.mission->grids.coordinate_types;
    auto& editor = f->step.editor;
    auto& unit = f->world.units[1];
    s.field_6e5b38 = s.field_75ba10 = s.field_668ccc = s.field_803c40 = 1;
    s.field_6df0f8 = 3;
    Reference trace(reference);
    legion::Record<4> count;
    trace.read(count.bytes);
    if (count.u32(0) != 1280) throw std::runtime_error("Incomplete occupancy reference");
    for (unsigned i = 0; i < count.u32(0); ++i) {
        legion::Record<5> input;
        trace.read(input.bytes);
        const auto [x, y, wide, mark, flying] = input.bytes;
        const auto name = "case " + std::to_string(i) + " ";
        f->world.tables.units[12].set16(0x1c, wide);
        unit = {};
        unit.set16(0, 2);
        unit.set16(2, 12);
        unit.set16(12, 1);
        unit.set32(0x10, 25 << 16);
        unit.set16(0x14, 30);
        unit.set32(0x18, (x * 32 + 16) << 16);
        unit.set32(0x1c, (y * 32 + 16) << 16);
        unit.set32(0x38, flying << 16);
        for (auto field : {0x46, 0x48, 0xa0}) unit.set16(field, 0xffff);
        unit.set32(0xc8, 0x452f10);
        auto left = std::span(editor.macro_tiles.bytes).last(116);
        auto right = std::span(editor.macro_land.bytes).first(16);
        std::ranges::fill(left, mark);
        editor.field_6d3914.bytes.fill(mark);
        ground.fill(mark);
        editor.macro_height.bytes.fill(mark);
        editor.field_6d7984.bytes.fill(mark);
        std::ranges::fill(right, mark);
        air.fill(mark);
        legion::update_vehicles(f->context);
        trace.bytes(unit.bytes, name + "unit");
        trace.bytes(left, name + "0x6d38a0");
        trace.bytes(editor.field_6d3914.bytes, name + "0x6d3914");
        trace.bytes(ground, name + "ground");
        trace.bytes(editor.macro_height.bytes, name + "0x6d7920");
        trace.bytes(editor.field_6d7984.bytes, name + "0x6d7984");
        trace.bytes(right, name + "0x6d7990");
        trace.bytes(air, name + "air");
    }
    trace.finish();
    std::cout << "Matched " << count.u32(0) << " vehicle occupancy updates at both map edges\n";
    return 0;
}
