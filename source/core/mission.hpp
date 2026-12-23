#pragma once
#include "map_start.hpp"
#include "networks.hpp"
#include "random.hpp"
#include <memory>

namespace legion {
enum class Campaign { good, bad };

using Briefing = std::array<std::array<char, 60>, 8>;

struct TilePattern {
    std::int16_t width;
    std::int16_t height;
    std::array<std::int16_t, 36> tiles;
};

struct MissionMap {
    std::int16_t mission_number;
    std::int16_t number;
    std::int16_t difficulty;
    MapLayers layers;
    std::int16_t terrain;
    std::array<std::uint32_t, 3> ruin;
    Briefing briefing;
    std::array<TilePattern, 6> patterns;
};

struct CampaignState {
    Random random;
    std::uint32_t cycle = 0; // 0x4adb34
    std::uint32_t language{}; // 0x4b9608
    std::unique_ptr<NetworkTables> networks; // 0x477c00, survives mission changes
};

struct MapObjects {
    std::uint16_t count;
    std::array<std::int16_t, 100> x, y, width, height, tile;
    std::uint32_t indoor_count;
    std::array<std::int32_t, 100> indoor_x, indoor_y, indoor_frame;
};

struct PreparedMission {
    void prepare_coordinates(); // 0x46e1f0, called with 128 by 128
    MapGrids grids;
    std::int16_t terrain;
    std::uint16_t variant;
    std::array<std::uint32_t, 16384> forward;
    std::array<std::uint32_t, 16384> inverse;
    std::array<std::uint32_t, 3> ruin;
    Briefing briefing;
    MapObjects objects{}; // Inactive slots persist across mission loads.
};

std::int16_t campaign_map(const std::filesystem::path&, Campaign, std::int16_t mission);
MissionMap load_mission_map(const std::filesystem::path& app, Campaign campaign,
                            std::int16_t mission, std::uint32_t language = 0);
void prepare_mission(MissionMap& mission, CampaignState& state, PreparedMission& output);
}
