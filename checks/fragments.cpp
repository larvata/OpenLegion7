#include "battlefield.hpp"
#include "step_fixture.hpp"
#include "reference.hpp"
#include "unit_update.hpp"
#include <iostream>

int verify_fragments(const char* reference, const char* app) {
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
    w.bank_variables = {{0x7166b8, 109}, {0x7fbe40, 110}};
    legion::Battlefield renderer;
    w.renderer = &renderer;
    f->start.grid_8352f0.fill(1);
    f->start.grid_8352f0[50*128+38] = 0;
    auto& p = f->graphics.panels;
    p.frag1 = 111;
    p.frag2 = 112;
    p.frag3 = 113;
    p.frag4 = 114;
    p.frag1a = 115;
    p.frag2a = 116;
    p.frag3a = 117;
    p.frag4a = 118;
    p.unitfr1 = 119;
    p.unitfr2 = 120;
    p.unitfr3 = 121;
    p.unitfr4 = 122;
    p.unitfr5 = 123;
    p.burn = 124;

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
        w.random.seed(0x12345678);
        w.field_4b652c = 0;
        renderer.count = 0;
        w.create(6, 2, 1488, 1216);
        w.create(5, 2, 1506, 1222);
        w.create(7, 2, 1524, 1228);
        w.create(22, 2, 1542, 1234);
        w.create(23, 2, 1560, 1216);
        w.create(24, 2, 1578, 1222);
        w.create(25, 2, 1596, 1228);
        w.create(21, 2, 1614, 1234);
        w.create(9, 2, 1632, 1216);
        w.create(8, 2, 1650, 1222);
        w.create(10, 2, 1668, 1228);
        w.create(37, 2, 1686, 1234);
        w.create(37, 2, 1704, 1216);
        w.create(37, 2, 1722, 1222);
        w.create(37, 2, 1740, 1228);
        for (int n = 0; n < 80; ++n) {
            q.count = 0;
            w.field_6df3b0 = n;
            w.update(n & 7, &f->context);
            f->list.count = 0;
            w.collect(f->list, q, {0, 0, 0, 0, mode});
            f->list.sort();
            w.draw(f->list, q, mode, &f->context);
            const auto tag = "sequence " + std::to_string(i) + " frame " + std::to_string(n) + " ";
            trace.check(f->world.cursors.effects.state(), 4, tag + "effects cursor");
            trace.check(w.random.state(), 4, tag + "random");
            trace.check(renderer.count, 4, tag + "smoke particles");
            trace.check(w.field_4b652c, 4, tag + "burn draws");
            if (w.last >= 64) throw std::runtime_error(tag + "short reference");
            trace.check(w.last, 2, tag + "high index");
            trace.check(f->step.field_6dd174, 2, tag + "ticks");
            trace.check(f->list.count, 2, tag + "list size");
            trace.check(q.count, 4, tag + "commands");
            trace.rows(std::span(q.commands).first(q.count), tag + "command");
            trace.rows(std::span(w.slots).first(64), tag + "effect");
            if (!(n & 7)) {
                trace.bytes(grid.grid_668cf0, tag + "redraw");
                trace.bytes(grid.grid_70e620, tag + "countdown");
            }
        }
    }
    auto& memory = f->graphics.memory;
    f->step.graphics_memory = &memory;
    memory.arena.resize(0x100000);
    memory.allocate(0x101, true);
    for (auto* index : {&p.metal3, &p.ctfblue_839310, &p.ctfblue, &p.ctfred, &p.ctfgreen,
                        &p.ctfyel, &p.ctfblack, &p.ctfwhite, &p.ctfblue_83932c})
        *index = memory.allocate(0x10103, true);
    w.last = 0;
    w.field_6df3b0 = 0;
    auto& slot = w.slots[0];
    for (unsigned address = 0x839300; address < 0x839330; ++address) {
        if (address >= 0x839304 && address < 0x839310) continue;
        slot = {};
        slot.set32(0, 1);
        slot.set32(4, 37);
        slot.set32(0x10, 4092u << 16);
        slot.set32(0x14, (address - 0x8392f0 - 1) << 21);
        slot.set32(0x58, 3);
        slot.set32(0x5c, 1);
        slot.set32(0x88, 4);
        slot.set32(0x9c, 0x45eea0);
        w.update(5, &f->context);
        const auto tag = "type 37 at " + std::to_string(address);
        trace.check(legion::terrain_byte(f->context, address - 0x8352f0, "0x45ef72"), 1, tag + " bank");
        trace.bytes(slot.bytes, tag + " effect");
    }
    trace.finish();
    std::cout << "Matched " << 80*size.u32(0) << " fragment and burn updates, sorted draws, redraws and 36 pointer reads\n";
    return 0;
}
