#include "state_checksum.hpp"
#include "music_playback.hpp"
#include "reference.hpp"
#include <iostream>
#include <memory>
#include <vector>

namespace {
// Matches the fill in checks/state_checksum.s.
struct Memory {
    std::uint32_t id;
    std::uint8_t at(std::uint32_t address) const {
        auto h = address * 0x9e3779b1u + id * 0x1000193u;
        h ^= h >> 15;
        return std::uint8_t(h * 0x85ebca6bu >> 24);
    }
    template<typename T>
    void load(T& value, std::uint32_t address) const {
        using U = std::make_unsigned_t<T>;
        U v = 0;
        for (unsigned i = 0; i < sizeof(T); ++i) v = U(v | U(at(address + i)) << (8 * i));
        value = T(v);
    }
    template<typename T, std::size_t N>
    void load(std::array<T, N>& values, std::uint32_t address) const {
        for (std::size_t i = 0; i < N; ++i) load(values[i], address + std::uint32_t(i * sizeof(T)));
    }
    template<unsigned Size>
    void load(legion::Record<Size>& record, std::uint32_t address) const {
        for (unsigned i = 0; i < Size; ++i) record.bytes[i] = at(address + i);
    }
};
}

int verify_state_checksum(const char* reference, const char* app) {
    Reference trace(reference);
    legion::GameTables tables(app);
    legion::Random random;
    legion::CampaignMusic music(random);
    auto map = legion::load_mission_map(app, legion::Campaign::good, 1);
    legion::MusicPlayback audio(app, music, map);
    auto mission = std::make_unique<legion::PreparedMission>();
    std::vector<legion::Building> buildings(100);
    std::vector<legion::Unit> units(180);
    legion::ObjectWorld world{tables, map.layers, *mission, random, audio, buildings, units};
    legion::Record<4096> table{};
    for (std::uint32_t id = 0; id < 4; ++id) {
        const Memory m{id};
        auto start = std::make_unique<legion::MissionStart>();
        auto& s = *start;
        auto& rows = s.team_rows;
        auto& reset = s.reset;
        legion::ChecksumGlobals g;
        m.load(s.field_834f88, 0x834f88);
        m.load(s.field_803c40, 0x803c40);
        m.load(s.profile.map_6cdf10, 0x6cdf10);
        m.load(s.profile.difficulty_8046ec, 0x8046ec);
        m.load(g.mission_8574f8, 0x8574f8);
        m.load(mission->terrain, 0x70db34);
        m.load(rows.field_834a00, 0x834a00);
        m.load(rows.field_85e7d0, 0x85e7d0);
        m.load(rows.field_834a80, 0x834a80);
        m.load(s.profile.buildings, 0x70db80);
        m.load(rows.field_716d70, 0x716d70);
        for (unsigned i = 0; i < units.size(); ++i) m.load(units[i], 0x67fe10 + i * 0x6d0);
        for (unsigned i = 0; i < buildings.size(); ++i) m.load(buildings[i], 0x805df0 + i * 0xe0);
        m.load(rows.field_70db60, 0x70db60);
        m.load(rows.field_6dd2a0, 0x6dd2a0);
        m.load(rows.field_719f90, 0x719f90);
        m.load(rows.field_6dd180, 0x6dd180);
        m.load(rows.field_8046d0, 0x8046d0);
        m.load(rows.field_66d8f0, 0x66d8f0);
        m.load(world.deck, 0x4afa58);
        m.load(s.field_75ba20, 0x75ba20);
        m.load(s.profile.field_8046e8, 0x8046e8);
        m.load(rows.field_835260, 0x835260);
        m.load(rows.field_7f7e00, 0x7f7e00);
        m.load(reset.counters_40f5c0[7], 0x9d5aa0);
        m.load(world.field_9d5a20, 0x9d5a20);
        static constexpr std::array<std::uint32_t, 11> after{
            0x9d5ac0, 0x9d5a70, 0x9094c0, 0x909510, 0x92ab00, 0x90a240,
            0x9d62e0, 0x9d49d0, 0x9d6310, 0x90a210, 0x9d6340};
        for (unsigned i = 0; i < after.size(); ++i) m.load(reset.counters_40f5f6[i], after[i]);
        m.load(reset.field_90a264, 0x90a264);
        m.load(world.field_4afad8, 0x4afad8);
        m.load(world.field_4afadc, 0x4afadc);
        m.load(g.field_90aad0, 0x90aad0);
        m.load(g.field_9e2d90, 0x9e2d90);
        m.load(g.field_9dbbd0, 0x9dbbd0);
        m.load(g.field_9e2520, 0x9e2520);
        m.load(g.field_9e2550, 0x9e2550);
        static constexpr std::array<std::int16_t, 4> unit_counts{5, -1, 0, 179};
        static constexpr std::array<std::int16_t, 4> building_counts{3, -1, 0, 99};
        s.field_6e5b38 = std::uint16_t(unit_counts[id]);
        s.field_83a402 = std::uint16_t(building_counts[id]);
        legion::TableCursor main(table);
        main.set_state(0x2a5 + id);

        legion::StateChecksum out{0xdeadbeef, 0xdeadbeef};
        const auto crc = legion::state_checksum(out, s, world, main, g);
        const auto label = "checksum " + std::to_string(id) + " ";
        trace.check(crc, 4, (label + "result").c_str());
        trace.check(out.crc, 4, (label + "CRC").c_str());
        trace.check(out.count, 4, (label + "count").c_str());
    }
    trace.finish();
    std::cout << "Matched 4 state checksums\n";
    return 0;
}
