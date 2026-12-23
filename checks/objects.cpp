#include "team_rows.hpp"
#include "objects.hpp"
#include "game_text.hpp"
#include "panels.hpp"
#include "music_playback.hpp"
#include "reference.hpp"
#include <cstring>
#include <iostream>
#include <memory>
#include <type_traits>
#include <string_view>

int verify_objects(const char* reference, const char* app) {
    Reference trace(reference);
    legion::GameTables tables(app);
    legion::Random random;
    legion::CampaignMusic music(random);
    auto map = legion::load_mission_map(app, legion::Campaign::good, 1);
    legion::MusicPlayback audio(app, music, map);
    auto mission = std::make_unique<legion::PreparedMission>();
    std::array<legion::Building, 15> buildings{};
    std::array<legion::Unit, 15> units{};
    legion::ObjectWorld world{tables, map.layers, *mission, random, audio, buildings, units};
    trace.check(6, 4, "scenarios");
    unsigned phases = 0;
    for (int test = 0; test < 6; ++test) {
        auto label = "case " + std::to_string(test) + " ";
        legion::Record<24> params;
        trace.read(params.bytes);
        world.mode_83e4d0 = params.i32(0);
        world.field_9d5a20[2] = params.i32(4);
        world.field_6df3b0 = params.u32(8);
        world.last = params.i16(12);
        world.flag_6df3d4 = world.flag_9d6304 = 0;
        random.seed(params.u32(20));
        for (auto& row : buildings) trace.read(row.bytes);
        for (auto& row : units) trace.read(row.bytes);
        for (auto& row : world.slots) trace.read(row.bytes);
        auto steps = params.u32(16);
        if (steps > 8) throw std::runtime_error("Invalid type 29 step count");
        for (unsigned step = 0; step < steps; ++step) {
            world.update_type29(0, 1);
            trace.check(random.state(), 4, label + "RNG step " + std::to_string(step));
            trace.check(world.last, 2, label + "last slot");
            trace.check(world.flag_6df3d4, 2, label + "flag 6df3d4");
            trace.check(world.flag_9d6304, 4, label + "flag 9d6304");
            trace.check(world.slots[0].u32(0x8c), 4, label + "phase");
            ++phases;
        }
        trace.rows(buildings, label + "building");
        trace.rows(units, label + "unit");
        trace.rows(world.slots, label + "object");
    }
    world.last = -1;
    for (auto& row : world.slots) {
        row.bytes.fill(0x55);
        row.set32(0, 0);
    }
    auto allocate = [&](int type) {
        trace.check(world.create(type, 2, 32767, -32768, 45, -23), 2, "allocated index");
        trace.check(world.last, 2, "last slot");
    };
    for (int i = 0; i < 205; ++i) allocate(i % 45);
    allocate(11);
    for (int i = 0; i < 16; ++i) allocate(27);
    trace.rows(world.slots, "allocated object");
    trace.finish();
    std::cout << "Matched " << phases << " type 29 target passes and 222 allocations\n";
    return 0;
}

namespace {
std::uint32_t hash_cells(const legion::CellBytes& grid) {
    std::uint32_t hash = 2166136261u;
    for (unsigned i = 0; i < grid.size(); i += 4) {
        auto word = grid[i] | grid[i+1] << 8 | grid[i+2] << 16 | unsigned(grid[i+3]) << 24;
        hash = (hash ^ word) * 16777619u;
    }
    return hash;
}

void object_sequence(Reference& trace, const char* app, unsigned animation, int camera) {
    legion::GameTables tables(app);
    legion::Random random;
    legion::CampaignMusic music(random);
    auto map = legion::load_mission_map(app, legion::Campaign::good, 1);
    legion::MusicPlayback audio(app, music, map);
    auto mission = std::make_unique<legion::PreparedMission>();
    std::array<legion::Unit, 2> units{};
    legion::ObjectWorld world{tables, map.layers, *mission, random, audio, {}, units};
    legion::DrawList list;
    legion::DrawQueue queue;
    world.last = -1;
    world.camera_x = camera;
    world.camera_y = 30;
    world.origin_x = 16;
    world.origin_y = 4;
    world.width = 20;
    world.height = 15;
    world.animation_4afbe4 = animation;
    random.seed(55);
    world.field_4e0c08 = -3;
    world.field_4e0c0c = 27;
    auto& unit = units[0];
    unit.set16(0, 2);
    unit.set16(2, 14);
    unit.set16(12, 1);
    unit.set32(16, 2500 << 16);
    unit.set16(20, 2500);
    unit.set32(24, 1600 << 16);
    unit.set32(28, 1216 << 16);
    world.create(4, 2, 1530, 1220);
    world.slots[0].set32(0x30, 78);
    world.create(29, 2, 1600, 1216);
    world.create(4, 2, 1599, 1216, -1, 0);
    world.slots[2].set32(0xac, 900);
    world.create(11, 2, 1600, 1216, -1, 1);
    world.slots[3].set32(0xac, 1);
    world.create(4, 2, 4010, 4060);
    world.slots[4].set32(0xac, 901);
    for (int frame = 0; frame < 165; ++frame) {
        queue.count = 0;
        world.update(frame == 0 ? 900 : 3);
        list.count = 0;
        world.collect(list, queue, {}); // the probe keeps these globals zero
        if ((frame & 7) != 3) {
            list.sort();
            world.draw(list, queue);
        }
        const auto tag = "frame " + std::to_string(frame) + " ";
        trace.check(random.state(), 4, tag + "random");
        trace.check(world.last, 2, tag + "last");
        trace.check(world.flag_6df3d4, 2, tag + "flag 6df3d4");
        trace.check(world.flag_9d6304, 4, tag + "flag 9d6304");
        trace.check(world.field_4e0c08, 4, tag + "field 4e0c08");
        trace.check(world.field_4e0c0c, 4, tag + "field 4e0c0c");
        trace.check(audio.requested_order, 4, tag + "order");
        for (auto source : audio.channel_sources) trace.check(source, 4, tag + "channel source");
        trace.check(list.count, 2, tag + "draw count");
        for (int i = 0; i < 8; ++i) trace.check(list.index[i], 2, tag + "index");
        for (int i = 0; i < 8; ++i) trace.check(list.kind[i], 1, tag + "kind");
        for (int i = 0; i < 8; ++i) trace.check(list.x[i], 2, tag + "x");
        for (int i = 0; i < 8; ++i) trace.check(list.y[i], 2, tag + "y");
        for (int i = 0; i < 8; ++i) trace.check(list.order[i], 2, tag + "sort order");
        trace.check(queue.count, 4, tag + "queue size");
        trace.rows(std::span(queue.commands).first(4), tag + "command");
        trace.rows(std::span(world.slots).first(8), tag + "object");
        trace.bytes(unit.bytes, tag + "unit");
        trace.check(hash_cells(mission->grids.grid_668cf0), 4, tag + "grid 668cf0");
        trace.check(hash_cells(mission->grids.grid_70e620), 4, tag + "grid 70e620");
    }
    trace.bytes(mission->grids.grid_668cf0, "final grid 668cf0");
    trace.bytes(mission->grids.grid_70e620, "final grid 70e620");
}
}

int verify_object_frames(const char* reference, const char* app) {
    Reference trace(reference);
    object_sequence(trace, app, 0, 40);
    object_sequence(trace, app, 0x200000, 40);
    object_sequence(trace, app, 0x200000, 0);
    trace.finish();
    std::cout << "Matched 495 object frames through the sorted draw callbacks\n";
    return 0;
}

int verify_mission_reset(const char* reference, const char* app) {
    Reference trace(reference);
    legion::GameTables tables(app);
    legion::TableRandom cursors(tables.random_table);
    cursors.effects.set_state(1021);
    cursors.main.set_state(1013);
    legion::Random random;
    legion::CampaignMusic music(random);
    auto map = legion::load_mission_map(app, legion::Campaign::good, 1);
    legion::MusicPlayback audio(app, music, map);
    auto mission = std::make_unique<legion::PreparedMission>();
    std::array<legion::Unit, 180> units;
    auto buildings = std::make_unique<std::array<legion::Building, 800>>();
    random.seed(1); // Match the guest at 0x40f504 after constructing the audio fixture.
    legion::ObjectWorld world{tables, map.layers, *mission, random, audio, *buildings, units};
    for (unsigned flag : {0u, 1u}) {
        auto start = std::make_unique<legion::MissionStart>();
        static_assert(std::is_trivially_copyable_v<legion::MissionStart>);
        std::memset(start.get(), 0xa5, sizeof *start);
        const auto& state = start->reset;
        start->field_803c40 = flag * 2;
        for (auto& building : *buildings) building.bytes.fill(0xa5);
        mission->grids.coordinate_types.fill(0xa5);
        world.flag_6df3d4 = -1;
        legion::MissionSettings input{std::int16_t(flag ? 32767 : 7), 0x8123,
                                      std::uint16_t(flag), 0x4321, std::uint16_t(flag ? 3 : 0xffff)};
        for (auto& unit : units) unit.bytes.fill(0xa5);
        world.mode_83e4d0 = -1;
        world.field_9d5a20.fill(std::int32_t(0xa5a5a5a5u));
        world.start_after_briefing(app, *start, cursors, flag, input);
        trace.check(state.field_4aede8, 4, "0x4aede8");
        trace.check(state.field_a06fd0, 2, "0xa06fd0");
        trace.check(state.field_71667c, 2, "0x71667c");
        trace.check(state.field_9d6b6c, 4, "0x9d6b6c");
        trace.check(state.progress_90a278, 4, "suppressed progress");
        trace.check(state.field_4af8f8, 4, "0x4af8f8");
        trace.check(state.field_4af8fc, 4, "0x4af8fc");
        auto row = [&](const auto& values) {
            for (auto value : values) trace.check(value, 4, "reset counter");
        };
        for (const auto& values : state.counters_40f5c0) row(values);
        row(std::span(world.field_9d5a20).first(8));
        for (const auto& values : state.counters_40f5f6) row(values);
        trace.check(world.field_9d5a20[8], 4, "untouched ninth counter");
        trace.check(state.field_9e2514, 4, "0x9e2514");
        trace.check(state.field_4af814, 4, "0x4af814");
        trace.check(state.field_9094ac, 4, "0x9094ac");
        trace.check(state.field_90a264, 4, "0x90a264");
        trace.check(world.mode_83e4d0, 4, "0x83e4d0");
        row(state.field_9d6880);
        row(state.field_9d6010);
        trace.rows(units, "unit");
        trace.bytes(state.field_8042d0.bytes, "0x8042d0");
        trace.bytes(state.field_87a3a0.bytes, "0x87a3a0");
        trace.bytes(start->offsets.lookup_9d5ef0.bytes, "lookup_9d5ef0");
        trace.bytes(start->offsets.tox.bytes, "tox");
        trace.bytes(start->offsets.toy.bytes, "toy");
        trace.bytes(start->offsets.w1ox.bytes, "w1ox");
        trace.bytes(start->offsets.w1oy.bytes, "w1oy");
        trace.bytes(start->offsets.w2ox.bytes, "w2ox");
        trace.bytes(start->offsets.w2oy.bytes, "w2oy");
        trace.check(start->offsets.last_file_size, 4, "last file size");
        trace.check(start->field_6df0f8, 2, "0x6df0f8");
        trace.check(start->field_7ffed0, 2, "0x7ffed0");
        trace.check(start->field_507478, 2, "0x507478");
        trace.check(start->field_80315e, 2, "0x80315e");
        trace.check(start->field_4afbe0, 4, "0x4afbe0");
        trace.check(start->field_71b5f8, 2, "0x71b5f8");
        trace.check(start->field_7168ce, 2, "0x7168ce");
        trace.check(start->field_71693e, 2, "0x71693e");
        trace.check(start->field_859528, 2, "0x859528");
        trace.check(start->field_85952a, 2, "0x85952a");
        trace.check(map.layers.coordinate_count, 2, "0x754f74");
        trace.check(start->field_716676, 2, "0x716676");
        trace.check(start->field_6dd270, 2, "0x6dd270");
        trace.check(start->field_7533c4, 2, "0x7533c4");
        trace.check(world.flag_6df3d4, 2, "0x6df3d4");
        trace.check(start->field_83a3f2, 2, "0x83a3f2");
        trace.check(start->field_4af678, 4, "0x4af678");
        trace.check(start->field_668cce, 2, "0x668cce");
        trace.check(start->field_803160, 2, "0x803160");
        trace.check(start->field_852b14, 2, "0x852b14");
        trace.check(start->field_762f62, 2, "0x762f62");
        trace.check(start->field_85e776, 2, "0x85e776");
        trace.check(start->field_773408, 2, "0x773408");
        trace.check(start->field_83a3f0, 2, "0x83a3f0");
        trace.check(start->field_805a54, 2, "0x805a54");
        trace.check(start->field_79fde4, 2, "0x79fde4");
        trace.check(start->field_83a402, 2, "0x83a402");
        trace.check(start->field_6e5b38, 2, "0x6e5b38");
        trace.check(start->field_804310, 2, "0x804310");
        trace.check(start->field_83a400, 2, "0x83a400");
        trace.check(start->field_7733b0, 2, "0x7733b0");
        trace.check(start->field_9d6300, 4, "0x9d6300");
        trace.check(start->field_77b762, 2, "0x77b762");
        trace.check(start->field_8351d0, 2, "0x8351d0");
        trace.check(start->field_834fb0, 2, "0x834fb0");
        trace.check(start->field_716d64, 2, "0x716d64");
        trace.check(start->field_7733fc, 2, "0x7733fc");
        trace.check(start->field_7554b0, 2, "0x7554b0");
        trace.check(start->field_66d908, 2, "0x66d908");
        trace.check(start->field_8042fc, 2, "0x8042fc");
        trace.check(start->field_834f88, 2, "0x834f88");
        trace.check(start->field_803c40, 2, "0x803c40");
        trace.check(start->field_839330, 2, "0x839330");
        trace.check(start->field_83a344, 2, "0x83a344");
        trace.check(start->field_71b300, 2, "0x71b300");
        trace.check(start->field_87aa30, 2, "0x87aa30");
        trace.check(start->field_8750f0, 2, "0x8750f0");
        trace.check(start->field_879cb0, 2, "0x879cb0");
        trace.check(start->field_5bd156, 2, "0x5bd156");
        for (auto value : start->field_666610) trace.check(value, 2, "0x666610");
        for (auto value : start->field_8750d0) trace.check(value, 2, "0x8750d0");
        for (auto value : start->field_8753d0) trace.check(value, 2, "0x8753d0");
        for (auto value : start->field_875160) trace.check(value, 2, "0x875160");
        for (auto value : start->field_665660) trace.check(value, 4, "0x665660");
        for (auto value : start->field_8781e0) trace.check(value, 4, "0x8781e0");
        for (auto value : start->field_6665f0) trace.check(value, 4, "0x6665f0");
        for (auto value : start->field_5bb500) trace.check(value, 4, "0x5bb500");
        trace.rows(start->rolls, "0x5bbce0");
        trace.rows(start->rows_666620, "0x666620");
        trace.check(start->head_665680, 4, "pool head");
        trace.rows(start->pool, "pool");
        trace.rows(start->rows_5bbd40, "0x5bbd40");
        trace.check(cursors.main.state(), 4, "main cursor");
        trace.check(cursors.effects.state(), 4, "effect cursor");
        trace.check(random.state(), 4, "CRT state");

        world.clear_mission_records(*start);
        trace.check(start->field_4d857c, 4, "0x4d857c");
        trace.rows(*buildings, "building");
        trace.rows(units, "cleared unit");
        for (auto value : start->field_716770) trace.check(value, 2, "0x716770");
        for (auto value : start->field_835060) trace.check(value, 2, "0x835060");
        trace.rows(start->rows_6e75c0, "0x6e75c0");
        trace.bytes(mission->grids.coordinate_types, "coordinate types");
        trace.bytes(start->grid_83a4d0, "0x83a4d0");
        trace.bytes(start->grid_7f7e30, "0x7f7e30");
        trace.bytes(start->grid_7fbe50, "0x7fbe50");
        trace.bytes(start->grid_78bdd0, "0x78bdd0");
        row(start->field_9098b0);
    }
    auto first = std::make_unique<legion::Frame>();
    auto second = std::make_unique<legion::Frame>();
    auto primary = std::make_unique<legion::Frame>();
    for (unsigned previous : {0xffffffffu, 0u, 16u, 35u, 71u, 72u, 8u}) {
        auto start = std::make_unique<legion::MissionStart>();
        auto& state = start->reset;
        state.progress_90a278 = previous;
        state.field_4af8f8 = start->field_4d857c = start->field_9098b0[0] = 0xa5a5a5a5;
        start->field_71b5f8 = 0xa5a5;
        start->offsets.toy.set32(0, 0xa5a5a5a5);
        start->offsets.w1oy.set32(0, 0xa5a5a5a5);
        start->offsets.w2oy.set32(0, 0xa5a5a5a5);
        std::fill_n(start->grid_83a4d0.begin(), 4, 0xa5);
        first->fill(0xa55a);
        second->fill(0x1234);
        primary->fill(0x5678);
        legion::LoadingDisplay display;
        display.adjustment = {0u - 5, 7};
        display.field_8564ec = 0xfffffffe;
        display.field_7533c8 = 7;
        display.inhibit_9e2570 = previous == 8;
        if (previous == 16) {
            display.shift_4d7de4 = -2;
            display.shift_4d7de8 = 3;
        } else if (previous == 35) {
            display.shift_4d7de4 = 1;
            display.shift_4d7de8 = -2;
        }
        if (previous != 0xffffffffu) {
            display.back = first.get();
            display.primary = primary.get();
        }
        unsigned polls = 0, frames = 0;
        display.cursor_position = [&] {
            const auto n = polls++;
            return legion::LoadingDisplay::Point{n, 0u - n};
        };
        display.lock_back = [&] { return frames & 1 ? second.get() : first.get(); };
        display.present = [&](const legion::Frame& pixels) {
            ++frames;
            const auto tag = "progress " + std::to_string(state.progress_90a278);
            trace.check(state.progress_90a278, 4, tag);
            for (auto value : display.cursor) trace.check(value, 4, tag + " cursor");
            trace.check(state.field_4af8f8, 4, tag + " reset");
            trace.check(start->offsets.toy.u32(0), 4, tag + " toy");
            trace.check(start->offsets.w1oy.u32(0), 4, tag + " w1oy");
            trace.check(start->offsets.w2oy.u32(0), 4, tag + " w2oy");
            trace.check(start->field_4d857c, 4, tag + " records");
            trace.bytes(std::span(start->grid_83a4d0).first(4), tag + " grid");
            trace.check(start->field_9098b0[0], 4, tag + " 9098b0");
            trace.check(start->field_71b5f8, 2, tag + " 71b5f8");
            for (auto pixel : pixels) trace.check(pixel, 2, tag);
        };
        world.start_after_briefing(app, *start, cursors, 1, {32767, 0x8123, 1, 0x4321, 3}, &display);
        world.clear_mission_records(*start, &display);
        trace.check(state.progress_90a278, 4, "visible progress");
        trace.check(polls, 4, "cursor samples");
        trace.check(frames, 4, "primary unlocks");
        trace.check(display.field_8564ec, 4, "0x8564ec");
        trace.check(display.field_7533c8, 4, "0x7533c8");
        for (auto value : display.cursor) trace.check(value, 4, "last cursor");
        trace.check(display.field_4aea4c, 2, "0x4aea4c");
        trace.check(display.busy_4b95d8, 4, "cursor guard");
        if (display.primary) {
            const auto address = display.back == first.get() ? 0x200000u : 0x2000000u;
            trace.check(address, 4, "drawing surface");
            trace.check(address, 4, "back lock");
        }
    }
    trace.finish();
    std::cout << "Matched two post-briefing passes and 48 presented progress frames\n";
    return 0;
}

namespace {
void prepare_team_rows(legion::TeamRows& rows) {
    static_assert(std::is_trivially_copyable_v<legion::TeamRows>);
    std::memset(&rows, 0xa5, sizeof rows);
    rows.player_names[1].set32(0, 0x00656e4f);
    rows.player_names[2].set32(0, 0x006f7754);
}
}

int verify_loading(const char* reference, const char* app) {
    const auto text = legion::load_game_text(app);
    Reference trace(reference);
    legion::GameTables tables(app, legion::GameTables::Rules::defer);
    legion::TableRandom cursors(tables.random_table);
    cursors.effects.set_state(1021);
    cursors.main.set_state(1013);
    legion::Random random;
    legion::CampaignMusic music(random);
    auto map = legion::load_mission_map(app, legion::Campaign::good, 1);
    legion::MusicPlayback audio(app, music, map);
    auto mission = std::make_unique<legion::PreparedMission>();
    std::array<legion::Unit, 180> units;
    auto buildings = std::make_unique<std::array<legion::Building, 800>>();
    random.seed(1); // Match the guest at 0x40f504 after constructing the audio fixture.
    legion::ObjectWorld world{tables, map.layers, *mission, random, audio, *buildings, units};
    auto first = std::make_unique<legion::Frame>();
    auto second = std::make_unique<legion::Frame>();
    auto primary = std::make_unique<legion::Frame>();
    auto setup = [&](legion::MissionStart& s, const legion::SetupOptions& options,
                     std::uint16_t width, std::uint16_t height) {
        s.profile.x.fill(0xa5a5a5a5);
        s.profile.y.fill(0xa5a5a5a5);
        world.setup_profile(app, s, cursors.main, options, {width, height, 0x13572468, 0x24681357});
        const auto& p = s.profile;
        const auto tag = std::string(p.section.data()) + " ";
        trace.check(p.roll_28, 4, tag + "ESP+28");
        trace.check(p.roll_e4, 4, tag + "ESP+e4");
        for (auto ch : std::string_view(p.section.data())) trace.check(ch, 1, tag + "section");
        trace.check(0, 1, tag + "terminator");
        trace.check(s.reset.field_71667c, 2, tag + "0x71667c");
        trace.check(world.mode_83e4d0, 4, tag + "0x83e4d0");
        for (auto word : {p.map_6cdf10, p.map_50747c, p.difficulty_8046ec, p.difficulty_507484})
            trace.check(word, 2, tag + "map and difficulty");
        auto row = [&](const auto& values, const char* name) {
            for (auto value : values) trace.check(value, sizeof(value), tag + name);
        };
        row(p.buildings, "buildings");
        row(p.vehicles, "vehicles");
        trace.check(p.tech_level, 4, tag + "TechLevel");
        trace.check(p.how_to_win, 4, tag + "HowToWin");
        row(p.win_data, "win data");
        row(p.trigger_type, "trigger type");
        row(p.trigger_val, "trigger value");
        row(p.trigger_effect, "trigger effect");
        row(p.trigger_data, "trigger data");
        row(p.trigger_time, "trigger time");
        trace.check(s.field_6ccad8, 4, tag + "StartCash");
        row(s.team_rows.field_834a00, "cash");
        row(s.team_rows.field_7533e0, "AI timers");
        trace.check(cursors.main.state(), 4, tag + "main cursor");
        trace.check(cursors.effects.state(), 4, tag + "effects cursor");
        trace.check(random.state(), 4, tag + "CRT state");
        trace.check(p.start_x, 2, tag + "selected x");
        trace.check(p.start_y, 2, tag + "selected y");
        row(p.x, "x slots");
        row(p.y, "y slots");
        for (auto word : {s.field_7168ce, s.field_71693e, s.field_859528, s.field_85952a,
                          s.field_834f88})
            trace.check(word, 2, tag + "camera and team count");
    };
    auto start = std::make_unique<legion::MissionStart>();
    for (bool full : {true, false}) {
        auto graphics = std::make_unique<legion::MissionGraphics>();
        auto& memory = graphics->memory;
        memory.arena.resize(0x800000);
        first->fill(0xa55a);
        second->fill(0x1234);
        legion::LoadingDisplay display;
        display.back = first.get();
        display.primary = primary.get();
        unsigned frames = 0, samples = 0;
        display.adjustment = {0u - 5, 7};
        display.cursor_position = [&] {
            const auto n = samples++;
            return legion::LoadingDisplay::Point{n, 0u - n};
        };
        display.lock_back = [&] { return frames & 1 ? second.get() : first.get(); };
        auto& count = start->reset.progress_90a278;
        count = 0;
        display.present = [&](const legion::Frame& pixels) {
            const auto tag = "loading frame " + std::to_string(++frames);
            trace.check(count, 4, tag);
            trace.check(memory.used, 4, tag + " arena cursor");
            trace.check(memory.blocks.size(), 2, tag + " allocations");
            std::span<const std::uint16_t> sample = pixels;
            if (frames < 70) sample = sample.subspan(375 * 640, 10 * 640);
            for (auto pixel : sample) trace.check(pixel, 2, tag);
        };
        const legion::MissionSettings input{1, 0, 0, 7, 1};
        start->field_9e37c0.fill(0xa5a5a5a5);
        start->field_668ccc = 7;
        start->field_4aee00 = 0x1234;
        map.layers = legion::load_map(app, full ? 52 : 14);
        legion::prepare_map(map.layers, mission->grids, 0);
        mission->prepare_coordinates();
        world.start_after_briefing(app, *start, cursors, 1, input, &display);
        world.clear_mission_records(*start, &display);
        legion::Record<16> time;
        unsigned offset = 0;
        for (auto word : {1997, 10, 3, 1, 12, 34, 56, 789}) {
            time.set16(offset, word);
            offset += 2;
        }
        graphics->palette.log_index = 62;
        for (auto& entry : graphics->palette.log) entry.bytes.fill(0xa5);
        graphics->sound_list.channels.fill(0xa5a5a5a5);
        for (auto& path : graphics->sound_list.paths) path.fill(static_cast<char>(0xa5));
        graphics->sample_handles.fill(0xa5a5a5a5);
        graphics->load_visible(app, time, start->reset.field_a06fd0, full ? 3 : 0,
                               3, !full, full, full, full, display, count);
        graphics->finish_without_sound(app, start->field_803c40, {&display, count});
        auto& screen = graphics->screen;
        screen.field_4d8578 = 0xffffffff;
        graphics->enter_screen(full, !full, display, [&](unsigned ms) {
            trace.check(ms, 4, "Sleep");
        });
        world.set_mission_variables(*start, *graphics, cursors, input, full,
                                    0xfffff981u + full, 0x347a1dca);
        world.field_4afad8 = world.field_4afadc = 0xffffffff;
        world.shuffle_deck(cursors.main);
        world.deal_cards(*start, full, 3, 3 * full, full);
        world.set_team_defaults(*start, input.difficulty, full, full);
        prepare_team_rows(start->team_rows);
        if (full) start->team_rows.field_6df140 = {0, 1, 0, 1, 0, 1, 0, 1};
        world.initialize_teams(*start, text, cursors.main, 3 + 5 * full, full, full, full);
        tables.load_rules(app); // 0x4166ce, between two RET-only calls to 0x40c310.
        auto& commands = start->commands;
        static_assert(std::is_trivially_copyable_v<legion::MissionCommands>);
        std::memset(&commands, 0xa5, sizeof commands);
        start->initialize_commands(*graphics);
        trace.check(count, 4, "final progress");
        trace.check(samples, 4, "cursor polls");
        for (auto value : display.cursor) trace.check(value, 4, "screen cursor");
        trace.check(screen.field_4d8578, 4, "resolution flag");
        trace.check(screen.field_762f60, 2, "0x762f60");
        trace.check(screen.field_85e774, 2, "0x85e774");
        trace.check(screen.field_85e76a, 2, "0x85e76a");
        trace.check(screen.field_85e768, 2, "0x85e768");
        trace.check(screen.field_80315c, 2, "0x80315c");
        trace.check(screen.field_7166a4, 2, "0x7166a4");
        trace.check(screen.field_66cdc8, 2, "0x66cdc8");
        trace.check(screen.field_66d194, 2, "0x66d194");
        trace.check(screen.field_853044, 2, "0x853044");
        trace.check(screen.field_853028, 2, "0x853028");
        trace.check(screen.field_834fb4, 2, "0x834fb4");
        trace.check(screen.field_834fb2, 2, "0x834fb2");
        trace.check(screen.field_7733b2, 2, "0x7733b2");
        trace.check(screen.field_7733ae, 2, "0x7733ae");
        trace.check(screen.field_7733d0, 2, "0x7733d0");
        trace.check(screen.field_716630, 2, "0x716630");
        trace.check(screen.field_7166ac, 2, "0x7166ac");
        trace.check(screen.field_71a2d8, 2, "0x71a2d8");
        trace.check(screen.field_762f54, 2, "0x762f54");
        trace.check(screen.field_8464e0, 2, "0x8464e0");
        trace.check(screen.field_7ffed2, 2, "0x7ffed2");
        trace.check(screen.field_719f8a, 2, "0x719f8a");
        trace.check(screen.field_4c1dac, 2, "0x4c1dac");
        for (auto value : screen.field_857500) trace.check(value, 2, "0x857500");
        for (auto value : screen.field_66d400) trace.check(value, 2, "0x66d400");
        for (auto value : screen.field_66d3c0) trace.check(value, 2, "0x66d3c0");
        for (auto value : screen.field_67fdd0) trace.check(value, 2, "0x67fdd0");
        for (auto value : screen.field_8392f0) trace.check(value, 2, "0x8392f0");
        for (auto value : screen.field_75a9e0) trace.check(value, 2, "0x75a9e0");
        for (auto value : screen.field_75a9d0) trace.check(value, 2, "0x75a9d0");
        for (auto value : screen.field_71b2f0) trace.check(value, 2, "0x71b2f0");
        for (auto value : screen.field_71b310) trace.check(value, 2, "0x71b310");
        for (auto value : screen.field_753400) trace.check(value, 2, "0x753400");
        for (auto value : screen.field_753420) trace.check(value, 2, "0x753420");
        for (auto value : screen.field_716740) trace.check(value, 2, "0x716740");
        for (auto value : screen.field_716760) trace.check(value, 2, "0x716760");
        for (auto value : screen.field_66cd50) trace.check(value, 2, "0x66cd50");
        for (auto value : screen.field_77b4c0) trace.check(value, 2, "0x77b4c0");
        for (auto value : screen.field_77b4a0) trace.check(value, 2, "0x77b4a0");
        for (auto value : start->field_9e37c0) trace.check(value, 4, "0x9e37c0");
        trace.bytes(start->grid_83e4e0.bytes, "0x83e4e0");
        for (auto value : {start->field_77b760, start->field_6dd17c, start->field_6df0f0,
                           start->field_6df130, start->field_6df132, start->field_6df0f2,
                           graphics->palette.field_7ffe50, start->field_668ccc, start->field_75ba10,
                           start->field_4aee00, start->field_803c40, start->field_834f88,
                           start->field_83a402, start->field_6e5b38, start->field_804310})
            trace.check(value, 2, "mission variables");
        trace.check(start->field_834f84, 4, "clock seed");
        trace.check(cursors.main.state(), 4, "main cursor after team setup");
        trace.check(cursors.effects.state(), 4, "effects cursor seed");
        trace.check(start->field_7fbe44, 4, "0x7fbe44");
        for (auto value : start->field_75ba20) trace.check(value, 2, "0x75ba20");
        trace.bytes(world.deck.bytes, "shuffled deck");
        trace.check(world.field_4afad8, 4, "0x4afad8");
        trace.check(world.field_4afadc, 4, "0x4afadc");
        trace.check(world.flag_6df3d4, 2, "0x6df3d4");
        for (auto value : {start->field_852b14, start->field_834f90, start->field_858514,
                           start->field_66d418, start->field_78bd70, start->field_6729b0,
                           start->field_8464ee, start->field_716674})
            trace.check(value, 2, "team defaults");
        for (auto value : start->field_71b5e0) trace.check(value, 2, "0x71b5e0");
        for (const auto& row : {start->field_803e60, start->field_803c50, start->field_67fda0,
                                start->field_803170, start->field_6cc860, start->field_7ffe90,
                                start->field_668900, start->field_6e5c10})
            for (auto value : row) trace.check(value, 2, "team row");
        trace.check(start->field_6ccad8, 4, "0x6ccad8");
        trace.check(start->difficulty_band, 4, "difficulty band");
        trace.check(start->field_ebp_24, 4, "EBP-0x24");
        trace.bytes(world.teams.bytes, "team table");
        compare_team_rows(trace, *start, cursors.main);
        trace.rows(tables.buildings, "building rules");
        trace.rows(tables.units, "unit rules");
        trace.rows(tables.effects, "effect rules");
        trace.bytes(tables.field_4b5ee8.bytes, "stuff tail");
        trace.rows(tables.editor, "editor");
        trace.check(tables.last_editor, 4, "last editor");
        trace.bytes(tables.depend.bytes, "depend");
        trace.bytes(tables.vdepend.bytes, "vdepend");
        trace.bytes(tables.build.bytes, "build");
        trace.bytes(commands.field_66d910.bytes, "0x66d910");
        trace.bytes(commands.field_9d63b0.bytes, "0x9d63b0");
        trace.bytes(commands.field_9d49f0.bytes, "0x9d49f0");
        trace.bytes(commands.field_671a20.bytes, "0x671a20");
        trace.bytes(commands.field_79fdf0.bytes, "0x79fdf0");
        trace.bytes(commands.field_a55c00.bytes, "0xa55c00");
        trace.bytes(commands.field_a549f0.bytes, "0xa549f0");
        trace.bytes(commands.field_a539f0.bytes, "0xa539f0");
        trace.bytes(commands.field_a54c00.bytes, "0xa54c00");
        trace.bytes(commands.field_a239f0.bytes, "0xa239f0");
        trace.bytes(commands.field_a55e00.bytes, "0xa55e00");
        trace.bytes(commands.field_a56010.bytes, "0xa56010");
        trace.bytes(commands.field_9e2db0.bytes, "0x9e2db0");
        trace.bytes(std::span(commands.field_9e6400.bytes).first(12), "0x9e6400");
        trace.check(commands.field_66ccf0, 2, "0x66ccf0");
        trace.check(commands.field_834f94, 2, "0x834f94");
        trace.check(commands.field_668910, 2, "0x668910");
        trace.check(commands.field_83a3f6, 2, "0x83a3f6");
        trace.check(commands.field_67fd94, 2, "0x67fd94");
        trace.check(commands.field_4af798, 4, "0x4af798");
        trace.check(commands.field_4af79c, 4, "0x4af79c");
        trace.check(commands.field_9e2540, 4, "0x9e2540");
        trace.check(commands.field_a239dc, 4, "0xa239dc");
        trace.check(commands.field_a239d4, 4, "0xa239d4");
        trace.check(commands.field_a239d8, 4, "0xa239d8");
        trace.check(commands.field_a54bf0, 4, "0xa54bf0");
        trace.check(commands.field_a56000, 4, "0xa56000");
        trace.check(commands.field_4aea58, 4, "0x4aea58");
        trace.check(commands.field_90a26c, 4, "0x90a26c");
        trace.check(start->field_668ccc, 2, "local command row");
        trace.check(graphics->palette.log_index, 2, "log index");
        trace.rows(graphics->palette.log, "loading log");
        trace.check(graphics->sound_list.count, 2, "sound count");
        for (auto channel : graphics->sound_list.channels) trace.check(channel, 4, "channel");
        for (const auto& path : graphics->sound_list.paths)
            trace.bytes(std::span(reinterpret_cast<const std::uint8_t*>(path.data()), path.size()),
                        "sound path");
        for (auto handle : graphics->sample_handles) trace.check(handle, 4, "cleared handle");
        trace.check(graphics->animation_4afbe4, 4, "animation");
        trace.bytes(graphics->palette.tint.bytes, "palette tint");
        trace.rows(graphics->palette.shades, "shade");
        trace.check(memory.total, 4, "total allocated");
        for (unsigned i = 0; i < memory.blocks.size(); ++i) {
            trace.check(memory.blocks[i].in_arena, 2, "allocation origin");
            trace.bytes(memory.bytes(i), "loading block " + std::to_string(i));
        }
        const legion::SetupOptions options{full, 3, full, 0, 0, 0};
        setup(*start, options, screen.field_80315c, screen.field_7166a4);
        start->field_6cc850 = graphics->tiles.mode;
        world.place_starting_objects(app, *start, options, text);
        mission->terrain = full ? 3 : 0;
        mission->variant = 7;
        world.initialize_radar(*start, *graphics, input, {});
        const auto tag = std::string(start->profile.section.data()) + " return ";
        trace.rows(units, tag + "unit");
        trace.rows(*buildings, tag + "building");
        trace.bytes(map.layers.t, tag + "MAPT");
        trace.bytes(map.layers.l, tag + "MAPL");
        trace.bytes(map.layers.o, tag + "MAPO");
        trace.bytes(map.layers.ovl, tag + "MAPOVL");
        trace.bytes(map.layers.cx, tag + "MAPCX");
        trace.bytes(map.layers.cy, tag + "MAPCY");
        trace.bytes(map.layers.ct, tag + "MAPCT");
        trace.bytes(mission->grids.coordinate_types, tag + "occupied");
        trace.bytes(start->grid_8464f0, tag + "owners");
        trace.bytes(start->grid_78bdd0, tag + "mapped owners");
        trace.bytes(mission->grids.grid_668cf0, tag + "redraw 2");
        trace.bytes(mission->grids.grid_70e620, tag + "redraw 3");
        trace.bytes(mission->grids.grid_66da10, tag + "visible");
        trace.bytes(mission->grids.grid_672d80, tag + "visible words");
        trace.check(start->field_6cc850, 4, tag + "scale");
        trace.check(start->head_665680, 4, tag + "free head");
        trace.rows(std::span(start->pool).first(300), tag + "pool");
        trace.rows(start->rows_5bbd40, tag + "team links");
        compare_team_rows(trace, *start, cursors.main);
        trace.check(mission->variant, 2, tag + "terrain variant");
        trace.check(graphics->palette.log_index, 2, tag + "radar log cursor");
        trace.rows(graphics->palette.log, tag + "radar log");
        trace.bytes(start->grid_7f7e30, tag + "radar colors");
        trace.bytes(start->grid_7fbe50, tag + "radar objects");
        trace.check(start->field_668cce, 2, tag + "radar flag");
        auto& mouse = start->input;
        mouse.left = 0;
        mouse.origin_x = 27;
        mouse.origin_y = -23;
        mouse.keys_71b3e0[0x36] = 2;
        mouse.keys_71b3e0[0x2a] = 4;
        mouse.keys_71b3e0[0x9d] = 8;
        mouse.keys_71b3e0[0x1d] = 1;
        mouse.field_aa2244 = full;
        start->field_90a280 = full;
        start->field_4d8574 = 7;
        start->field_4af6c4 = 9;
        int polls = 0;
        start->initialize_input(full, *graphics, display, [&](unsigned ms) {
            trace.check(ms, 4, tag + "startup wait");
        }, [&] {
            ++polls;
            mouse.field_507364 = polls < 8;
            mouse.raw_x = (polls & 1023) - 100;
            mouse.raw_y = (polls & 511) - 20;
            mouse.raw_left = (polls >> 5) & 1;
            mouse.raw_right = (polls >> 6) & 1;
        });
        trace.check(polls, 4, tag + "input polls");
        trace.check(start->field_4af6c4, 4, tag + "0x4af6c4");
        for (auto word : {start->field_668ccc, start->field_75ba10, start->field_4d8574,
                          mouse.previous_left, mouse.previous_x, mouse.previous_y, mouse.x, mouse.y,
                          mouse.left, mouse.right, mouse.pressed, mouse.field_716632,
                          mouse.field_803154, mouse.field_67fdbc})
            trace.check(word, 2, tag + "input state");
        for (unsigned i = 0; i < mouse.history.size(); ++i)
            for (auto word : mouse.history[i])
                trace.check(word, 2, tag + "input column " + std::to_string(i));
        start->field_6cc940.fill(0xa5a5a5a5);
        start->field_6682e0.fill(0xa5a5);
        start->field_7533c6 = start->field_6df138 = start->field_5bbcda = start->field_859580 = 0xa5a5;
        start->field_7167e0 = start->field_6e5b3a = start->field_75ed40 = 0xa5a5;
        trace.check(world.finish_initialization(*start, *graphics, time, {}), 2, tag + "InitGame AX");
        trace.check(world.field_6df3b0, 4, tag + "0x6df3b0");
        for (auto word : {start->field_7533c6, start->field_6df138, start->field_5bbcda,
                          start->field_859580, start->field_7167e0, start->field_6e5b3a, start->field_75ed40})
            trace.check(word, 2, tag + "final flags");
        trace.bytes(start->time_a134e0.bytes, tag + "local time");
        for (auto value : start->field_6cc940) trace.check(value, 4, tag + "0x6cc940");
        for (auto value : start->field_6682e0) trace.check(value, 2, tag + "0x6682e0");
        trace.check(start->profile.field_8046e8, 4, tag + "0x8046e8");
        trace.check(graphics->palette.log_index, 2, tag + "final log cursor");
        trace.rows(graphics->palette.log, tag + "final log");
        trace.check(start->reset.field_4aede8, 4, tag + "0x4aede8");
    }
    auto defaults = std::make_unique<legion::MissionStart>();
    auto extra_rows = [&](unsigned players, int level, int bonus, unsigned seed) {
        defaults->field_803c40 = players;
        defaults->field_834f88 = 2;
        cursors.main.set_state(seed);
        prepare_team_rows(defaults->team_rows);
        world.set_team_defaults(*defaults, 7, 1, 0);
        world.initialize_teams(*defaults, text, cursors.main, level, bonus, 1, 0);
        compare_team_rows(trace, *defaults, cursors.main);
        trace.check(defaults->difficulty_band, 4, "remaining difficulty band");
        trace.check(defaults->field_ebp_24, 4, "remaining EBP-0x24");
    };
    extra_rows(1, 5, 1, 1020);
    extra_rows(2, 6, 1, 0);
    extra_rows(1, -7, -1, 97);
    extra_rows(1, 32767, 1, 200);
    defaults->field_803c40 = 1;
    for (auto difficulty : {2, 3, 6, 7}) {
        world.set_team_defaults(*defaults, difficulty, 1, 0);
        trace.check(defaults->difficulty_band, 4, "difficulty threshold");
        trace.bytes(world.teams.bytes, "side 1 team table");
    }
    auto deal = [&](unsigned side, unsigned number, unsigned players, unsigned terrain, unsigned mode) {
        auto state = std::make_unique<legion::MissionStart>();
        state->field_803c40 = players;
        state->field_834f88 = 3;
        state->field_668ccc = 1;
        state->field_75ba20.fill(0xffff);
        world.field_4afad8 = 63;
        const auto scratch = world.deal_cards(*state, side, number, terrain, mode);
        for (auto value : state->field_75ba20) trace.check(value, 2, "opening hand");
        trace.check(world.field_4afad8, 4, "deck index");
        trace.check(world.field_4afadc, 4, "preset");
        return scratch;
    };
    deal(0, 2, 1, 0, 0);
    deal(0, 4, 1, 0, 0);
    deal(1, 3, 1, 0, 0);
    deal(1, 2, 1, 0, 0);
    deal(1, 2, 1, 3, 0);
    world.deck.set16(126, 23);
    for (unsigned i = 0; i <= 12; ++i) world.deck.set16(2 * i, 5);
    world.deck.set16(0, 15);
    world.deck.set16(2, 11);
    world.deck.set16(8, 17);
    world.deck.set16(14, 18);
    deal(1, 3, 1, 0, 1);
    world.deck.set16(0, 42);
    world.deck.set16(2, 45);
    deal(0, 2, 2, 0, 0);
    for (auto offset : {0, 2, 8, 14}) world.deck.set16(offset, 5);
    const auto scratch = deal(0, 1, 1, 0, 0);
    for (auto value : scratch.counts) trace.check(value, 4, "deal scratch count");
    trace.check(scratch.candidate, 4, "replacement cursor");
    random.seed(0x12345678);
    cursors.main.set_state(1023);
    cursors.effects.set_state(513);
    auto profile_case = [&](unsigned players, legion::SetupOptions options) {
        defaults->field_803c40 = players;
        defaults->team_rows.field_7533e0.fill(0xa5a5a5a5);
        defaults->profile.buildings.fill(0xa5a5);
        defaults->profile.vehicles.fill(0xa5a5);
        defaults->field_834f88 = 7;
        defaults->field_668ccc = 2;
        setup(*defaults, options, 20, 15);
    };
    for (std::uint16_t side : {0, 1})
        for (std::int16_t n = 1; n <= 15; ++n) profile_case(1, {side, n, 0, 0, 0, 0});
    for (std::int16_t n = 1; n <= 9; ++n) profile_case(1, {0, n, 1, 0, 0, 0});
    profile_case(2, {1, 1, 0, 1, 1, 0});
    profile_case(3, {1, 2, 0, 2, 2, 0});
    profile_case(1, {1, 3, 1, 3, 3, 0});
    profile_case(1, {1, 4, 1, 2, 4, 2});
    trace.finish();
    std::cout << "Matched visible loading, eight deals, six team setups and 45 profile reads\n";
    return 0;
}
