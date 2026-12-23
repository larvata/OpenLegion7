#include "step_fixture.hpp"
#include "unit_update.hpp"
#include "reference.hpp"
#include <iostream>

int verify_overrun(const char* reference, const char* app) {
    auto f = std::make_unique<check::StepFixture>(app);
    auto& w = f->world.objects;
    auto& s = f->start;
    auto& q = s.commands;
    auto& step = f->step;
    s.field_668ccc = s.field_803c40 = s.field_4aee00 = s.field_6e5b38 = 1;
    s.field_83a402 = 0;
    s.field_7168ce = w.camera_x = 40;
    s.field_71693e = w.camera_y = 30;
    w.width = 20;
    w.height = 15;
    Reference trace(reference);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty overrun reference");
    unsigned mines = 0, crushed = 0, orders = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<24> a;
        trace.read(a.bytes);
        w.slots.fill({});
        w.last = -1;
        w.audio.channel_sources.fill(-1);
        q.field_671a20.bytes.fill(0);
        q.field_66ccf0 = q.field_4af798 = q.field_4af79c = 0;
        step.command_773410.bytes.fill(0);
        step.field_9e2d80 = 0;
        w.random.seed(a.u32(0));
        f->world.cursors.seed(a.u32(0));
        w.field_6df3b0 = a.u32(4);
        s.reset.field_71667c = a.u16(10);
        s.field_6df0f8 = a.u16(12);
        w.layers.t.fill(0);
        const unsigned pos = a.u16(14) * 2;
        w.layers.t.at(pos) = a.bytes[16];
        w.layers.t.at(pos + 1) = a.bytes[17];
        auto& grid = w.mission.grids.coordinate_types;
        grid.fill(0);
        grid.at(a.u16(18)) = 2;
        if (a.bytes[22]) grid.at(a.u16(20)) = a.bytes[22];
        for (auto& u : w.units.first(3)) trace.read(u.bytes);
        const auto tag = "overrun " + std::to_string(i) + " ";
        legion::ground_contact(f->context, a.i16(8));
        for (auto v : {w.random.state(), f->world.cursors.effects.state(), f->world.cursors.main.state(),
                       q.field_4af798, q.field_4af79c, step.field_9e2d80})
            trace.check(v, 4, tag + "state");
        trace.check(std::uint16_t(w.last), 2, tag + "last");
        trace.check(q.field_66ccf0, 2, tag + "count");
        for (auto v : w.audio.channel_sources) trace.check(v, 4, tag + "channel");
        for (unsigned channel = 0; channel < 8; ++channel) {
            unsigned voice = 0;
            if (channel && w.audio.active()) {
                const auto& v = w.audio.output().effects.voices[channel - 1];
                if (v.channel.mask1) {
                    unsigned id = 0xff;
                    for (unsigned index : {3, 57}) {
                        const auto& slot = w.audio.mission_effects().slots[index];
                        const auto& sample = w.audio.sample_bank().at(slot.handle);
                        if (sample && sample->pcm.data() == v.samples.data()) id = index;
                    }
                    voice = id | (v.channel.level << 8) | (v.channel.pan << 16);
                }
            }
            trace.check(voice, 4, tag + "voice " + std::to_string(channel));
        }
        trace.bytes(std::span(q.field_671a20.bytes).first(168), tag + "orders");
        trace.bytes(step.command_773410.bytes, tag + "packet");
        trace.rows(w.units.first(3), tag + "unit");
        trace.bytes(w.layers.t, tag + "terrain");
        trace.rows(std::span(w.slots).first(8), tag + "effect");
        crushed += w.units[1].i32(0x10) < 0;
        mines += w.last != -1;
        orders += q.field_66ccf0;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " contacts, " << crushed << " crushed targets, "
              << mines << " mines and " << orders << " orders\n";
    return 0;
}
