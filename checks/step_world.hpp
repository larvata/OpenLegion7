#pragma once
#include "mission_step.hpp"
#include "music_playback.hpp"
#include <memory>

namespace check {
struct World {
    // The probe never runs the rule loader, so keep the executable's tables.
    legion::GameTables tables;
    legion::Random random;
    legion::CampaignMusic music{random};
    legion::MissionMap map;
    legion::MusicPlayback audio;
    std::unique_ptr<legion::PreparedMission> mission = std::make_unique<legion::PreparedMission>();
    std::array<legion::Building, 800> buildings{};
    std::array<legion::Unit, 180> units{};
    legion::ObjectWorld objects{tables, map.layers, *mission, random, audio, buildings, units};
    legion::TableRandom cursors{tables.random_table};
    legion::FontTables fonts;

    explicit World(const char* app)
        : tables(app, legion::GameTables::Rules::defer), map(legion::load_mission_map(app, legion::Campaign::good, 1)),
          audio(app, music, map), fonts(legion::FontTables::load(app)) {}
};
}
