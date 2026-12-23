#include "objects.hpp"
#include "panels.hpp"
#include <stdexcept>

namespace legion {
// The append at 0x418fd3 and 0x42bedb: an entry of type and 0x26 bytes
// at the ring head 0x66ccf0 unless the ring is two short of full.
void push_command(MissionCommands& c, const Record<0x26>& order, std::uint8_t type, const char* where) {
    const auto head = std::int32_t(std::int16_t(c.field_66ccf0));
    if (((head + 2) & 0x3f) == std::int32_t(std::int16_t(c.field_834f94))) return;
    if (head < 0 || head >= 64) throw std::runtime_error(where);
    auto* entry = c.field_671a20.bytes.data() + 42 * head;
    entry[0] = type;
    for (unsigned i = 0; i < 0x26; ++i) entry[2 + i] = order.bytes[i];
    c.field_66ccf0 = std::uint16_t((c.field_66ccf0 + 1) & 0x3f);
    ++c.field_4af798;
    ++c.field_4af79c;
    c.field_668910 = type;
}

// 0x4010d0. The inner 48 dword writes are 32 bytes apart.
void MissionCommands::reset_history() {
    field_a55c00.bytes.fill(0);
    field_a549f0.bytes.fill(0);
    for (unsigned turn = 0; turn < 128; ++turn) {
        for (unsigned slot = 0; slot < 8; ++slot)
            field_a539f0.set32(32 * turn + 4 * slot, 0xffffffff);
        for (unsigned slot = 0; slot < 8; ++slot)
            field_a54c00.set32(32 * turn + 4 * slot, 0);
        for (unsigned slot = 0; slot < 8; ++slot)
            for (unsigned i = 0; i < 48; ++i)
                field_a239f0.set32(0x600 * turn + 4 * slot + 32 * i, 0);
    }
    field_a239dc = 0xffffffff;
    field_a239d4 = 0xffffffff;
    field_a239d8 = 0;
    field_a54bf0 = 0;
    field_a56000 = 0;
    field_a55e00.bytes.fill(0);
    field_a56010.bytes.fill(0);
    field_4aea58 = 0;
}

// 0x401930. Up to six queued entries (three with several players) move
// from the ring 0x671a20 (tail 0x834f94) to this turn's message queue
// 0x79fdf0 and to 0x92ab60. Each entry takes the turn in its byte 1.
void MissionCommands::send_packets(std::uint16_t mode, std::uint16_t local, std::int16_t players) {
    field_a54bf0 = 0;
    field_a56000 = 0;
    const auto turn = std::int32_t(std::int16_t(field_67fd94));
    if (turn < 0 || turn >= 128) throw std::runtime_error("Turn outside the modelled tables at 0x40194d");
    if (mode == 1) field_a549f0.set32(unsigned(turn) * 4, field_90a26c);
    const std::int32_t limit = players == 1 ? 6 : 3;
    std::int32_t count = 0;
    field_9e2db0.set32(unsigned(turn) * 4, 0);
    auto& packet = field_9e6400;
    for (std::int32_t n = 0; n < limit && field_834f94 != field_66ccf0; ++n) {
        const auto tail = std::int32_t(std::int16_t(field_834f94));
        if (tail < 0 || tail >= 64) throw std::runtime_error("Queue tail outside 0x671a20 at 0x4019b6");
        auto* entry = field_671a20.bytes.data() + 42 * tail;
        packet.bytes[0] = 0x51;
        packet.bytes[2] = std::uint8_t(turn);
        packet.bytes[3] = std::uint8_t(count);
        entry[1] = std::uint8_t(turn);
        const auto type = entry[0];
        packet.bytes[1] = type;
        if (type)
            for (unsigned k = 0; k < 0x26; ++k) packet.bytes[4 + k] = entry[2 + k];
        if (players > 1) throw std::runtime_error("Unported packet send 0x40c170 at 0x401a3c");
        ++count;
        --field_4af798;
        const auto row = std::int32_t(std::int16_t(local)) + 8 * (48 * turn + count);
        if (row < 8 || unsigned(row) * 4 - 0x20 + 4 > field_a239f0.bytes.size())
            throw std::runtime_error("Frame row outside 0xa239f0 at 0x401acf");
        field_a239f0.set32(unsigned(row) * 4 - 0x20, 1); // 0xa239d0 + 4 * row
        const auto head = std::int32_t(std::int16_t(field_66d910.u16(unsigned(turn) * 2)));
        const auto slot = 64 * turn + head;
        if (head < 0 || head >= 64) throw std::runtime_error("Message slot outside 0x79fdf0 at 0x401afd");
        auto* message = field_79fdf0.bytes.data() + 44 * slot;
        message[0] = entry[0];
        message[1] = std::uint8_t(local);
        message[2] = std::uint8_t(count - 1);
        message[3] = std::uint8_t((count - 1) >> 8);
        for (unsigned k = 0; k < 0x26; ++k) message[4 + k] = entry[2 + k];
        field_66d910.set16(unsigned(turn) * 2, std::uint16_t((head + 1) & 0x3f));
        const auto sent = std::int32_t(field_9e2db0.u32(unsigned(turn) * 4));
        const auto copy = sent + 8 * turn;
        if (sent < 0 || copy + 1 >= 128 * 8) throw std::runtime_error("Sent copy outside 0x92ab60 at 0x401b84");
        auto* kept = field_92ab60.bytes.data() + 44 * copy;
        kept[0] = entry[0];
        kept[1] = std::uint8_t(local);
        kept[2] = std::uint8_t(count - 1);
        kept[3] = std::uint8_t((count - 1) >> 8);
        for (unsigned k = 0; k < 0x26; ++k) kept[4 + k] = entry[2 + k];
        field_9e2db0.set32(unsigned(turn) * 4, std::uint32_t(sent + 1));
        field_834f94 = std::uint16_t((field_834f94 + 1) & 0x3f);
        field_92ab60.bytes[44 * (copy + 1)] = 0;
    }
    packet.bytes[2] = std::uint8_t(turn);
    packet.bytes[3] = std::uint8_t(field_90a26c);
    packet.bytes[0] = 0x51;
    packet.bytes[1] = 0x7f;
    if (mode == 1) packet.bytes[3] = field_a549f0.bytes[unsigned(turn) * 4];
    packet.bytes[4] = 0;
    packet.bytes[5] = 0;
    packet.bytes[6] = std::uint8_t(count);
    packet.set32(7, field_a55e00.u32(unsigned(turn) * 4));
    if (players > 1) throw std::runtime_error("Unported packet send 0x40c170 at 0x401c91");
    const unsigned index = 4 * unsigned(std::int16_t(local) + 8 * turn);
    field_a539f0.set32(index, std::uint32_t(count));
    field_a54c00.set32(index, 1);
    field_a56000 = 0;
}

void MissionStart::initialize_commands(MissionGraphics& graphics) {
    if (static_cast<std::int16_t>(field_803c40) > 1)
        throw std::runtime_error("Unported 0x40c320 at 0x4166ea");
    auto& c = commands;
    c.field_66ccf0 = 0;
    c.field_834f94 = 0;
    c.field_4af798 = 0;
    c.field_4af79c = 0;
    for (unsigned i = 0; i < 128; ++i) {
        c.field_66d910.set16(2 * i, 0);
        c.field_9d63b0.set32(4 * i, 0);
        if (i < 6) c.field_9d63b0.set32(4 * i, 999);
        for (unsigned j = 0; j < 8; ++j) c.field_9d49f0.set32(32 * i + 4 * j, 0);
    }
    c.field_668910 = 0;
    for (unsigned i = 0; i < 64; ++i) c.field_671a20.bytes[42 * i] = 0;
    for (unsigned i = 0; i < 64; ++i)
        for (unsigned j = 0; j < 128; ++j) c.field_79fdf0.bytes[44 * (64 * j + i)] = 0;
    c.field_83a3f6 = 0;
    c.field_67fd94 = 0;
    c.field_9e2540 = 0;
    c.reset_history();
    c.field_90a26c = 20;
    field_668ccc = 1;
    c.send_packets(field_4aee00, field_668ccc, std::int16_t(field_803c40));
    // 0x4949d0 and 0x4949e0 return immediately.
    graphics.palette.append_log("SetupMission()");
}
}
