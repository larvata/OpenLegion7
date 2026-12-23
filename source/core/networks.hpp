#pragma once
#include "record.hpp"
#include <filesystem>
#include <vector>

namespace legion {
struct Network {
    std::int32_t field_550c90{}, field_550dc0{}, field_550e40{};
    std::int32_t field_550d90{}, field_550d60{}, hidden{}, field_5921b0{};
    std::array<std::int32_t, 4> sizes{};
    std::array<unsigned, 3> weight_start{};
    std::array<unsigned, 4> node_start{};
    std::vector<std::int32_t> weights, nodes;
};

struct NetworkTables {
    explicit NetworkTables(const std::filesystem::path& app);
    std::array<Network, 2> networks;
    Record<0x40000> exptab;
    unsigned current{};
};
}
