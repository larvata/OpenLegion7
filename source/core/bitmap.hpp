#pragma once
#include "sprite.hpp"
#include <functional>
#include <optional>
#include <string>

namespace legion {
// 0x497270 draws the opening screen or one of five credit screens.
struct BitmapDisplay {
    enum class Screen { opening, credits1, credits2, credits3, credits4, credits5 };
    using Open = std::function<std::optional<std::vector<std::uint8_t>>(std::string_view)>;
    std::array<std::uint8_t, 54> header{}; // 0x5509a0
    std::array<std::uint8_t, 64> retry{};  // start of 0x5509d8
    std::uint32_t consumed{};

    int draw(Frame&, Screen, char drive, const Open&);
    int draw(Frame&, Screen, const std::filesystem::path& app);
};
}
