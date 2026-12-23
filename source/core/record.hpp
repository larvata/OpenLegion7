#pragma once
#include <array>
#include <cstdint>

namespace legion {
// The original also accesses adjacent shorts as a dword. Keep the byte
// order explicit for overlapping reads, table copies and save files.
template<unsigned Size>
struct Record {
    std::array<std::uint8_t, Size> bytes{};

    std::uint16_t u16(unsigned offset) const {
        return bytes.at(offset) | bytes.at(offset + 1) << 8;
    }
    std::int16_t i16(unsigned offset) const { return std::int16_t(u16(offset)); }
    std::uint32_t u32(unsigned offset) const {
        return u16(offset) | std::uint32_t(u16(offset + 2)) << 16;
    }
    std::int32_t i32(unsigned offset) const { return std::int32_t(u32(offset)); }
    void set16(unsigned offset, std::uint16_t value) {
        bytes.at(offset) = std::uint8_t(value);
        bytes.at(offset + 1) = std::uint8_t(value >> 8);
    }
    void set32(unsigned offset, std::uint32_t value) {
        set16(offset, std::uint16_t(value));
        set16(offset + 2, std::uint16_t(value >> 16));
    }
};
}
