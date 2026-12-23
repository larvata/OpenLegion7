#pragma once
#include "fog.hpp"
#include <array>
#include <cstdint>
#include <span>
#include <optional>

namespace legion {
struct FrameHeader {
    std::uint32_t status{}, count{};
};

struct MissionLoop {
    std::uint32_t baseline{}, elapsed{};
    // S-16 at the next call to 0x416fe0, read as EBP-4 at 0x417d05
    // when the previous scan code was -5 and no deal wrote a cursor.
    std::optional<std::int32_t> step_stack;
    std::int32_t window_ac2930{};
    std::uint16_t running{};
    std::array<FrameHeader, 3> frames{};
    unsigned current{}, display{1}, next{2};
    std::uint32_t queued{}, submitted{}, surface{}, field_4b570c{};
    FogScroll fog; // 0xa57558-0xa57568
    std::array<std::uint8_t, 256> text{};
    std::array<std::array<std::uint8_t, 1024>, 64> history{};
    std::uint16_t history_index{};       // 0x507474
    // The call trace at 0x4e7358: routines push their name on entry and
    // pop it by decrementing 0x507488 on exit.
    std::array<std::array<std::uint8_t, 1024>, 64> calls{};
    std::uint16_t calls_index{};         // 0x507488
    std::uint16_t options_request{};     // 0x71b3e2
    std::uint16_t field_716632{};
    std::int16_t players{};              // 0x803c40, compared signed
    std::uint32_t pause{};               // 0x66d3a0
    std::uint32_t field_4af818{};

    void initialize_frames();
    // 0x49d4c0 (CRT strncpy) of 256 bytes into the next 1024-byte slot.
    void record(std::span<const std::uint8_t> text);
    void enter(std::span<const std::uint8_t> text);
    void leave() { calls_index = (calls_index - 1) & 63; }
};

struct MissionEvents {
    virtual ~MissionEvents() = default;
    virtual std::uint32_t ticks() = 0;
    virtual std::uint32_t frame_ticks() { return ticks(); }
    virtual void poll() = 0;
    virtual void submit();
    virtual void open_options();
    virtual void step(std::uint32_t mode);
    // Called where 0x41d1bf enters 0x41c860. Does nothing in the game.
    virtual void before_check_keys() {}
};

// 0x41c860. The single-player menu resets the baseline on return.
void check_keys(MissionLoop&, MissionEvents&);

// Execute one iteration from 0x41d0a7. The fog bank is the block at 0x763370
// and the image the one at 0xa57560. Return whether the loop should repeat.
bool advance_mission(MissionLoop&, MissionEvents&, bim::Bytes fog_bank, const FogImage& fog_image);
}
