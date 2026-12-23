#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_player_list(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& s = f->start;
    auto& w = f->world.objects;
    auto& step = f->step;
    auto& g = w.mission.grids;
    step.fonts = f->world.fonts;
    step.bank_83a340 = 0x150000;
    step.bank_6683e0 = 0x160000;
    s.field_668ccc = 1;
    s.field_7168ce = w.camera_x = 44;
    s.field_71693e = w.camera_y = 53;
    w.width = 20;
    w.height = 15;
    for (unsigned i = 1; i <= 6; ++i) {
        std::string name = "Team " + std::to_string(i);
        std::copy(name.begin(), name.end(), s.team_rows.names[i].bytes.begin());
        s.team_rows.field_835260[i] = i - 1;
        s.reset.counters_40f5c0[6][i] = 131*i - 179;
    }
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty roster reference");
    unsigned commands = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<12> a;
        trace.read(a.bytes);
        s.field_803c40 = a.u16(0);
        s.field_834f88 = a.u16(2);
        w.mode_83e4d0 = a.u16(4);
        s.reset.counters_40f5f6[10][1] = a.u16(6);
        f->settings.field_5474a4 = a.u16(8);
        f->graphics.screen.field_66d194 = a.u16(10);
        step.alerts.scratch_90a9d0.bytes.fill(0x11);
        f->queue.commands.fill({});
        f->queue.count = 0;
        f->loop.calls_index = 0;
        g.grid_668cf0.fill(0);
        g.grid_70e620.fill(0);
        legion::draw_player_list(f->context);
        const auto tag = "roster " + std::to_string(i) + " ";
        trace.bytes(step.alerts.scratch_90a9d0.bytes, tag + "text");
        trace.check(f->queue.count, 4, tag + "draw count");
        trace.rows(std::span(f->queue.commands).first(f->queue.count), tag + "draw");
        trace.bytes(g.grid_668cf0, tag + "redraw");
        trace.bytes(g.grid_70e620, tag + "delay");
        commands += f->queue.count;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " player lists and " << commands << " draw commands\n";
    return 0;
}
