#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_computer_base(const char* reference, const char* app) {
    Reference trace(reference);
    auto fixture = std::make_unique<check::StepFixture>(app);
    auto& f = *fixture;
    auto& s = f.start;
    auto& w = f.world.objects;
    auto& r = s.team_rows;
    auto& step = f.step;
    auto& g = w.mission.grids;
    s.field_668ccc = s.field_75ba10 = s.field_803c40 = s.field_4aee00 = s.field_87aa30 = 1;
    s.field_834f88 = 6;
    s.field_803c48 = 3;
    s.field_6e5b38 = 0xffff;
    f.options.mode = 1;
    w.field_6df3b0 = 1;
    w.width = 20;
    w.height = 15;
    for (unsigned i = 0; i < 16384; ++i) w.mission.inverse[i] = ((i & 127) << 16) | (i >> 7);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty computer base reference");
    unsigned built = 0, flags = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<16> a;
        trace.read(a.bytes);
        const auto seed = a.u32(0);
        const auto mode = a.u16(4), t = a.u16(6), side = a.u16(8), terrain = a.u16(10);
        const auto tag = "base " + std::to_string(i) + " seed " + std::to_string(seed) + " ";
        f.world.cursors.seed(seed);
        w.mode_83e4d0 = mode;
        s.field_879cb0 = t;
        s.field_8781e0[t] = 3;
        s.field_665660[t] = 4;
        s.field_5bb500[t] = 10;
        s.field_875160[t] = 0;
        s.field_8753d0[t] = 88;
        r.field_6df140[t] = side;
        r.field_85e7d0[t] = r.field_716640[t] = r.field_716660[t] = 0;
        r.field_7f7df0[t] = 55;
        r.field_70d840[t] = 56;
        r.field_70d860[t] = 57;
        s.field_70db40[t] = 58;
        s.field_773440[t] = s.field_77b460[t] = s.field_77b470[t] = s.field_77b480[t] = 0;
        r.field_834a00[t] = 250000;
        r.field_853050[40*t] = 0;
        r.field_716640[1] = a.u16(12);
        r.field_716660[1] = a.u16(14);
        r.field_66ccf2 = terrain == 0 ? 0 : 1;
        g.grid_668cf0.fill(0);
        g.grid_70e620.fill(0);
        s.grid_78bdd0.fill(0);
        s.grid_8464f0.fill(0);
        g.coordinate_types.fill(0);
        s.grid_8352f0.fill(terrain <= 1 ? 1 : 3);
        if (terrain >= 2) {
            for (int x = 46; x < 46 + 24 - 4*terrain; ++x)
                for (int y = 46; y < 46 + 24 - 4*terrain; ++y)
                    s.grid_8352f0[128*x + y] = 1;
        }
        w.layers.t.fill(0);
        w.slots[0] = {};
        w.last = -1;
        f.world.buildings[0] = {};
        r.field_716d70.fill(0xffff);
        s.field_83a402 = s.field_4b5b78 = 0;
        f.loop.calls_index = 0;
        f.display.field_8564ec = 0;
        step.base_x_4e0ae0.fill(0x4747);
        step.base_y_4e0938.fill(0x4646);
        step.base_scores_4e0a00.fill(0x45454545);
        legion::update_computer_players(f.context);
        for (auto v : step.base_x_4e0ae0) trace.check(v, 2, tag + "candidate x");
        for (auto v : step.base_y_4e0938) trace.check(v, 2, tag + "candidate y");
        for (auto v : step.base_scores_4e0a00) trace.check(v, 4, tag + "score");
        trace.check(s.field_5bcd74, 4, tag + "team");
        trace.check(f.world.cursors.effects.state(), 4, tag + "effects cursor");
        trace.check(f.world.cursors.main.state(), 4, tag + "main cursor");
        trace.check(f.display.field_8564ec, 4, tag + "display");
        trace.check(s.field_879cb0, 2, tag + "turn");
        trace.check(w.last, 2, tag + "last effect");
        trace.check(s.field_83a402, 2, tag + "last building");
        trace.check(r.field_66ccf2, 2, tag + "bases");
        for (auto v : {r.field_85e7d0[t], r.field_716640[t], r.field_716660[t], r.field_7f7df0[t],
                       r.field_716d70[t], r.field_70d840[t], r.field_70d860[t], s.field_70db40[t],
                       s.field_773440[t], s.field_77b460[t], s.field_77b470[t], s.field_77b480[t],
                       s.field_875160[t]})
            trace.check(v, 4, tag + "team fields");
        trace.check(r.field_834a00[t], 4, tag + "cash");
        trace.bytes(f.world.buildings[0].bytes, tag + "building");
        trace.bytes(w.slots[0].bytes, tag + "flag");
        trace.bytes(w.layers.t, tag + "tile");
        trace.bytes(s.grid_8352f0, tag + "ground");
        trace.bytes(s.grid_8464f0, tag + "owner");
        trace.bytes(s.grid_78bdd0, tag + "radar");
        trace.bytes(g.grid_668cf0, tag + "redraw");
        trace.bytes(g.grid_70e620, tag + "delay");
        built += r.field_716d70[t] != 0xffff;
        flags += w.last == 0;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " computer turns with " << built
              << " new bases and " << flags << " flags\n";
    return 0;
}
