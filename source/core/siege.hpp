#pragma once
#include "wave_output.hpp"

namespace legion {
struct SiegeSettings {
    AudioOptions audio;
    std::uint16_t speed{1}, detail{3}, brightness{64};
    std::uint32_t depth{}, resolution{};
    std::string name{"NuLl"};
    using Write = std::function<void(std::string_view key, std::string_view value)>;
    void write_options(const Write&, std::int16_t players = 1) const;
};
SiegeSettings read_settings(const std::filesystem::path& app);
void write_settings(const std::filesystem::path& app, const SiegeSettings& settings);
}
