#include "save_game.hpp"
#include "mission_runtime.hpp"
#include <algorithm>
#include <stdexcept>
#include <type_traits>

namespace legion {
namespace {
// Transfer fixed-width integers in little-endian order, independent of
// host padding and byte order. A view can be shorter or longer than the
// PE span. Preserve the unmapped suffix in its original owner.
template<typename T>
void transfer_field(std::span<std::uint8_t>& data, T& value, bool reading) {
    if constexpr (std::is_integral_v<T>) {
        if (data.size() < sizeof(T)) throw std::runtime_error("Partial saved integer");
        using U = std::make_unsigned_t<T>;
        U bits = 0;
        if (reading) {
            for (unsigned i = 0; i < sizeof(T); ++i) bits |= U(data[i]) << (i * 8);
            value = T(bits);
        } else {
            for (unsigned i = 0; i < sizeof(T); ++i) data[i] = std::uint8_t(U(value) >> (i * 8));
        }
        data = data.subspan(sizeof(T));
    } else if constexpr (requires { value.bytes; }) {
        transfer_field(data, value.bytes, reading);
    } else if constexpr (std::is_same_v<typename T::value_type, std::uint8_t>) {
        auto count = std::min(data.size(), value.size());
        if (reading) std::copy_n(data.begin(), count, value.begin());
        else std::copy_n(value.begin(), count, data.begin());
        data = data.subspan(count);
    } else {
        for (auto& item : value) {
            if (data.empty()) break;
            transfer_field(data, item, reading);
        }
    }
}

void transfer_animation_banks(SaveGame& saved, MissionRuntime& g, bool reading) {
    // 0x41d399 frees the graphics before 0x435639 clears these rows.
    // The first two slot reads (0x40f4b2, 0x40ff65) precede panel
    // allocation. The second already has the three briefing blocks.
    // Ignore indices left by the previous mission until allocated.
    const auto& memory = g.graphics.memory;
    // 0x4324b7 writes the entire building array. 0x433e17 reads it
    // back, and 0x433eee only repairs +0x94. Keep the two animation
    // banks in guest address form on disk and as indices for rendering.
    const auto& panels = g.graphics.panels;
    for (std::uint32_t i = 0; i < g.buildings.size(); ++i) {
        auto& b = g.buildings[i];
        for (auto offset : {0x3cu, 0x40u}) {
            const auto value = b.u32(offset);
            if (!value) continue;
            // 0x4590b5 and 0x45a57b..0x45a5fa supply +0x3c.
            // 0x41ef2d copies it to +0x40.
            for (auto bank : {panels.mineanim, panels.gunanim, panels.supertop, panels.cgun}) {
                if (!bank || bank >= memory.blocks.size() || (!reading && bank != value)) continue;
                const auto address = memory.mission_address(bank, "Invalid saved bank at 0x4324b7");
                if (reading) {
                    if (address != value) continue;
                    b.set32(offset, std::uint32_t(bank));
                } else saved.set32(0x805df0 + 0xe0*i + offset, address);
                break;
            }
        }
    }
}
}

void SaveGame::capture(MissionRuntime& game) { transfer(game, false); }
void SaveGame::apply(MissionRuntime& game) { transfer(game, true); }

void SaveGame::transfer(MissionRuntime& g, bool reading) {
    auto& s = g.state;
    auto& teams = s.team_rows;
    auto& step = g.simulation;
    auto& screen = g.graphics.screen;
    auto& layers = g.map.layers;
    auto& grids = g.prepared.grids;
    auto main = g.cursors.main.state();
    auto field = [&](unsigned address, auto& value) {
        for (auto range : save_ranges) {
            if (range.address != address) continue;
            auto data = bytes(range);
            transfer_field(data, value, reading);
            return;
        }
        throw std::runtime_error("Missing SaveGame range");
    };
    field(0x834f88, s.field_834f88);
    field(0x803c40, s.field_803c40);
    field(0x719fa4, g.options.mode);
    field(0x6cdf10, s.profile.map_6cdf10);
    field(0x8046ec, s.profile.difficulty_8046ec);
    field(0x5474a0, g.settings.field_5474a0);
    field(0x5474b4, g.options.side);
    field(0x668ccc, s.field_668ccc);
    field(0x8574f8, step.globals.mission_8574f8);
    field(0x70db34, g.prepared.terrain);
    field(0x773450, layers.t);
    field(0x8352f0, s.grid_8352f0);
    field(0x67bd90, layers.o);
    field(0x84a500, layers.ovl);
    field(0x6d3920, grids.coordinate_types);
    field(0x83a4d0, s.grid_83a4d0);
    field(0x8464f0, s.grid_8464f0);
    field(0x66da10, grids.grid_66da10);
    field(0x672d80, grids.grid_672d80);
    field(0x6df710, layers.cx);
    field(0x6e5c50, layers.cy);
    field(0x6e4e80, layers.ct);
    field(0x754f74, layers.coordinate_count);
    field(0x7f7e30, s.grid_7f7e30);
    field(0x78bdd0, s.grid_78bdd0);
    field(0x7fbe50, s.grid_7fbe50);
    field(0x805df0, g.buildings);
    transfer_animation_banks(*this, g, reading);
    field(0x67fe10, g.units);
    field(0x71b600, g.world.slots);
    field(0x83a402, s.field_83a402);
    field(0x6e5b38, s.field_6e5b38);
    field(0x804310, s.field_804310);
    field(0x75baa0, teams.field_75baa0);
    field(0x6e75c0, s.rows_6e75c0);
    field(0x834f90, s.field_834f90);
    field(0x858514, s.field_858514);
    field(0x6729b0, s.field_6729b0);
    field(0x8464ee, s.field_8464ee);
    field(0x66d418, s.field_66d418);
    field(0x78bd70, s.field_78bd70);
    field(0x6ccad8, s.field_6ccad8);
    field(0x6df700, teams.field_6df700);
    field(0x6df702, teams.field_6df702);
    field(0x66cda4, teams.field_66cda4);
    field(0x66cda6, teams.field_66cda6);
    field(0x835150, teams.field_835150);
    field(0x66ccf4, teams.field_66ccf4);
    field(0x6df3b0, g.world.field_6df3b0);
    field(0x7fbe30, teams.field_7fbe30);
    field(0x7f7df0, teams.field_7f7df0);
    field(0x834a00, teams.field_834a00);
    field(0x716d70, teams.field_716d70);
    field(0x716640, teams.field_716640);
    field(0x716660, teams.field_716660);
    field(0x6683d0, teams.field_6683d0);
    field(0x763380, teams.field_763380);
    field(0x754f80, teams.field_754f80);
    field(0x66d3d0, teams.field_66d3d0);
    field(0x834fa0, teams.field_834fa0);
    field(0x804320, teams.field_804320);
    field(0x7533d0, teams.field_7533d0);
    field(0x66d3b0, teams.field_66d3b0);
    field(0x6df3c0, teams.field_6df3c0);
    field(0x7ffe60, teams.field_7ffe60);
    field(0x8350d0, teams.field_8350d0);
    field(0x804700, teams.field_804700);
    field(0x85e7d0, teams.field_85e7d0);
    field(0x71b330, teams.field_71b330);
    field(0x70db20, teams.field_70db20);
    field(0x803180, teams.field_803180);
    field(0x716d50, teams.field_716d50);
    field(0x672d60, teams.field_672d60);
    field(0x77b490, teams.field_77b490);
    field(0x6df140, teams.field_6df140);
    field(0x83a410, teams.field_83a410);
    field(0x753440, teams.field_753440);
    field(0x7533e0, teams.field_7533e0);
    field(0x852b20, teams.field_852b20);
    field(0x834a80, teams.field_834a80);
    field(0x6724b0, teams.field_6724b0);
    field(0x754fb0, teams.field_754fb0);
    field(0x6683f0, teams.field_6683f0);
    field(0x716d80, g.tables.depend);
    field(0x8532e0, g.tables.vdepend);
    field(0x70db80, s.profile.buildings);
    field(0x83a350, s.profile.vehicles);
    field(0x773440, s.field_773440);
    field(0x77b470, s.field_77b470);
    field(0x77b460, s.field_77b460);
    field(0x77b480, s.field_77b480);
    field(0x8030f0, teams.field_8030f0);
    field(0x803100, teams.field_803100);
    field(0x859720, teams.field_859720);
    field(0x70db50, teams.field_70db50);
    field(0x803c10, s.field_803c10);
    field(0x803c20, s.field_803c20);
    field(0x8031a0, s.footprint_8031a0);
    field(0x6e5c30, teams.field_6e5c30);
    field(0x70d860, teams.field_70d860);
    field(0x70db40, s.field_70db40);
    field(0x70d840, teams.field_70d840);
    field(0x7733fe, s.field_7733fe);
    field(0x839330, s.field_839330);
    field(0x83a344, s.field_83a344);
    field(0x83a400, s.field_83a400);
    field(0x66ccf2, teams.field_66ccf2);
    field(0x7733b0, s.field_7733b0);
    field(0x83a3f4, step.field_83a3f4);
    field(0x85e76a, screen.field_85e76a);
    field(0x85e768, screen.field_85e768);
    field(0x80315c, screen.field_80315c);
    field(0x7166a4, screen.field_7166a4);
    field(0x66cdc8, screen.field_66cdc8);
    field(0x66d194, screen.field_66d194);
    field(0x834fb4, screen.field_834fb4);
    field(0x834fb2, screen.field_834fb2);
    field(0x853044, screen.field_853044);
    field(0x853028, screen.field_853028);
    field(0x7733b2, screen.field_7733b2);
    field(0x7733ae, screen.field_7733ae);
    field(0x6df160, teams.field_6df160);
    field(0x6dd208, teams.field_6dd208);
    field(0x66cdd0, teams.field_66cdd0);
    field(0x67fde0, teams.field_67fde0);
    field(0x66cd30, teams.field_66cd30);
    field(0x6dd280, teams.field_6dd280);
    field(0x803e60, s.field_803e60);
    field(0x803c50, s.field_803c50);
    field(0x6cc860, s.field_6cc860);
    field(0x7ffe90, s.field_7ffe90);
    field(0x67fda0, s.field_67fda0);
    field(0x803170, s.field_803170);
    field(0x77b4e0, teams.field_77b4e0);
    field(0x6dd2f0, teams.field_6dd2f0);
    field(0x6dd2c0, teams.field_6dd2c0);
    field(0x6cc880, teams.field_6cc880);
    field(0x66d400, screen.field_66d400);
    field(0x66d3c0, screen.field_66d3c0);
    field(0x67fdd0, screen.field_67fdd0);
    field(0x8392f0, screen.field_8392f0);
    field(0x75a9e0, screen.field_75a9e0);
    field(0x75a9d0, screen.field_75a9d0);
    field(0x753400, screen.field_753400);
    field(0x753420, screen.field_753420);
    field(0x71b2f0, screen.field_71b2f0);
    field(0x71b310, screen.field_71b310);
    field(0x716740, screen.field_716740);
    field(0x716760, screen.field_716760);
    field(0x7533c6, s.field_7533c6);
    field(0x762f70, s.input.history[1]);
    field(0x763170, s.input.history[2]);
    field(0x66d420, s.input.history[3]);
    field(0x75ed50, s.input.history[4]);
    field(0x8040d0, s.input.history[5]);
    field(0x78bb70, s.input.history[8]);
    field(0x6cdf20, s.input.history[6]);
    field(0x6ccd00, s.input.history[7]);
    field(0x852910, s.input.history[10]);
    field(0x6ccb00, s.input.history[0]);
    field(0x90a27c, main);
    field(0x77b762, s.field_77b762);
    field(0x853050, teams.field_853050);
    field(0x6df3e0, teams.field_6df3e0);
    field(0x7168ce, s.field_7168ce);
    field(0x71693e, s.field_71693e);
    field(0x859528, s.field_859528);
    field(0x85952a, s.field_85952a);
    field(0x7534c0, teams.field_7534c0);
    field(0x4afa58, g.world.deck);
    field(0x75ba20, s.field_75ba20);
    field(0x70db60, teams.field_70db60);
    field(0x6dd2a0, teams.field_6dd2a0);
    field(0x719f90, teams.field_719f90);
    field(0x6dd180, teams.field_6dd180);
    field(0x8046d0, teams.field_8046d0);
    field(0x66d8f0, teams.field_66d8f0);
    field(0x9e2d84, s.field_9e2d84);
    field(0x994978, step.field_994978);
    field(0x85e76c, s.profile.field_85e76c);
    field(0x8046f0, s.profile.field_8046f0);
    field(0x8046e8, s.profile.field_8046e8);
    field(0x66cd60, g.prepared.variant);
    field(0x835040, s.field_835040);
    field(0x8349f0, s.field_8349f0);
    field(0x70d880, s.profile.trigger_type);
    field(0x8040c0, s.profile.trigger_val);
    field(0x70d830, s.profile.trigger_effect);
    field(0x67fdb0, s.profile.trigger_data);
    field(0x66cd20, s.profile.trigger_time);
    field(0x753414, step.field_753414);
    field(0x835260, teams.field_835260);
    field(0x7f7e00, teams.field_7f7e00);
    field(0x78b770, teams.names);
    field(0x671a20, s.commands.field_671a20);
    field(0x79fdf0, s.commands.field_79fdf0);
    field(0x67ad90, s.commands.field_67ad90);
    field(0x803c48, s.field_803c48);
    field(0x67fd94, s.commands.field_67fd94);
    field(0x83a3f6, s.commands.field_83a3f6);
    field(0x66ccf0, s.commands.field_66ccf0);
    field(0x834f94, s.commands.field_834f94);
    field(0x66d910, s.commands.field_66d910);
    field(0x668910, s.commands.field_668910);
    field(0x4af678, s.field_4af678);
    field(0x4af82c, step.field_4af82c);
    field(0x4af8f8, s.reset.field_4af8f8);
    field(0x4af8fc, s.reset.field_4af8fc);
    field(0x92ab30, s.reset.counters_40f5c0[0]);
    field(0x9d5a00, s.reset.counters_40f5c0[1]);
    field(0x9d49a0, s.reset.counters_40f5c0[3]);
    field(0x9d5ff0, s.reset.counters_40f5c0[5]);
    field(0x9094e0, s.reset.counters_40f5c0[4]);
    field(0x994980, s.reset.counters_40f5c0[2]);
    field(0x9d6b70, s.reset.counters_40f5c0[6]);
    field(0x9d5aa0, s.reset.counters_40f5c0[7]);
    field(0x9d5a20, g.world.field_9d5a20);
    field(0x9d5ac0, s.reset.counters_40f5f6[0]);
    field(0x9d5a70, s.reset.counters_40f5f6[1]);
    field(0x9094c0, s.reset.counters_40f5f6[2]);
    field(0x909510, s.reset.counters_40f5f6[3]);
    field(0x92ab00, s.reset.counters_40f5f6[4]);
    field(0x90a240, s.reset.counters_40f5f6[5]);
    field(0x9d62e0, s.reset.counters_40f5f6[6]);
    field(0x9d49d0, s.reset.counters_40f5f6[7]);
    field(0x90a264, s.reset.field_90a264);
    field(0x4afad8, g.world.field_4afad8);
    field(0x4afadc, g.world.field_4afadc);
    field(0x4afbb4, step.field_4afbb4);
    field(0x9094b0, step.field_9094b0);
    field(0x9d6340, s.reset.counters_40f5f6[10]);
    field(0x90aad0, step.globals.field_90aad0);
    field(0x9e2d90, step.globals.field_9e2d90);
    field(0x9dbbd0, step.globals.field_9dbbd0);
    field(0x9e2520, step.globals.field_9e2520);
    field(0x9e2550, step.globals.field_9e2550);
    field(0x9d5a44, step.alerts.read_9d5a44);
    field(0x92ab58, step.alerts.write_92ab58);
    field(0x90a5c0, step.alerts.ring_90a5c0);
    field(0x90a9d0, step.alerts.scratch_90a9d0);
    field(0x6dd210, s.profile.x);
    field(0x6dd250, s.profile.y);
    field(0x5bb500, s.field_5bb500);
    field(0x6665f0, s.field_6665f0);
    field(0x665660, s.field_665660);
    field(0x666610, s.field_666610);
    field(0x8781e0, s.field_8781e0);
    field(0x4b8b28, s.field_4b8b28);
    field(0x875160, s.field_875160);
    field(0x8753d0, s.field_8753d0);
    field(0x8750f0, s.field_8750f0);
    field(0x8750e0, s.field_8750e0);
    field(0x8750d0, s.field_8750d0);
    field(0x4c2350, s.list_4c2350);
    field(0x4c4204, s.field_4c4204);
    field(0x5bbce0, s.rolls);
    field(0x666620, s.rows_666620);
    field(0x5bd156, s.field_5bd156);
    field(0x5bbd40, s.rows_5bbd40);
    field(0x5bdbf0, s.pool);
    field(0x5bb520, s.count_5bb520);
    field(0x665690, s.enemies_665690);
    field(0x5bcd80, s.distance_5bcd80);
    field(0x667f00, s.taken_667f00);
    field(0x5bbe20, s.attackers_5bbe20);
    field(0x5bb530, s.targets_5bb530);
    field(0x666cc0, s.list_666cc0);
    field(0x5bd440, s.distance_5bd440);
    field(0x665680, s.head_665680);

    if (!reading) return;
    // These engine views refer to a single address in the PE.
    g.cursors.main.restore_state(main);
    g.options.number = std::int16_t(step.globals.mission_8574f8);
    g.map.mission_number = g.options.number;
    g.map.number = std::int16_t(s.profile.map_6cdf10);
    g.map.terrain = g.prepared.terrain;
    g.map.difficulty = std::int16_t(s.profile.difficulty_8046ec);
    g.world.last = std::int16_t(s.field_804310);
    step.field_66cd60 = g.prepared.variant;
    layers.l = s.grid_8352f0;
}
}
