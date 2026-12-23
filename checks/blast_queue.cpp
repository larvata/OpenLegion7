#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_blast_queue(const char* reference, const char* app) {
    auto f = std::make_unique<check::StepFixture>(app);
    auto& w = f->world.objects;
    auto& s = f->start;
    auto& q = s.commands;
    auto& step = f->step;
    f->world.tables.load_rules(app);
    s.field_668ccc = s.field_803c40 = s.field_6df0f8 = 1;
    w.field_6df3b0 = 5;
    Reference trace(reference);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty blast reference");
    unsigned orders = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<16> a;
        trace.read(a.bytes);
        w.slots.fill({});
        w.last = 0;
        w.flag_6df3d4 = 0;
        w.flag_9d6304 = 1;
        q.field_668910 = q.field_83a3f6 = q.field_4af798 = q.field_4af79c = 0;
        q.field_671a20.bytes.fill(0);
        std::fill_n(q.field_79fdf0.bytes.begin(), 64 * 44, 0);
        step.command_773410.bytes.fill(0);
        step.field_9e2d80 = 0;
        w.random.seed(a.u32(0));
        q.field_66ccf0 = a.u16(4);
        q.field_834f94 = a.u16(6);
        s.reset.field_71667c = a.u16(8);
        w.field_9d5a20[2] = a.u16(10);
        s.field_4aee00 = a.u16(12);
        s.field_83a402 = s.field_6e5b38 = a.u16(14);
        for (auto& b : w.buildings.first(15)) trace.read(b.bytes);
        for (auto& u : w.units.first(15)) trace.read(u.bytes);
        trace.read(w.slots[0].bytes);
        const auto tag = "blast " + std::to_string(i) + " ";
        auto targets = [&](const std::string& stage) {
            trace.check(w.random.state(), 4, tag + stage + "random");
            trace.check(std::uint16_t(w.last), 2, tag + stage + "last");
            trace.rows(w.buildings.first(15), tag + stage + "building");
            trace.rows(w.units.first(15), tag + stage + "unit");
            trace.rows(std::span(w.slots).first(32), tag + stage + "effect");
        };
        w.update_type29(0, 1, &f->context);
        trace.check(q.field_66ccf0, 2, tag + "head");
        trace.check(q.field_668910, 2, tag + "last order");
        trace.check(q.field_4af798, 4, tag + "sent");
        trace.check(q.field_4af79c, 4, tag + "total");
        trace.check(step.field_9e2d80, 4, tag + "size");
        trace.bytes(q.field_671a20.bytes, tag + "ring");
        trace.bytes(step.command_773410.bytes, tag + "packet");
        targets("submit ");
        unsigned count = 0;
        for (unsigned j = a.u16(4); j != q.field_66ccf0; j = (j + 1) & 63) {
            const auto* from = q.field_671a20.bytes.data() + j * 42;
            auto* to = q.field_79fdf0.bytes.data() + 44 * count++;
            to[0] = from[0];
            to[1] = 1;
            std::copy_n(from + 2, 38, to + 4);
        }
        orders += count;
        q.field_66d910.set16(0, count);
        s.field_804310 = std::uint16_t(w.last);
        legion::execute_messages(f->context);
        trace.check(s.reset.field_71667c, 2, tag + "mode");
        trace.check(q.field_66d910.u16(0), 2, tag + "count");
        trace.bytes(std::span(q.field_79fdf0.bytes).first(64 * 44), tag + "incoming");
        targets("receive ");
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " blast passes and " << orders << " received hits\n";
    return 0;
}
