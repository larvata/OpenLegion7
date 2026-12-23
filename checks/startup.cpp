#include "panels.hpp"
#include "team_rows.hpp"
#include "objects.hpp"
#include "game_text.hpp"
#include "music_playback.hpp"
#include "reference.hpp"
#include <iostream>
#include <memory>

int verify_startup(const char* reference, const char* app) {
    Reference trace(reference);
    legion::Record<4> selector;
    trace.read(selector.bytes);
    const auto language = selector.u32(0);
    const auto text = legion::load_game_text(app, language);
    legion::GameTables tables(app);
    legion::Random random;
    legion::CampaignMusic music(random);
    auto map = legion::load_mission_map(app, legion::Campaign::good, 1, language);
    legion::MusicPlayback audio(app, music, map);
    auto mission = std::make_unique<legion::PreparedMission>();
    std::array<legion::Unit, 180> units;
    auto buildings = std::make_unique<std::array<legion::Building, 800>>();
    legion::ObjectWorld world{tables, map.layers, *mission, random, audio, *buildings, units};
    legion::TableRandom cursors(tables.random_table);
    auto graphics = std::make_unique<legion::MissionGraphics>();
    unsigned total = 0, structures = 0;
    std::unique_ptr<legion::MissionStart> s;
    for (unsigned scenario = 0; scenario < 39; ++scenario) {
        const bool multi = scenario >= 30;
        const auto side = std::uint16_t(scenario >= 15);
        const auto number = std::int16_t(scenario % 15 + 1);
        s = std::make_unique<legion::MissionStart>();
        for (auto& unit : units) unit.bytes.fill(0xa5);
        for (auto& node : s->pool) node.bytes.fill(0xa5);
        for (auto& row : s->rows_5bbd40) row.bytes.fill(0xa5);
        buildings->fill({});
        s->field_6df1b0.set16(0x56, 0x55aa);
        s->field_83a402 = 798;
        s->field_6cc850 = 1;
        mission->prepare_coordinates();
        s->field_803c40 = multi ? 3 : 1;
        s->field_834f88 = scenario == 38 ? 6 : multi ? 3 + (scenario - 30) % 4 : 3;
        s->field_668ccc = 1;
        s->field_803c48 = 0xffff;
        cursors.main.set_state(1019);
        random.seed(1);
        s->initialize_pool(3, cursors.main);
        s->team_rows.field_6df140[3] = 1;
        s->team_rows.field_6df140[1] = side;
        s->team_rows.field_835260.fill(0xa5a5a5a5);
        const auto index = multi ? scenario - 30 : 0;
        const legion::SetupOptions options{side, number, 0, 0, index % 4,
                                           scenario == 38 ? 2u : 0u, index % 3, language};
        world.setup_profile(app, *s, cursors.main, options, {20, 15, 0, 0});
        map.layers = legion::load_map(app, s->profile.map_6cdf10);
        legion::prepare_map(map.layers, mission->grids, 0);
        world.clear_mission_records(*s);
        world.place_vehicles(app, *s, options, text);
        auto compare_units = [&](const std::string& tag) {
            trace.rows(units, tag + "unit");
            trace.bytes(mission->grids.coordinate_types, tag + "occupied");
            trace.bytes(map.layers.l, tag + "MAPL");
            auto row = [&](const auto& values, const char* name) {
                for (auto value : values) trace.check(value, sizeof(value), tag + name);
            };
            const auto& r = s->team_rows;
            row(r.field_804700, "team count");
            row(r.field_672d60, "types 0 and 1");
            row(r.field_6724b0, "type count");
            row(r.field_6df3e0, "serials");
            row(s->reset.counters_40f5c0[3], "created");
            trace.check(s->field_6e5b38, 2, tag + "unit limit");
            trace.check(s->field_4b5650, 4, tag + "unit index");
            trace.check(s->field_4b5bb0, 4, tag + "destination x");
            trace.check(s->field_4b5bb4, 4, tag + "destination y");
            trace.check(s->field_6ccad8, 4, tag + "cash");
            row(r.field_834a00, "balance");
            trace.check(s->head_665680, 4, tag + "free head");
            trace.rows(std::span(s->pool).first(64), tag + "pool");
            trace.rows(s->rows_5bbd40, tag + "team lists");
            row(s->field_8750d0, "timers");
            trace.check(cursors.main.state(), 4, tag + "cursor");
            trace.check(random.state(), 4, tag + "CRT");
        };
        const auto tag = std::string(s->profile.section.data()) + " ";
        compare_units(tag);
        unsigned building_calls = 0;
        if (!multi) {
            building_calls = world.place_campaign_ai(app, *s, options, text);
            compare_units(tag + "after AI ");
        }
        trace.rows(*buildings, tag + "building");
        trace.bytes(map.layers.t, tag + "MAPT");
        trace.bytes(s->grid_8464f0, tag + "owner");
        trace.bytes(s->grid_78bdd0, tag + "mapped owner");
        for (auto v : s->team_rows.field_853050) trace.check(v, 2, tag + "serial");
        for (auto v : s->team_rows.field_85e7d0) trace.check(v, 2, tag + "building count");
        for (auto v : s->team_rows.field_77b490) trace.check(v, 2, tag + "type 10");
        trace.rows(std::span(s->pool).first(300), tag + "AI pool");
        trace.check(s->field_8349f0, 2, tag + "flagged count");
        for (auto v : s->field_835040) trace.check(v, 2, tag + "flagged slot");
        const auto& p = s->profile;
        trace.check(p.placement_x, 2, tag + "last X");
        trace.check(p.placement_y, 2, tag + "last Y");
        if (!multi) trace.check(building_calls, 4, tag + "bt calls");
        world.finish_setup(app, *s, options, text, building_calls);
        compare_units(tag + "return ");
        for (auto value : s->team_rows.field_835260) trace.check(value, 4, tag + "AI setting");
        trace.check(p.difficulty_8046ec, 2, tag + "difficulty");
        trace.check(p.difficulty_507484, 2, tag + "active difficulty");
        trace.check(world.mode_83e4d0, 4, tag + "variant");
        trace.check(p.field_8046e8, 4, tag + "8046e8");
        trace.check(p.field_8046f0, 4, tag + "8046f0");
        trace.check(p.field_85e76c, 4, tag + "85e76c");
        trace.bytes(map.layers.o, tag + "MAPO");
        trace.bytes(map.layers.ovl, tag + "MAPOVL");
        trace.bytes(map.layers.cx, tag + "MAPCX");
        trace.bytes(map.layers.cy, tag + "MAPCY");
        trace.bytes(map.layers.ct, tag + "MAPCT");
        trace.check(map.layers.coordinate_count, 2, tag + "coordinate count");
        for (auto v : p.buildings) trace.check(v, 2, tag + "building availability");
        for (auto v : p.vehicles) trace.check(v, 2, tag + "vehicle availability");
        trace.check(p.tech_level, 4, tag + "tech");
        compare_team_rows(trace, *s, cursors.main);
        legion::Record<2> terrain;
        trace.read(terrain.bytes);
        mission->terrain = terrain.i16(0);
        if (!multi) {
            const auto campaign = side ? legion::Campaign::bad : legion::Campaign::good;
            const auto installed = legion::load_mission_map(app, campaign, number, language);
            if (mission->terrain != installed.terrain) throw std::runtime_error(tag + "terrain");
        }
        s->field_668cce = 123;
        mission->variant = 7;
        legion::MissionSettings settings{};
        settings.field_5474a0 = scenario & 3;
        for (unsigned i = 0; i < s->grid_6e0e80.size(); ++i)
            s->grid_6e0e80[i] = std::uint8_t(0x11223344u >> (8 * (i % 4)));
        s->grid_85a760.fill(0xa5);
        world.initialize_radar(*s, *graphics, settings, {});
        trace.bytes(s->grid_7f7e30, tag + "radar colors");
        trace.bytes(s->grid_7fbe50, tag + "radar objects");
        trace.check(s->field_668cce, 2, tag + "radar flag");
        trace.check(mission->variant, 2, tag + "terrain variant");
        trace.bytes(s->grid_85a760, tag + "radar visibility");
        for (auto& bld : *buildings) structures += bld.u32(0) != 0;
        for (const auto& u : units) total += u.u16(0) != 0;
    }
    s->field_803c40 = 1;
    s->field_834f88 = 3;
    s->field_5bcd74 = 3;
    (*buildings)[0].set32(4, 6);
    (*buildings)[1].set32(4, 2);
    (*buildings)[2].set32(4, 22);
    units[1].set16(2, 43);
    s->initialize_pool(s->profile.difficulty_507484, cursors.main);
    auto link = [&](int team, int building, int unit) {
        world.link_member(*s, team, building, unit);
        trace.check(s->head_665680, 4, "mixed free head");
        trace.rows(std::span(s->pool).first(6), "mixed pool");
        trace.rows(s->rows_5bbd40, "mixed lists");
        for (auto value : s->field_8750d0) trace.check(value, 2, "building timer");
    };
    link(0, -1, 0);
    link(4, -1, 0);
    link(2, 0, -1);
    link(2, 1, -1);
    link(92, -1, 1);
    link(2, 2, -1);
    link(2, -1, 1);
    link(3, 1, -1);
    world.mode_83e4d0 = 0;
    auto& r = s->team_rows;
    r.field_7533e0[2] = 1;
    s->field_83a402 = 1;
    auto& b = (*buildings)[1];
    b.set32(0, 2);
    b.set32(8, 1);
    b.set32(24, 30);
    b.set32(28, 40);
    b.set32(32, 3);
    b.set32(36, 4);
    s->field_4b5bb8 = 4;
    s->field_6df1b0.bytes.fill(0xa5);
    auto row = [&](const auto& values, const char* name) {
        for (auto value : values) trace.check(value, sizeof(value), name);
    };
    auto create = [&](int type, int team, int cost) {
        const auto result = world.create_unit(*s, type, team, 368, 816, cost, 0, text);
        trace.check(result, 2, "create result");
        trace.rows(std::span(units).first(12), "created unit");
        row(r.field_804700, "team count");
        row(r.field_672d60, "types 0 and 1");
        row(r.field_834a00, "cost");
        row(s->reset.counters_40f5c0[3], "created");
        trace.check(s->field_4b5650, 4, "unit index");
        trace.check(s->field_4b5bb0, 4, "destination x");
        trace.check(s->field_4b5bb4, 4, "destination y");
        trace.check(s->head_665680, 4, "free head");
        trace.rows(s->rows_5bbd40, "team lists");
        trace.check(s->field_8349f0, 2, "flag 2 count");
        row(s->field_835040, "flag 2 slots");
    };
    s->field_4b5bb0 = 31;
    s->field_4b5bb4 = 43;
    create(38, 1, 5);
    s->field_4b5bb0 = 33;
    s->field_4b5bb4 = 43;
    create(0, 1, 101);
    create(1, 2, -11);
    create(20, 2, 301);
    for (int flag = 1; flag <= 4; ++flag) create(14 + 256 * flag, 1, 8);
    create(14, 92, 3);
    create(44, 1, 0);
    r.field_804700[1] = 60;
    create(2, 1, 0);
    r.field_804700[1] = 0;
    for (int i = 0; i < 177; ++i) units[i].set16(0, 1);
    create(2, 1, 0);
    trace.bytes(s->field_6df1b0.bytes, "limit message");
    for (auto value : {s->field_773408, s->field_805a54, s->field_79fde4})
        trace.check(value, 2, "limit state");
    trace.check(s->field_4b5b3c, 4, "limit timer");
    trace.check(s->field_4b5b40, 4, "limit flag");
    trace.rows(std::span(s->pool).first(16), "creation pool");
    trace.bytes(mission->grids.coordinate_types, "occupied");
    row(r.field_6724b0, "type count");
    row(r.field_6df3e0, "serials");
    buildings->fill({});
    (*buildings)[0].set32(0, 0x10000);
    (*buildings)[1].set32(12, 0x10000);
    s->field_803c48 = std::uint16_t(-12);
    auto reserve = [&](int team) {
        s->field_83a402 = 123;
        trace.check(world.reserve_building(*s, team), 2, "building slot");
        trace.check(s->field_83a402, 2, "building limit");
        trace.rows(*buildings, "reserved building");
    };
    reserve(2);
    reserve(1);
    for (int i = 0; i < 796; ++i) (*buildings)[i].set32(0, 1);
    reserve(3);
    reserve(1);
    s->field_803c40 = 2;
    s->field_834f88 = 3;
    s->field_803c48 = 32767;
    (*buildings)[531].set32(0, 0);
    reserve(2);
    (*buildings)[530].set32(0, 0);
    reserve(2);
    reserve(3);
    (*buildings)[532].set32(0, 0);
    reserve(3);
    buildings->fill({});
    s->field_75ba10 = 1;
    s->field_4b5b78 = 7;
    s->reset.counters_40f5f6[1][1] = 1; // 0x9d5a70
    s->grid_6e0e80.fill(0x11);
    r.field_853050.fill(0x7fff);
    for (auto& bld : std::span(*buildings).first(50)) {
        bld.set32(40, 0xa5a5a5a5);
        bld.set32(80, 0xa5a5a5a5);
    }
    s->field_4adb30 = s->field_803c40 = s->field_668ccc = 1;
    s->field_803c48 = 0xffff;
    r.field_6df140[1] = 0;
    r.field_6df140[2] = 1;
    for (unsigned cell = 0; cell < 16384; ++cell)
        mission->inverse[cell] = ((cell & 127) << 16) | 0xf000 | (cell >> 7);
    auto rectangle = [&](int n, int x, int y, int w, int h) {
        s->field_9098b0[n] = x;
        s->field_909ef0[n] = y;
        s->field_909bd0[n] = w;
        s->field_909590[n] = h;
    };
    for (int n = 0; n < 50; ++n) {
        const auto tag = "footprint " + std::to_string(n) + " ";
        s->field_6cc850 = 1 + n % 2;
        mission->grids.grid_66da10.fill(0xa5);
        mission->grids.grid_672d80.fill(0xa5);
        s->grid_85a760.fill(0xa5);
        s->field_753410 = 9;
        s->field_4b5654 = 123;
        s->field_83a402 = 55;
        s->grid_8464f0.fill(0xa5);
        map.layers.l.fill(0xa5);
        s->grid_78bdd0.fill(0xa5);
        mission->grids.grid_70e620.fill(0xa5);
        mission->grids.grid_668cf0.fill(0xa5);
        s->field_6df1b0.bytes.fill(0xa5);
        s->field_773408 = s->field_805a54 = s->field_79fde4 = 55;
        s->field_4b5b3c = s->field_4b5b40 = 55;
        for (int cell = 0; cell < 16384; ++cell) {
            const int t = n < 46 ? (cell % 2 ? 3064 : 3000) : (cell % 2 ? 2999 : 3065);
            map.layers.t[cell * 2] = std::uint8_t(t);
            map.layers.t[cell * 2 + 1] = std::uint8_t(t >> 8);
        }
        s->field_9098b0.fill(9999);
        rectangle(0, 22, 31, 2, 5);
        rectangle(1, 21, 30, 2, 1);
        rectangle(199, 24, 31, 7, 8);
        r.field_85e7d0[1] = n == 47 ? 266 : 265;
        r.field_85e7d0[2] = n == 48 ? 266 : 265;
        const int team = (n >= 23 && n < 46) || n == 48 ? 2 : 1;
        const auto result = world.create_building(*s, n == 49 ? 23 : n % 23, team, 24, 32);
        trace.check(result, 2, tag + "slot");
        trace.check(s->field_83a402, 2, tag + "limit");
        trace.check(s->field_4b5654, 4, tag + "index");
        trace.check(s->field_753410, 2, tag + "flag");
        trace.rows(std::span(*buildings).first(50), tag + "reserved");
        trace.bytes(map.layers.t, tag + "MAPT");
        trace.bytes(map.layers.l, tag + "MAPL");
        trace.bytes(s->grid_8464f0, tag + "owner");
        trace.bytes(s->grid_78bdd0, tag + "mapped owner");
        trace.bytes(mission->grids.grid_70e620, tag + "redraw 3");
        trace.bytes(mission->grids.grid_668cf0, tag + "redraw 2");
        row(s->field_9098b0, "rectangle X");
        trace.bytes(s->field_6df1b0.bytes, tag + "message");
        for (auto value : {s->field_773408, s->field_805a54, s->field_79fde4})
            trace.check(value, 2, tag + "message state");
        trace.check(s->field_4b5b3c, 4, tag + "timer");
        trace.check(s->field_4b5b40, 4, tag + "duration");
        trace.bytes(mission->grids.grid_66da10, tag + "visibility");
        trace.bytes(mission->grids.grid_672d80, tag + "visibility words");
        trace.bytes(s->grid_85a760, tag + "revealed");
        for (const auto* values : {&s->field_773440, &s->field_77b460, &s->field_77b470,
                                   &s->field_77b480, &r.field_716640, &r.field_716660,
                                   &r.field_716d70, &r.field_70d860, &s->field_70db40,
                                   &r.field_77b490, &r.field_7f7df0, &r.field_85e7d0})
            row(*values, "building team state");
        trace.check(r.field_66ccf2, 2, tag + "bases");
        trace.check(r.field_6df700, 2, tag + "base X");
        trace.check(r.field_6df702, 2, tag + "base Y");
        trace.check(s->field_4b5b78, 2, tag + "cycle");
        row(r.field_853050, "building serials");
        row(r.field_834a00, "balance");
        trace.check(s->head_665680, 4, tag + "free head");
        trace.rows(std::span(s->pool).first(80), tag + "pool");
        trace.rows(s->rows_5bbd40, tag + "lists");
        row(s->field_8750d0, "timers");
    }
    trace.finish();
    std::cout << "Matched " << total << " starting vehicles and " << structures << " buildings on 39 installed mission sections, eight list calls, twelve creation calls, eight building reservations and 50 footprint cases\n";
    return 0;
}
