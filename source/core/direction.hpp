#pragma once
#include <array>
#include <cstdint>
#include <filesystem>

namespace legion {
// 0x429c50 sign-extends each input word for the 0x402300 octant lookup.
class DirectionTable {
public:
    explicit DirectionTable(const std::filesystem::path& app);
    std::uint16_t operator()(std::int16_t x, std::int16_t y) const;
private:
    std::array<std::uint16_t, 528> angles{};
};
}
