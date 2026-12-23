#include "step_fixture.hpp"
#include "unit_update.hpp"
#include "reference.hpp"
#include <bit>
#include <iostream>

int verify_removal(const char* reference, const char* app) {
    auto fixture = std::make_unique<check::StepFixture>(app);
    auto& f = *fixture;
    auto& w = f.world.objects;
    auto& s = f.start;
    auto& r = s.team_rows;
    auto& g = w.mission.grids;
    auto& q = s.commands;
    auto& step = f.step;
    auto& stats = s.reset.counters_40f5c0;
    s.field_668ccc = s.field_803c40 = 1;
    s.field_834f88 = 2;
    s.field_83a402 = 0xffff;
    s.field_7168ce = w.camera_x = 40;
    s.field_71693e = w.camera_y = 30;
    w.width = 20;
    w.height = 15;
    r.field_6df140[2] = 1;
    s.field_6df1b0.set16(0x46, 1);
    s.field_6df1b0.set16(0x56, 1);
    for (int n = 1; n <= 5; ++n) {
        s.profile.x[n] = 60 + n;
        s.profile.y[n] = 60 - n;
    }
    Reference trace(reference);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty removal reference");
    unsigned effects = 0, orders = 0, replacements = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<32> a;
        trace.read(a.bytes);
        const int action = a.u16(4), id = a.u16(6), type = a.u16(10);
        const auto tag = "case " + std::to_string(i) + " type " + std::to_string(type) + " ";
        auto words = [&](const auto& values, const char* name) {
            if constexpr (std::endian::native == std::endian::little)
                trace.bytes({reinterpret_cast<const std::uint8_t*>(values.data()), sizeof(values)}, tag + name);
            else for (auto v : values) trace.check(v, sizeof(v), tag + name);
        };
        g.grid_668cf0.fill(0);
        g.grid_70e620.fill(0);
        s.grid_8464f0.fill(0);
        s.grid_83a4d0.fill(0);
        g.coordinate_types.fill(0);
        s.grid_8352f0.fill(1);
        step.field_9014a0.fill(0xffff);
        w.layers.t.fill(0);
        w.slots.fill({});
        w.last = -1;
        w.audio.channel_sources[4] = 0;
        q.field_671a20.bytes.fill(0);
        q.field_66ccf0 = q.field_4af798 = q.field_4af79c = 0;
        step.command_773410.bytes.fill(0);
        step.field_9e2d80 = 0;
        step.alerts = {};
        stats.fill({});
        r.field_6724b0.fill(0);
        r.field_6df3e0.fill(0);
        s.field_4b5650 = s.field_4b5bb0 = s.field_4b5bb4 = -1;
        s.field_6e5b38 = 5;
        s.head_665680 = 0x5bdbf0 + 400;
        w.random.seed(a.u32(0));
        f.world.cursors.seed(a.u32(0));
        w.mode_83e4d0 = a.u16(12);
        f.settings.field_5474a0 = a.u16(14);
        s.field_4aee00 = a.u16(16);
        constexpr int cell = 50*128 + 40;
        s.grid_8352f0[cell] = a.u16(20);
        s.field_803c48 = a.u16(22);
        w.layers.t[2*cell] = a.bytes[24];
        w.layers.t[2*cell + 1] = a.bytes[25];
        step.field_4b6528 = a.u16(26);
        s.reset.field_71667c = action == 3;
        s.rows_6e75c0[1].set16(0, id);
        s.field_78bd70 = id;
        auto group = [&](auto& row, auto& count, int k) {
            count = 4;
            row[40*k] = row[40*k + 2] = id;
            row[40*k + 1] = 3;
            row[40*k + 3] = 4;
        };
        group(r.field_6df160, r.field_6dd208, 0);
        for (int k : {0, 3, 11}) group(r.field_66cdd0, r.field_67fde0[k], k);
        for (int k : {1, 7}) group(r.field_77b4e0, r.field_6dd2c0[k], k);
        for (int k : {0, 8, 33, 95}) group(r.field_6dd2f0, r.field_6cc880[k], k);
        for (int k : {0, 1, 12654, 16383}) step.field_9014a0[k] = id;
        for (int k : {0, 1, -1, 128, -128, 256, -256, 384, -384, 512, 640, 1290})
            g.coordinate_types[cell + k] = s.grid_83a4d0[cell + k] = id + 1;
        r.field_804700[1] = 3;
        r.field_804700[2] = 1;
        r.field_672d60[1] = 1;
        r.field_672d60[2] = 0;
        r.field_6724b0[80 + type] = 2;
        auto units = w.units.first(6);
        auto teams = std::span(s.rows_5bbd40).first(3);
        auto pool = std::span(s.pool).first(6);
        for (auto& u : units) trace.read(u.bytes);
        for (auto& row : teams) trace.read(row.bytes);
        for (auto& node : pool) trace.read(node.bytes);
        if (!action) legion::remove_unit(f.context, id);
        else if (action == 2) legion::unlink_member(f.context, a.u16(8), 1, -1);
        else legion::destroy_unit(f.context, id);
        for (auto v : {w.random.state(), f.world.cursors.effects.state(), f.world.cursors.main.state(),
                       std::uint32_t(w.audio.channel_sources[4]), s.head_665680, std::uint32_t(step.alerts.field_773400),
                       step.field_4b6528, q.field_4af798, q.field_4af79c, step.field_9e2d80})
            trace.check(v, 4, tag + "state");
        for (auto v : {s.field_6e5b38, std::uint16_t(w.last), q.field_66ccf0, s.field_78bd70, r.field_6dd208,
                       s.rows_6e75c0[1].u16(0)})
            trace.check(v, 2, tag + "index");
        trace.bytes(std::span(q.field_671a20.bytes).first(42*4), tag + "orders");
        trace.bytes(step.command_773410.bytes, tag + "command");
        words(step.alerts.field_719fb0, "alerts");
        words(stats[6], "lives");
        words(stats[3], "created");
        words(r.field_804700, "count");
        words(r.field_672d60, "base count");
        words(r.field_6724b0, "type count");
        words(r.field_6df3e0, "sequence");
        words(r.field_6df160, "selection");
        words(r.field_67fde0, "groups");
        words(r.field_66cdd0, "group list");
        words(r.field_6dd2c0, "team counts");
        words(r.field_77b4e0, "team list");
        words(r.field_6cc880, "subgroup counts");
        words(r.field_6dd2f0, "subgroups");
        trace.rows(teams, tag + "team");
        trace.rows(pool, tag + "member");
        trace.rows(units, tag + "unit");
        if (w.last >= 20) throw std::runtime_error(tag + "short object window");
        trace.rows(std::span(w.slots).first(20), tag + "effect");
        words(step.field_9014a0, "reservations");
        trace.bytes(w.layers.t, tag + "wrecks");
        trace.bytes(s.grid_8464f0, tag + "owner");
        trace.bytes(g.coordinate_types, tag + "ground");
        trace.bytes(s.grid_83a4d0, tag + "air");
        trace.bytes(g.grid_668cf0, tag + "redraw");
        trace.bytes(g.grid_70e620, tag + "countdown");
        effects += w.last + 1;
        orders += q.field_66ccf0;
        replacements += units[0].u16(0) != 0;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " removal cases, " << orders << " orders, "
              << effects << " effects, " << replacements << " replacements\n";
    return 0;
}
