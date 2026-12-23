#include "step_fixture.hpp"
#include "reference.hpp"
#include <iostream>

int verify_emplacement(const char* reference, const char* app) {
    Reference trace(reference);
    auto fixture = std::make_unique<check::StepFixture>(app);
    auto& f = *fixture;
    auto& s = f.start;
    auto& w = f.world.objects;
    auto& g = w.mission.grids;
    auto& r = s.team_rows;
    s.field_668ccc = 1;
    s.field_7168ce = 38;
    s.field_71693e = 47;
    r.field_716640[2] = 57;
    r.field_716660[2] = 35;
    auto& panels = f.graphics.panels;
    panels.gunanim = 102;
    panels.supertop = 103;
    panels.cgun = 104;
    for (unsigned i = 0; i < 16384; ++i) {
        w.mission.inverse[i] = ((i & 127) << 16) | (i >> 7);
        s.grid_6e0e80[i] = i % 197 + 1;
    }
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty emplacement reference");
    unsigned shots = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<32> args;
        trace.read(args.bytes);
        w.field_6df3b0 = args.u32(0);
        f.world.cursors.main.set_state(args.u32(4));
        const auto index = args.u16(8);
        s.field_6df0f8 = args.u16(10);
        r.field_763380[2] = args.u16(12);
        s.reset.counters_40f5f6[2][2] = args.u16(14);
        s.reset.counters_40f5f6[1][2] = args.u16(16);
        for (unsigned j = 0; j < w.slots.size(); ++j) {
            w.slots[j].bytes.fill(0x55);
            if (j < args.u16(18)) w.slots[j].set32(0, 0);
        }
        w.field_71b230.bytes.fill(0x55);
        w.last = -1;
        s.field_6cc850 = args.u16(20);
        for (unsigned j = 0; j < g.grid_672d80.size(); ++j)
            g.grid_672d80[j] = args.bytes[22 + (j & 1)];
        s.field_6e5b38 = args.u16(24) - 1;
        auto& b = f.world.buildings.at(index);
        trace.read(b.bytes);
        for (auto& u : w.units.first(4)) trace.read(u.bytes);
        g.grid_668cf0.fill(0);
        g.grid_70e620.fill(0);
        g.grid_66da10.fill(0);
        s.grid_85a760.fill(0);
        legion::building_callback(f.context, index, 0x458275);
        auto tag = "emplacement " + std::to_string(i) + " ";
        shots += w.last + 1;
        trace.bytes(b.bytes, tag + "building");
        trace.check(std::uint16_t(w.last), 2, tag + "effect limit");
        trace.check(f.world.cursors.main.state(), 4, tag + "cursor");
        trace.rows(std::span(w.slots).first(2), tag + "projectile");
        trace.bytes(w.field_71b230.bytes, tag + "before effect zero");
        std::array<std::uint8_t, 4> playing{};
        if (w.audio.active()) {
            const auto& voice = w.audio.output().effects.voices[0];
            if (!voice.samples.empty()) {
                for (unsigned id : {64, 70}) {
                    const auto handle = w.audio.mission_effects().slots[id].handle;
                    if (voice.samples.data() == w.audio.sample_bank().at(handle).value().pcm.data())
                        playing = {std::uint8_t(id), 1, voice.channel.level, voice.channel.pan};
                }
            }
        }
        trace.bytes(playing, tag + "sound");
        trace.bytes(g.grid_668cf0, tag + "redraw");
        trace.bytes(g.grid_70e620, tag + "countdown");
        trace.bytes(g.grid_66da10, tag + "mask");
        trace.bytes(s.grid_85a760, tag + "seen");
        trace.bytes(g.grid_672d80, tag + "light");
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " emplacement callbacks, " << shots
              << " shots, sound, targeting, light and redraw grids\n";
    return 0;
}
