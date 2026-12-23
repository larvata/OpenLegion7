#include "fog.hpp"
#include <algorithm>

namespace legion {
// 0x495ae0 repeats the first tile on the right and bottom edges.
void build_fog(bim::Bytes data, FogImage& image) {
    for (unsigned y = 0; y < 5; ++y) {
        for (unsigned x = 0; x < 5; ++x) {
            const unsigned index = (y & 3) * 10 + (x & 3);
            const std::size_t offset = bim::dword(data, index * 4);
            if (offset > data.size() || data.size() - offset < 1028)
                throw std::runtime_error("Short fog tile at 0x495b4c");
            for (unsigned row = 0; row < 32; ++row)
                std::copy_n(data.begin() + offset + 4 + row * 32, 32,
                            image.bytes.begin() + (y * 32 + row) * 160 + x * 32);
        }
    }
}

// 0x495bb0. Each view wraps by tile, using the repeated edges for
// sub-tile offsets. The second view advances vertically across a row.
void FogScroll::animate(bim::Bytes bank, const FogImage& image) {
    x = (x + 0x4000) & 0x7fffff;
    y &= 0x7fffff;
    transposed_x = (transposed_x + 0x6000) & 0x7fffff;
    transposed_y &= 0x7fffff;
    std::size_t dest = bim::dword(bank, 0);
    if (dest > bank.size() || bank.size() - dest < 16 * 1028)
        throw std::runtime_error("Short fog destination at 0x495d22");
    auto origin = [](unsigned phase, unsigned tile) {
        return ((phase >> 16) + tile * 32) & 127;
    };
    for (unsigned row = 0; row < 4; ++row) {
        for (unsigned col = 0; col < 4; ++col) {
            dest += 4;
            const unsigned first = origin(y, row) * 160 + origin(x, col);
            const unsigned second = origin(transposed_y, col) * 160 + origin(transposed_x, row);
            for (unsigned v = 0; v < 32; ++v) {
                for (unsigned u = 0; u < 32; ++u) {
                    const auto a = image.bytes[first + v * 160 + u];
                    const auto b = image.bytes[second + u * 160 + v];
                    bank[dest++] = (a + b) >> 1;
                }
            }
        }
    }
}
}
