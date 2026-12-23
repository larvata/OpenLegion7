#pragma once
#include <cstdint>
#include <span>
#include <stdexcept>

namespace legion::bim {
using Bytes = std::span<std::uint8_t>;

inline unsigned word(Bytes data, std::size_t pos) {
    if (pos > data.size() || data.size() - pos < 2)
        throw std::runtime_error("Invalid terrain bank header at 0x408784");
    return data[pos] | unsigned(data[pos + 1]) << 8;
}

inline std::uint32_t dword(Bytes data, std::size_t pos) {
    return word(data, pos) | std::uint32_t(word(data, pos + 2)) << 16;
}

inline void store(Bytes data, std::size_t pos, unsigned value) {
    if (pos >= data.size() || data.size() - pos < 2)
        throw std::runtime_error("BIM descriptor store outside supplied memory at 0x408503");
    data[pos] = static_cast<std::uint8_t>(value);
    data[pos + 1] = static_cast<std::uint8_t>(value >> 8);
}

inline std::uint8_t lookup(Bytes colors, Bytes xfd, unsigned first, unsigned second, bool blend) {
    unsigned index = 0;
    for (unsigned c = 0; c < 3; ++c) {
        unsigned value = colors[3 * first + c];
        if (blend) value = (value + colors[3 * second + c]) / 2;
        index = index * 64 + value;
    }
    if (index >= xfd.size()) throw std::runtime_error("Invalid XFD index in BIM conversion");
    return xfd[index];
}

void reduce(Bytes data, std::int32_t last, Bytes colors, Bytes xfd);
}
