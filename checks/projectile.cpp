#include "battlefield.hpp"
#include <bit>
#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_projectile(const char* reference, const char* app) {
    auto fixture = std::make_unique<check::StepFixture>(app);
    auto& f = *fixture;
    auto& w = f.world.objects;
    auto& s = f.start;
    auto& r = s.team_rows;
    auto& grid = w.mission.grids;
    auto& q = f.queue;
    legion::Battlefield renderer;
    w.renderer = &renderer;
    auto& stats = s.reset.counters_40f5c0;
    auto& globals = f.step.globals;
    s.field_668ccc = s.field_4aee00 = s.field_803c40 = 1;
    s.field_75ba10 = 2;
    s.field_83a402 = 1;
    s.field_6e5b38 = 3;
    s.field_7168ce = w.camera_x = 40;
    s.field_71693e = w.camera_y = 30;
    w.width = 20;
    w.height = 15;
    w.origin_x = 16;
    w.origin_y = 4;
    w.mode_83e4d0 = 2;
    s.field_6cc850 = 1;
    f.step.bank_6683e0 = 55;
    f.step.bank_66cdb8 = 56;
    f.graphics.panels.tfire = 71;
    f.graphics.panels.rocket = 72;
    f.graphics.panels.bang1 = 73;
    f.graphics.panels.mmmiss = 74;
    f.graphics.panels.ctfred = 76;
    w.bank_variables = {{0x858510, 72}, {0x67fdc0, 75}};
    s.offsets.load(app);
    f.step.fonts = f.world.fonts;
    globals.field_90aad0[2] = 1;
    globals.field_9e2d90[2] = 0;
    w.layers.o.fill(0);
    for (unsigned i = 0; i < 16384; ++i) {
        w.mission.inverse[i] = ((i & 127) << 16) | (i >> 7);
        s.grid_6e0e80[i] = i % 197 + 1;
    }
    Reference trace(reference);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty projectile reference");
    unsigned orders = 0, kills = 0, awards = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<56> a;
        trace.read(a.bytes);
        const auto tag = "case " + std::to_string(i) + " type " + std::to_string(a.u16(10)) + " ";
        q.count = 0;
        f.step.alerts = {};
        f.step.message = {};
        s.field_83a3f0 = 0;
        w.layers.o[0x67f740 - 0x67bd90] = a.bytes[52];
        s.field_668ccc = a.u16(54);
        w.slots.fill({});
        renderer.count = 0;
        w.last = -1;
        w.field_6df3b0 = a.u32(0);
        w.random.seed(a.u32(0));
        f.world.cursors.seed(a.u32(0));
        s.field_6df0f8 = a.u16(12);
        f.settings.field_5474a0 = a.u16(14);
        const int x = a.i16(16), y = a.i16(18), cell = (x >> 5) * 128 + (y >> 5);
        w.layers.t.fill(0);
        w.layers.t.at(2 * cell) = a.bytes[32];
        w.layers.t.at(2 * cell + 1) = a.bytes[33];
        s.grid_8352f0.fill(a.u16(8) >= 5);
        s.grid_8352f0.at(cell) = a.u16(30);
        grid.grid_668cf0.fill(0);
        grid.grid_70e620.fill(0);
        grid.grid_66da10.fill(0);
        s.grid_85a760.fill(0);
        for (unsigned j = 0; j < 16384; ++j) {
            grid.grid_672d80[j * 2] = 18;
            grid.grid_672d80[j * 2 + 1] = 0;
        }
        w.mission.terrain = a.u16(34);
        s.reset.field_71667c = a.u16(36);
        s.reset.field_4af814 = 0;
        s.commands.field_66ccf0 = 0;
        s.commands.field_671a20.bytes.fill(0);
        s.commands.field_4af798 = s.commands.field_4af79c = 0;
        w.audio.channel_sources.fill(0);
        f.step.field_6dd174 = 17;
        r.field_8046d0[1] = a.u16(38);
        r.field_66d8f0[1] = a.u16(38) + 1;
        r.field_6dd180[2] = a.u16(40);
        r.field_6dd2a0[2] = a.u16(40) + 1;
        r.field_719f90[2] = a.u16(40) + 2;
        s.reset.counters_40f5f6[10][2] = a.u16(42);
        globals.field_9dbbd0[2] = 7;
        r.field_835260.fill(0);
        r.field_7f7e00.fill(0);
        r.field_834a00.fill(0);
        for (unsigned j = 0; j < r.field_834a80.size(); ++j)
            r.field_834a80[j] = j & 1 ? 0x37 : 0xfffc;
        r.field_7f7e00[2] = a.u32(48);
        stats.fill({});
        for (auto& b : w.buildings.first(2)) trace.read(b.bytes);
        for (auto& u : w.units.first(4)) trace.read(u.bytes);
        if (a.i16(8) == 2 || a.i16(8) == 4) {
            const bool building = w.units[2].i16(0x46) == 1;
            const int b = building ? 1 : -1, u = building ? -1 : 1;
            if (a.i16(8) == 2) legion::apply_damage(f.context, b, u, a.u32(4));
            else legion::receive_damage(f.context, b, u, a.u32(4), a.u32(44));
        } else {
            w.create(a.i16(10), 2, x, y, a.i16(24), a.i16(26));
            auto& o = w.slots[0];
            o.set32(0x58, a.u16(20));
            o.set32(0x88, o.u32(0x88) - a.u16(22));
            o.set32(0x10, o.u32(0x10) + a.u32(44));
            o.set32(0x8c, a.i16(28));
            o.set32(0x40, 0x80001);
            o.set32(0x44, -0x48003);
            if (a.i16(8) == 3) {
                o.set32(0x5c, a.u32(4));
                w.update(a.i16(12), &f.context);
            }
            if (a.u16(8) == 6) {
                s.field_9e2d84 = 0;
                f.settings.field_50748c = a.u16(38);
                f.settings.field_5474a4 = a.u16(40);
                s.grid_8464f0.at(cell) = a.bytes[28];
                if (o.i32(4) == 16) {
                    o.set32(0x58, o.u32(0x58) << 16);
                    w.slots[1].set32(0x10, w.units[0].u32(24));
                    o.set32(0x68, w.units[1].i16(26));
                    o.set32(0x6c, w.units[1].i16(30));
                    o.set32(0x60, a.u32(4));
                    o.set32(0x5c, a.u32(48));
                } else if (o.i32(4) == 34) {
                    o.set32(0x50, o.u32(0x10));
                    o.set32(0x54, o.u32(0x14));
                    o.set32(0x64, a.u32(4));
                    o.set32(0x70, a.u32(4));
                    o.set32(0x3c, 12);
                    o.set32(0x38, 16);
                    o.set32(0x5c, a.u32(48));
                }
            }
            if (a.u16(8) == 7) {
                const auto word = a.u16(4);
                f.step.message.timer_834f80 = s.field_834f88 = f.graphics.panels.overlays.field_834f8a = word;
                s.field_834f90 = s.commands.field_834f94 = s.field_834fb0 = word;
                f.graphics.screen.field_834fb2 = f.graphics.screen.field_834fb4 = word;
                f.step.field_835034 = f.step.message.length_8350e0 = word;
                s.field_834f84 = f.step.bank_834f8c = f.graphics.tiles.last = a.u32(4);
                auto pattern = [&](auto& words) {
                    for (unsigned j = 0; j < words.size(); ++j) words[j] = a.u16(4 + 2 * (j & 1));
                };
                auto& thumbnail = f.step.preview_8319f0.bytes;
                for (unsigned j = 0; j < thumbnail.size(); ++j) thumbnail[j] = a.bytes[4 + (j & 3)];
                r.field_834a00.fill(a.u32(4));
                auto& sent = f.step.sent_834a20.bytes;
                for (unsigned j = 0; j < sent.size(); ++j) sent[j] = a.bytes[4 + (j & 3)];
                pattern(r.field_834a80);
                pattern(r.field_834fa0);
                pattern(s.field_835040);
                pattern(s.field_835060);
                pattern(r.field_8350d0);
                legion::check_impact(f.context, 0);
            } else if (a.u16(8) >= 5) {
                if (a.u16(8) == 5) o.set32(0x60, a.u32(4));
                if (o.i32(4) == 2) o.set32(0x34, 0);
                w.update(a.i16(12), &f.context);
                if (o.i32(0)) w.draw_callback(0, q, a.u16(14), &f.context);
            } else if (a.i16(8) == 1) legion::check_impact(f.context, 0);
            else w.draw_callback(0, q, a.u16(14), &f.context);
        }
        if (a.u16(8) == 6) trace.check(s.field_9e2d84, 4, tag + "capture");
        trace.check(f.step.alerts.text_909500, 4, tag + "verb");
        trace.check(f.step.alerts.write_92ab58, 4, tag + "report index");
        trace.bytes(f.step.alerts.ring_90a5c0.bytes, tag + "report");
        trace.check(s.field_83a3f0, 2, tag + "major");
        trace.check(f.step.message.duration_859526, 2, tag + "duration");
        trace.check(f.step.message.length_8350e0, 2, tag + "length");
        trace.bytes(f.step.message.text_66d1a0.bytes, tag + "message");
        for (auto state : {w.random.state(), f.world.cursors.effects.state(), f.world.cursors.main.state(),
                           std::uint32_t(s.reset.field_4af814), s.commands.field_4af798, s.commands.field_4af79c,
                           globals.field_9dbbd0[2]})
            trace.check(state, 4, tag + "state");
        for (auto* row : {&r.field_7f7e00, &r.field_835260, &r.field_834a00, &stats[5], &stats[1], &stats[2], &stats[6]})
            for (auto v : *row) trace.check(v, 4, tag + "progress");
        for (auto v : w.audio.channel_sources) trace.check(v, 4, tag + "channel");
        trace.check(f.step.field_6dd174, 2, tag + "tick");
        for (auto v : r.field_834a80) trace.check(v, 2, tag + "unit counts");
        trace.check(s.commands.field_66ccf0, 2, tag + "head");
        trace.bytes(std::span(s.commands.field_671a20.bytes).first(42 * 5), tag + "damage orders");
        trace.check(w.last, 2, tag + "high index");
        trace.rows(w.buildings.first(2), tag + "building");
        trace.rows(w.units.first(4), tag + "unit");
        trace.rows(std::span(w.slots).first(14), tag + "effect");
        trace.check(q.count, 4, tag + "command count");
        trace.rows(std::span(q.commands).first(q.count), tag + "command");
        trace.bytes(std::span(w.layers.t).subspan(cell * 2, 2), tag + "terrain");
        trace.bytes(grid.grid_668cf0, tag + "redraw");
        trace.bytes(grid.grid_70e620, tag + "countdown");
        trace.bytes(grid.grid_66da10, tag + "seen");
        trace.bytes(s.grid_85a760, tag + "radar");
        trace.bytes(grid.grid_672d80, tag + "light");
        trace.check(renderer.count, 4, tag + "smoke count");
        for (unsigned k = 0; k < renderer.count; ++k) {
            const auto& p = renderer.smoke.at(k);
            legion::Record<32> state;
            state.set32(0, std::bit_cast<std::uint32_t>(p.x));
            state.set32(4, std::bit_cast<std::uint32_t>(p.y));
            state.set32(12, std::bit_cast<std::uint32_t>(p.dx));
            state.set32(16, std::bit_cast<std::uint32_t>(p.dy));
            state.set32(24, p.life);
            state.set32(28, p.age);
            trace.bytes(state.bytes, tag + "smoke " + std::to_string(k));
        }
        orders += s.commands.field_66ccf0;
        kills += stats[1][2];
        awards += r.field_834a00[2] != (a.u16(8) == 7 ? a.u32(4) : 0);
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " projectile and damage cases, " << orders
              << " orders, " << kills << " unit credits, " << awards << " cash awards\n";
    return 0;
}
