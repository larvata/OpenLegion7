#pragma once
#include "bim.hpp"
#include "record.hpp"

namespace legion {
using FogImage = Record<160 * 160>;
void build_fog(bim::Bytes data, FogImage& image);

struct FogScroll {
    std::uint32_t x{}, y{}, transposed_x{}, transposed_y{};
    void animate(bim::Bytes bank, const FogImage& image);
};
}
