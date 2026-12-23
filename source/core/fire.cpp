#include "fire.hpp"
#include <stdexcept>

namespace legion {
namespace {
// Read-only words in .data; nothing in the executable writes them.
constexpr std::int32_t threshold_4b0cc8 = 30;
constexpr std::int16_t spread_4b0ccc = 10;
constexpr std::int32_t radius_4b0cd0 = 2;
constexpr std::int32_t ember_4b0cd4 = 3;
constexpr std::int32_t seed_4b0cd8 = 50;
constexpr std::uint16_t offset_4b0cdc = 0xffff;
}

void animate_fire(std::span<std::uint8_t> buffer, std::int32_t w, std::int32_t h,
                  TableCursor& effects) {
    auto cell = [&](std::int64_t index) -> std::uint8_t& {
        if (index < 0 || std::uint64_t(index) >= buffer.size())
            throw std::runtime_error("Fire cell outside the buffer");
        return buffer[std::size_t(index)];
    };
    // 0x40cf34: each burning cell feeds a random neighbour in the row above.
    for (std::int32_t x = 0; x < w; ++x) {
        for (std::int32_t y = 0; y < h; ++y) {
            const std::int32_t v = cell(std::int64_t(y) * w + x);
            if (v && v >= threshold_4b0cc8 && x > 0 && w - 1 > x) {
                const auto nx = std::int32_t(effects.mask(3)) + x - 1;
                if (nx < 0 || y - 1 < 0 || nx >= w) continue;
                auto value = v - std::int32_t(effects.remainder(std::uint32_t(threshold_4b0cc8)));
                if (value < 0) value = 0;
                if (value > 255) value = 255;
                cell(std::int64_t(y - 1) * w + nx) = std::uint8_t(value);
            } else if (y - 1 >= 0) {
                cell(std::int64_t(y - 1) * w + x) = 0;
            }
        }
    }
    // 0x40d03d reseeds the bottom row with 16-bit arithmetic.
    if (w > 0) {
        const auto bottom = std::int64_t(h - 1) * w;
        for (std::int32_t x = 0; x < w; ++x) {
            auto& c = cell(bottom + x);
            std::uint16_t v = c;
            if (std::int32_t(v) >= seed_4b0cd8) {
                const auto r = effects.remainder(std::uint32_t(2 * std::int32_t(spread_4b0ccc) + 1));
                v = std::uint16_t(v + std::uint16_t(offset_4b0cdc - std::uint16_t(spread_4b0ccc) + r));
            } else if (v > 10) {
                v = std::uint16_t(v + effects.remainder(std::uint32_t(ember_4b0cd4)));
            }
            if (v > 0xff) v = 0xff;
            c = std::uint8_t(v);
        }
    }
    // 0x40d0fc clears w/8 - 1 random pairs of bottom cells.
    const auto n = w / 8;
    if (n > 1) {
        const auto bottom = std::int64_t(h - 1) * w;
        for (std::int32_t i = 0; i < n - 1; ++i) {
            const auto r = std::int64_t(effects.remainder(std::uint32_t(n)) & 0xffff);
            cell(bottom + r) = 0;
            cell(std::int64_t(h) * w - r - 1) = 0;
        }
    }
    // 0x40d15d smooths the bottom row in place, left to right.
    const auto k = radius_4b0cd0;
    if (w - k > k) {
        const auto bottom = std::int64_t(h - 1) * w;
        for (std::int32_t x = k; x < w - k; ++x) {
            std::uint16_t sum = 0;
            for (std::int32_t j = -k; j <= k; ++j) sum = std::uint16_t(sum + cell(bottom + x + j));
            cell(bottom + x) = std::uint8_t(std::int32_t(sum) / (2 * k + 1));
        }
    }
}
}
