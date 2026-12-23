#include "random.hpp"
#include <stdexcept>

std::uint32_t legion::TableCursor::next() {
    if (cursor >= 1024) throw std::runtime_error("Table cursor outside 0x4afc00 at 0x40ca00");
    auto value = values.u32(4 * cursor);
    cursor = (cursor + 1) & 1023;
    return value;
}

// 0x40ca00 and 0x40ca60.
std::uint32_t legion::TableCursor::mask(std::uint32_t bits) {
    return next() & bits;
}

// 0x40ca30 and 0x40ca90 use unsigned DIV.
std::uint32_t legion::TableCursor::remainder(std::uint32_t divisor) {
    if (!divisor) throw std::runtime_error("Zero divisor at 0x40ca41 or 0x40caa5");
    return next() % divisor;
}

std::uint32_t legion::Random::draw() {
    // 0x49c540. The LEA sequence computes 1 + 4*(209*256 - 1).
    state_ = state_ * 214013u + 0x269ec3u;
    return (state_ >> 16) & 0x7fffu;
}
