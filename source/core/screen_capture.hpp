#pragma once
#include <array>
#include <cstdint>

namespace legion {
struct StepContext;

struct ScreenCapture {
    std::uint16_t number{}; // signed in sprintf, incremented as a word at 0x4b5660
    // Explicit inputs for reads outside the image. The isolated QEMU surface
    // has a zero next row. 0x49fb50 takes the first free _iob after stderr.
    std::array<std::uint16_t, 640> following{};
    std::uint32_t stream = 0x4d9888 + 3 * 32;

    void keys(StepContext&); // 0x41bedf..0x41c210
};
}
