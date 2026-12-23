#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_effect_motion(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& w = f->world.objects;
    auto& grid = w.mission.grids;
    auto& q = f->queue;
    w.camera_y = 30;
    w.width = 20;
    w.height = 15;
    w.origin_x = 16;
    w.origin_y = 4;
    w.bank_variables = {{0x7166b8, 109}, {0x7fbe40, 110}, {0x804060, 111}};
    f->start.grid_8352f0[50*128+38] = 64;
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty effect reference");
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<8> args;
        trace.read(args.bytes);
        w.mission.terrain = args.i16(0);
        const auto mode = args.u16(2);
        f->settings.field_5474a0 = mode;
        f->start.reset.field_4af814 = mode & 1;
        w.camera_x = args.i16(4);
        f->world.cursors.effects.set_state(args.u16(6));
        w.last = -1;
        f->step.field_6dd174 = 0;
        w.slots.fill({});
        grid.grid_668cf0.fill(0);
        grid.grid_70e620.fill(0);
        w.create(0, 2, 1550, 1192);
        w.create(1, 2, 1568, 1216);
        w.create(12, 2, 1504, 1216);
        w.create(30, 2, 1488, 1216);
        w.create(13, 2, 1512, 1216);
        w.slots[4].set32(0x40, -0x8400);
        w.slots[4].set32(0x44, 0x12000);
        w.create(14, 2, 1512, 1232);
        w.create(36, 2, 1520, 1248);
        w.create(32, 2, 1506, 1158);
        w.slots[7].set32(0x40, 150);
        w.create(32, 2, 1552, 953);
        w.create(32, 2, 1569, 958);
        if (w.mission.terrain == 3) {
            w.create(35, 2, 1600, 1216);
            w.create(39, 2, 1600, 1216);
        }
        for (int n = 0; n < 80; ++n) {
            q.count = 0;
            w.update(n & 7, &f->context);
            f->list.count = 0;
            w.collect(f->list, q, {0, 0, 0, 0, mode});
            f->list.sort();
            w.draw(f->list, q, mode);
            const auto tag = "sequence " + std::to_string(i) + " frame " + std::to_string(n) + " ";
            trace.check(f->world.cursors.effects.state(), 4, tag + "effects cursor");
            trace.check(w.last, 2, tag + "high index");
            trace.check(f->step.field_6dd174, 2, tag + "ticks");
            trace.check(f->list.count, 2, tag + "list size");
            trace.check(q.count, 4, tag + "commands");
            trace.rows(std::span(q.commands).first(q.count), tag + "command");
            trace.rows(std::span(w.slots).first(16), tag + "effect");
            if (!(n & 7)) {
                trace.bytes(grid.grid_668cf0, tag + "redraw");
                trace.bytes(grid.grid_70e620, tag + "countdown");
            }
        }
    }
    trace.finish();
    std::cout << "Matched " << 80*size.u32(0) << " effect updates, sorted draws and redraws\n";
    return 0;
}
