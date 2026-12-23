#pragma once
#include "objects.hpp"
#include "random.hpp"
#include <span>

namespace legion {
// 0x4b6530 and 0x4b6534, the running CRC and the number of bytes hashed.
struct StateChecksum {
    std::uint32_t crc{}, count{};
    void add(std::span<const std::uint8_t> bytes); // 0x446400
};

// Inputs to 0x435fb0 that the port keeps outside MissionStart and ObjectWorld.
struct ChecksumGlobals {
    std::uint16_t mission_8574f8{}; // mission number passed to 0x402ae0
    std::array<std::uint32_t, 8> field_90aad0{}, field_9e2d90{}, field_9dbbd0{};
    std::array<std::uint32_t, 8> field_9e2520{}, field_9e2550{};
};

// 0x435fb0, reflected CRC-32 of the synchronized game state.
std::uint32_t state_checksum(StateChecksum& out, const MissionStart& s, const ObjectWorld& world,
                             const TableCursor& main, const ChecksumGlobals& globals);
}
