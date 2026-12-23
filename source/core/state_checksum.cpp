#include "state_checksum.hpp"
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace legion {
namespace {
// The executable's table at 0x4af018 equals the reflected CRC-32 table.
constexpr std::array<std::uint32_t, 256> crc_table = [] {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t i = 0; i < 256; ++i) {
        auto c = i;
        for (int bit = 0; bit < 8; ++bit) c = c & 1 ? c >> 1 ^ 0xedb88320u : c >> 1;
        table[i] = c;
    }
    return table;
}();

std::uint32_t update(std::uint32_t crc, std::span<const std::uint8_t> bytes) {
    for (const auto byte : bytes) crc = crc_table[(crc ^ byte) & 0xff] ^ crc >> 8;
    return crc;
}

// Little-endian bytes of an integer or an array of integers.
template<typename T>
std::vector<std::uint8_t> bytes_of(const T& value) {
    std::vector<std::uint8_t> out;
    auto put = [&](auto v) {
        using U = std::make_unsigned_t<decltype(v)>;
        for (unsigned i = 0; i < sizeof v; ++i) out.push_back(std::uint8_t(U(v) >> (8 * i)));
    };
    if constexpr (std::is_integral_v<T>) put(value);
    else for (const auto v : value) put(v);
    return out;
}

template<typename T>
std::vector<std::uint8_t> first_bytes(const T& value, std::size_t size) {
    auto out = bytes_of(value);
    if (out.size() < size) throw std::runtime_error("Checksum region shorter than the original");
    out.resize(size);
    return out;
}

template<unsigned Size>
std::span<const std::uint8_t> field(const Record<Size>& record, unsigned offset, unsigned size) {
    if (offset + size > Size) throw std::runtime_error("Checksum field outside its record");
    return {record.bytes.data() + offset, size};
}
}

void StateChecksum::add(std::span<const std::uint8_t> bytes) {
    count += std::uint32_t(bytes.size());
    crc = update(crc, bytes);
}

std::uint32_t state_checksum(StateChecksum& out, const MissionStart& s, const ObjectWorld& world,
                             const TableCursor& main, const ChecksumGlobals& g) {
    const auto& rows = s.team_rows;
    const auto& reset = s.reset;
    // 0x435fb0..0x4361e3 hashes inline and then sets the count to 0x5f0.
    std::uint32_t crc = 0xffffffff;
    for (const auto& region : {
             bytes_of(s.field_834f88), bytes_of(s.field_803c40), bytes_of(s.profile.map_6cdf10),
             bytes_of(s.profile.difficulty_8046ec), bytes_of(g.mission_8574f8),
             bytes_of(world.mission.terrain) /* 0x70db34 */, bytes_of(s.field_83a402), bytes_of(s.field_6e5b38),
             bytes_of(rows.field_834a00), bytes_of(rows.field_85e7d0), bytes_of(rows.field_834a80),
             bytes_of(s.profile.buildings), bytes_of(rows.field_716d70)})
        crc = update(crc, region);
    out.crc = crc;
    out.count = 0x5f0;

    // 0x4361f1: units 0 through the signed count, inclusive.
    const auto units = std::int32_t(std::int16_t(s.field_6e5b38));
    for (std::int32_t i = 0; i <= units; ++i) {
        if (unsigned(i) >= world.units.size()) throw std::runtime_error("Short unit table at 0x43620d");
        const auto& u = world.units[unsigned(i)];
        static constexpr std::array<std::array<unsigned, 2>, 24> fields{{
            {0x00, 2}, {0x0c, 2}, {0x18, 4}, {0x1c, 4}, {0x2c, 4}, {0x30, 4}, {0x02, 2}, {0x10, 4},
            {0x14, 2}, {0x92, 2}, {0x98, 2}, {0x96, 2}, {0x40, 2}, {0x42, 2}, {0x48, 2}, {0x46, 2},
            {0x62, 2}, {0x64, 2}, {0xa0, 2}, {0xa2, 2}, {0x688, 4}, {0x652, 2}, {0x6cc, 2}, {0x670, 2},
        }};
        for (const auto& [offset, size] : fields) out.add(field(u, offset, size));
    }

    // 0x4365e4: buildings 0 through the signed count, inclusive.
    const auto buildings = std::int32_t(std::int16_t(s.field_83a402));
    for (std::int32_t i = 0; i <= buildings; ++i) {
        if (unsigned(i) >= world.buildings.size())
            throw std::runtime_error("Short building table at 0x4365f8");
        const auto& b = world.buildings[unsigned(i)];
        for (const auto offset : {0x00u, 0x08u, 0x04u, 0x54u, 0x68u, 0x58u, 0x18u, 0x1cu})
            out.add(field(b, offset, 4));
    }

    // 0x436688..0x43685c
    for (const auto& region : {
             bytes_of(main.state()), bytes_of(rows.field_70db60), bytes_of(rows.field_6dd2a0),
             bytes_of(rows.field_719f90), bytes_of(rows.field_6dd180), bytes_of(rows.field_8046d0),
             bytes_of(rows.field_66d8f0), bytes_of(world.deck.bytes), bytes_of(s.field_75ba20),
             bytes_of(s.profile.field_8046e8), bytes_of(rows.field_835260), bytes_of(rows.field_7f7e00),
             bytes_of(reset.counters_40f5c0[7]),                    // 0x9d5aa0
             first_bytes(world.field_9d5a20, 0x20),
             bytes_of(reset.counters_40f5f6[0]),                    // 0x9d5ac0
             bytes_of(reset.counters_40f5f6[1]),                    // 0x9d5a70
             bytes_of(reset.counters_40f5f6[2]),                    // 0x9094c0
             bytes_of(reset.counters_40f5f6[3]),                    // 0x909510
             bytes_of(reset.counters_40f5f6[4]),                    // 0x92ab00
             bytes_of(reset.counters_40f5f6[5]),                    // 0x90a240
             bytes_of(reset.counters_40f5f6[6]),                    // 0x9d62e0
             bytes_of(reset.counters_40f5f6[7]),                    // 0x9d49d0
             bytes_of(reset.field_90a264), bytes_of(world.field_4afad8), bytes_of(world.field_4afadc),
             bytes_of(reset.counters_40f5f6[10]),                   // 0x9d6340
             bytes_of(g.field_90aad0), bytes_of(g.field_9e2d90), bytes_of(g.field_9dbbd0),
             bytes_of(g.field_9e2520), bytes_of(g.field_9e2550)})
        out.add(region);
    return out.crc;
}
}
