#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_battle_cards(const char* reference, const char* app) {
    auto fixture = std::make_unique<check::StepFixture>(app);
    auto& f = *fixture;
    auto& w = f.world.objects;
    auto& s = f.start;
    auto& r = s.team_rows;
    auto& step = f.step;
    auto& q = s.commands;
    auto& g = w.mission.grids;
    auto& screen = f.graphics.screen;
    auto& alerts = step.alerts;
    auto& line = step.message;
    auto& counters = s.reset.counters_40f5f6;
    s.field_668ccc = s.field_75ba10 = s.field_4aee00 = 1;
    s.field_834f88 = 2;
    s.field_803c48 = 3;
    s.field_6df0f8 = 4;
    s.field_7168ce = 40;
    s.field_71693e = 30;
    screen.field_80315c = 20;
    screen.field_7166a4 = 15;
    r.field_6df140[2] = 1;
    r.names[1].set32(0, 0x646552);
    r.names[2].set32(0, 0x6e7553);
    r.field_835260[1] = 1;
    r.field_835260[2] = 4;
    s.field_5bcd74 = 1;
    s.profile.buildings.fill(0x707);
    s.profile.vehicles.fill(0xa0a);
    s.grid_6e0e80.fill(99);
    for (unsigned j = 0; j < 16384; ++j) w.mission.inverse[j] = ((j & 127) << 16) | (j >> 7);
    w.bank_variables = {{0x71b320, 11}, {0x78fdd0, 12}, {0x79fde0, 13}};
    int position = 62;
    for (auto card : {15,17,18,42,45}) w.deck.set16(2*(position++ & 63), card);
    for (unsigned i = 0; i < 23; ++i) {
        for (unsigned j = 0; j < 44; ++j) {
            if (j < 23) f.world.tables.depend.set16(2*(i*80+j), j % 3 ? 5 : 0);
            f.world.tables.vdepend.set16(2*(i*80+j), j % 4 ? 10 : 0);
        }
    }
    std::array<std::uint8_t, 768> palette{};
    step.palette_66cd44 = palette;
    Reference trace(reference);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (size.u32(0) < 53) throw std::runtime_error("Short battle card reference");
    unsigned orders = 0, effects = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<28> a;
        trace.read(a.bytes);
        const int card = a.u16(4), team = a.u16(8), owner = a.u16(10), slot = a.u16(12);
        const bool pickup = card & 0x8000;
        const auto tag = "case " + std::to_string(i) + (pickup ? " pickup " : " card ") + std::to_string(card & 0x7fff) + " ";
        g.grid_668cf0.fill(0);
        g.grid_70e620.fill(0);
        g.grid_66da10.fill(0);
        g.coordinate_types.fill(0);
        s.grid_85a760.fill(0);
        s.grid_78bdd0.fill(0);
        s.grid_8464f0.fill(0);
        s.grid_8352f0.fill(1);
        w.layers.t.fill(0);
        step.field_9014a0.fill(0xffff);
        step.field_9014a0.front() = 1;
        step.field_9014a0.back() = 2;
        for (unsigned j = 0; j < 16384; ++j) {
            g.grid_672d80[2*j] = 247;
            g.grid_672d80[2*j+1] = 0;
        }
        palette.fill(127);
        std::fill(w.units.begin(), w.units.end(), legion::Unit{});
        w.slots.fill({});
        q.field_671a20.bytes.fill(0);
        step.command_773410.bytes.fill(0);
        auto& msg = q.field_79fdf0;
        std::fill_n(msg.bytes.begin(), 44, 0);
        step.scratch_4dd968.bytes.fill(0);
        alerts = {};
        line = {};
        s.field_6df1b0.bytes.fill(0);
        s.rows_5bbd40.fill({});
        std::fill_n(s.pool.begin(), 16, legion::Record<100>{});
        s.head_665680 = 0x5bdbf0;
        for (int j = 0; j < 15; ++j) s.pool[j].set32(0, 0x5bdbf0+100*(j+1));
        s.field_8750d0.fill(0);
        s.field_75ba20.fill(0x1111);
        r.field_6df160.fill(0xffff);
        r.field_716d70.fill(0xffff);
        r.field_85e7d0.fill(0);
        r.field_77b490.fill(0);
        r.field_804700.fill(0);
        r.field_834a80.fill(0);
        r.field_852b20.fill(0xffff);
        r.field_754fb0.fill(0);
        r.field_6683f0.fill(0);
        w.audio.channel_sources.fill(-1);
        counters.fill({});
        counters[1][1] = 777;
        counters[1][2] = 222;
        r.field_834a00[1] = 12007;
        r.field_834a00[2] = 3251;
        w.field_4afad8 = 62;
        s.field_4b5650 = s.field_4b5bb0 = s.field_4b5bb4 = -1;
        q.field_4af798 = q.field_4af79c = step.field_9e2d80 = s.field_4b5bb8 = 0;
        w.audio.requested_order = s.field_4af678 = step.field_4afbb4 = step.field_9094b0 = 0;
        s.reset.field_90a264 = s.field_9d6300 = step.field_9d6338 = step.field_9d6334 = 0;
        step.field_909530 = step.field_909534 = step.field_994970 = step.field_994974 = 0;
        step.field_90a9c8 = step.field_9d6b5c = step.field_90a9c4 = step.field_9d6b58 = 0;
        q.field_66ccf0 = q.field_668910 = q.field_83a3f6 = screen.field_4c1dac = s.field_83a3f2 = 0;
        s.field_773408 = s.field_805a54 = w.flag_6df3d4 = 0;
        step.field_66cd60 = 1;
        line.timer_834f80 = 8;
        s.field_804310 = 0xffff;
        s.field_83a402 = 4;
        s.field_6e5b38 = 11;
        q.field_66d910.set16(0, 1);
        s.field_78bd70 = 1;
        s.field_858514 = 2;
        r.field_6dd208 = 3;
        r.field_6df160[0] = a.u16(22);
        r.field_6df160[1] = 1;
        r.field_6df160[2] = 2;
        w.field_6df3b0 = a.u32(0);
        w.random.seed(a.u32(0));
        f.world.cursors.seed(a.u32(0));
        s.field_803c40 = a.u16(6);
        if (!pickup) {
            s.field_75ba20.at(8*team + slot) = card;
            msg.set32(0, 0x1010b);
            msg.set16(4, (slot << 12) | (900 + card));
            msg.set16(6, (team << 12) | 1);
        }
        s.field_6cc850 = a.u16(14);
        r.field_716d70.at(owner) = a.u16(16);
        r.field_85e7d0.at(owner) = 3;
        r.field_834a80.at(80 * owner + a.u16(24)) = 1;
        r.field_852b20.at(80 * owner + a.u16(24)) = 1;
        r.field_804700.at(owner) = a.u16(18);
        alerts.write_92ab58 = a.u16(26);
        s.field_83a3f0 = a.u16(20);
        if (s.field_83a3f0) std::copy_n(f.text.rows.at(278).begin(), 80, line.text_66d1a0.bytes.begin());
        for (auto& u : w.units.first(12)) trace.read(u.bytes);
        for (auto& b : w.buildings.first(5)) trace.read(b.bytes);
        g.coordinate_types.at((w.units[1].i32(24) >> 21)*128 + (w.units[1].i32(28) >> 21)) = 2;
        auto words = [&](const auto& row, const char* name) {
            unsigned j = 0;
            for (auto v : row) trace.check(v, sizeof(v), tag + name + " " + std::to_string(j++));
        };
        if (pickup) {
            legion::Record<32> b;
            trace.read(b.bytes);
            const int x = b.i16(0), y = b.i16(2), cell = (x >> 5)*128 + (y >> 5);
            s.reset.field_4af8fc = 5;
            step.field_4b9d48 = 0x1111;
            r.field_85e7d0.at(owner) = b.u16(18);
            s.reset.counters_40f5c0[0].at(owner) = b.u16(28);
            w.mission.terrain = b.u16(6);
            s.reset.field_71667c = b.u16(10);
            s.field_6df0f8 = b.u16(14);
            s.grid_8352f0.at(cell) = b.bytes[8];
            g.grid_66da10.at(cell) = b.bytes[16];
            g.grid_672d80[0] = 255;
            g.grid_66da10[8] = 3;
            if (b.u16(20) < 5) s.field_75ba20.at(owner*8 + b.u16(20)) = 0xffff;
            const std::array upgrades{&r.field_6dd2a0, &r.field_719f90, &r.field_6dd180,
                                      &r.field_8046d0, &r.field_66d8f0};
            for (auto* row : upgrades) {
                row->fill(0);
                row->at(owner) = b.u16(22);
            }
            r.field_7533e0.fill(0);
            w.camera_x = 40;
            w.camera_y = 30;
            w.width = 20;
            w.height = 15;
            w.last = -1;
            f.queue.count = 0;
            w.create(27, 1, x, y, -1, card & 0x7fff);
            auto& object = w.slots[0];
            object.set32(0x38, b.u16(4));
            object.set32(0x88, b.u16(12));
            object.set32(0x5c, b.u16(24));
            object.set32(0x30, b.u16(26));
            w.update(b.i16(14), &f.context);
            if (object.u32(0)) w.draw_callback(0, f.queue, 3, &f.context);
            s.field_804310 = w.last;
            trace.check(s.reset.field_4af8fc, 4, tag+"pickup count");
            trace.check(step.field_4b9d48, 4, tag+"substitution");
            words(r.field_7533e0, "discount");
            for (auto* row : upgrades) words(*row, "upgrades");
            trace.check(f.queue.count, 4, tag+"draw count");
            trace.rows(std::span(f.queue.commands).first(f.queue.count), tag+"draw");
        } else legion::execute_messages(f.context);
        const std::uint32_t state[]{w.random.state(), f.world.cursors.effects.state(), f.world.cursors.main.state(),
            q.field_4af798, q.field_4af79c, step.field_9e2d80, std::uint32_t(s.field_4b5650), s.head_665680,
            alerts.read_9d5a44, alerts.write_92ab58, alerts.text_909500, std::uint32_t(w.audio.requested_order),
            s.field_4af678, std::uint32_t(step.field_4afbb4), std::uint32_t(step.field_9094b0),
            std::uint32_t(s.reset.field_90a264), s.field_9d6300, std::uint32_t(step.field_9d6338), std::uint32_t(step.field_9d6334),
            std::uint32_t(step.field_909530), std::uint32_t(step.field_909534), std::uint32_t(step.field_994970),
            std::uint32_t(step.field_994974), std::uint32_t(step.field_90a9c8), std::uint32_t(step.field_9d6b5c),
            std::uint32_t(step.field_90a9c4), std::uint32_t(step.field_9d6b58), w.field_4afad8};
        const std::uint16_t flags[]{q.field_66ccf0, q.field_668910, q.field_83a3f6, screen.field_4c1dac, s.field_83a3f0,
            line.length_8350e0, line.duration_859526, line.timer_834f80, s.field_804310, s.field_83a402, s.field_83a3f2,
            s.field_6e5b38, s.reset.field_71667c, s.field_78bd70, s.field_858514, r.field_6dd208, s.field_773408,
            s.field_805a54, std::uint16_t(w.flag_6df3d4), step.field_66cd60};
        words(state,"state");
        words(flags,"flags");
        trace.bytes(std::span(msg.bytes).first(44), tag+"entry");
        trace.bytes(std::span(q.field_671a20.bytes).first(42*12), tag+"queue");
        trace.bytes(step.command_773410.bytes, tag+"command");
        trace.bytes(step.scratch_4dd968.bytes, tag+"scratch");
        trace.bytes(alerts.ring_90a5c0.bytes, tag+"report");
        trace.bytes(line.text_66d1a0.bytes, tag+"message");
        trace.bytes(s.field_6df1b0.bytes, tag+"status");
        trace.bytes(palette, tag+"palette");
        words(s.field_75ba20,"hands");
        words(r.field_6df160,"selection");
        words(r.field_834a00,"cash");
        words(w.audio.channel_sources,"channel");
        for (int j : {1,2,4,5,6,7}) words(counters[j],"team timers");
        trace.rows(std::span(s.rows_5bbd40).first(3), tag+"team");
        trace.rows(std::span(s.pool).first(16), tag+"node");
        words(s.field_8750d0,"delay");
        trace.rows(w.buildings.first(5), tag+"building");
        trace.rows(w.units.first(s.field_6e5b38 == 178 ? 180 : 12), tag+"unit");
        trace.rows(std::span(w.slots).first(24), tag+"effect");
        words(r.field_716d70,"headquarters");
        words(r.field_85e7d0,"count");
        words(r.field_77b490,"type ten");
        words(r.field_834a80,"types");
        words(r.field_852b20,"representatives");
        words(r.field_754fb0,"dependencies");
        words(r.field_6683f0,"production");
        words(step.field_9014a0,"reservations");
        trace.bytes(w.layers.t, tag+"tiles");
        trace.bytes(g.grid_672d80, tag+"light");
        trace.bytes(s.grid_8352f0, tag+"ground");
        trace.bytes(s.grid_8464f0, tag+"owners");
        trace.bytes(s.grid_78bdd0, tag+"marks");
        trace.bytes(g.grid_668cf0, tag+"redraw");
        trace.bytes(g.grid_70e620, tag+"delay");
        trace.bytes(g.grid_66da10, tag+"sight");
        trace.bytes(g.coordinate_types, tag+"occupancy");
        trace.bytes(s.grid_85a760, tag+"radar");
        orders += q.field_66ccf0;
        effects += w.last + 1;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " reward cases with " << effects << " effects and "
              << orders << " follow-up orders\n";
    return 0;
}
