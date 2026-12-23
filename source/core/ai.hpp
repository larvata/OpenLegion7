#pragma once
#include "objects.hpp"
#include <functional>

namespace legion {
struct Placement {
    std::uint32_t caller;
    std::uint16_t type, team, x, y;
};

// Dispatch synchronously so the duplicate scan sees earlier buildings.
unsigned read_campaign_ai(const std::filesystem::path& app, const GameTables& tables,
                          MissionStart& state, std::span<const Building> buildings,
                          const SetupOptions& options, const std::function<void(Placement)>& create);
}
