#pragma once
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <stdexcept>

namespace legion {
// 0x429cd0 with word arguments.
inline std::int16_t distance(std::int16_t x0, std::int16_t y0, std::int16_t x1, std::int16_t y1) {
    int dx = std::abs(x1 - x0), dy = std::abs(y1 - y0);
    return std::int16_t(std::max(dx, dy) + (std::min(dx, dy) >> 2));
}

// 0x4463d0. SHRD and SAR form the signed 64-bit dividend before IDIV.
inline std::int32_t fixed_divide(std::int32_t numerator, std::int32_t denominator) {
    if (!denominator) throw std::runtime_error("Division by zero at 0x4463e6");
    auto result = (std::int64_t{numerator} * 65536) / denominator;
    if (result != std::int32_t(result)) throw std::runtime_error("Division overflow at 0x4463e6");
    return std::int32_t(result);
}
}
