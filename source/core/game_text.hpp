#pragma once
#include "record.hpp"
#include <array>
#include <span>
#include <string_view>
#include <cstdint>
#include <filesystem>
#include <string>

namespace legion {
struct GameText {
    std::array<std::array<char, 80>, 1024> rows{};
    void reload(const std::filesystem::path& app, std::uint32_t language);
    std::string mission_heading(std::int16_t mission) const;
};

GameText load_game_text(const std::filesystem::path& app, std::uint32_t language = 0);
std::string_view mission_filename(std::uint32_t language);
std::string mission_path(std::string directory, std::uint32_t language);

// Each menu slot starts at 0x592bb0 + 960 * index.
struct MenuControls {
    std::array<Record<960>, 50> rows{};
    std::array<std::uint32_t, 50> field_5926d0{};
    std::uint32_t field_59e734{}, field_5926b0{}, field_4c5894{};
    std::uint16_t field_4c4e78{}, field_59ef44{};
    void reset(std::uint32_t& cursor_ticks);
    void mark(std::int16_t id);
    bool change_language(const std::filesystem::path& app, std::span<const std::uint16_t, 256> keys,
                         std::uint32_t& language, GameText& text);
};
}
