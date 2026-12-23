#pragma once
#include "mission_runtime.hpp"
#include "reference.hpp"

namespace {
struct Clock final : legion::MissionHost {
    std::uint32_t now{}, polls{}, flips{};
    std::uint32_t ticks() override { return now; }
    std::uint32_t frame_ticks() override { return now += 50; }
    std::uint32_t startup_tick{0x12345678}, startup_epoch{0x347a1dca};
    std::uint32_t tick_count() override { return startup_tick; }
    std::uint32_t epoch() override { return startup_epoch; }
    void sleep(std::uint32_t ms) override { now += ms; }
    void poll() override { ++polls; }
    legion::LoadingDisplay::Point point{320, 240};
    legion::LoadingDisplay::Point cursor() override { return point; }
    std::function<void(const legion::Frame&)> observe;
    void present(const legion::Frame& frame) override {
        ++flips;
        if (observe) observe(frame);
    }
    legion::Record<16> local_time() override {
        legion::Record<16> time;
        unsigned i = 0;
        for (auto n : {1997, 10, 3, 1, 12, 34, 56, 789}) {
            time.set16(i, n);
            i += 2;
        }
        return time;
    }
};

// ORDERS_LOOP in live_loop.s writes these fields before the next iteration.
inline void install_order_input(legion::MissionStart& s, const legion::Record<12>& event) {
    s.input.raw_x = event.i16(0);
    s.input.raw_y = event.i16(2);
    s.input.raw_left = event.u16(4);
    s.input.raw_right = event.u16(6);
    s.input.keys_71b3e0.fill(0);
    for (auto key : {event.u16(8), event.u16(10)})
        if (key) s.input.keys_71b3e0.at(key) = 1;
}

inline void check_game_text(Reference& trace, const legion::GameText& text) {
    unsigned i = 0;
    for (const auto& row : text.rows)
        trace.bytes({reinterpret_cast<const std::uint8_t*>(row.data()), row.size()},
                    "game text row " + std::to_string(i++));
}

inline void check_allocations(Reference& trace, const legion::GraphicMemory& memory,
                              std::uint16_t mode = 0) {
    trace.check(!memory.arena.empty(), 2, "arena enabled");
    trace.check(mode, 2, "allocation mode");
    trace.check(0, 4, "arena address");
    trace.check(memory.used, 4, "arena cursor");
    trace.check(memory.arena.size(), 4, "arena capacity");
    trace.check(memory.total, 4, "graphic bytes");
    trace.check(memory.guest_base + memory.independent_used, 4, "GlobalAlloc cursor");
    const auto& blocks = memory.blocks;
    trace.check(std::count_if(blocks.begin(), blocks.end(), [](const auto& block) {
        return !block.separate.empty();
    }), 4, "outstanding allocations");
    trace.check(blocks.size(), 2, "allocation count");
    for (const auto& block : blocks) trace.check(block.in_arena, 2, "allocation origin");
    for (unsigned i = 0; i < blocks.size(); ++i)
        trace.check(memory.address(i), 4, "allocation address " + std::to_string(i));
    for (const auto& entry : blocks) trace.check(entry.size, 4, "allocation size");
}

inline std::vector<std::uint32_t> check_graphics(Reference& trace, const legion::GraphicMemory& memory) {
    std::vector<std::uint32_t> addresses;
    trace.check(memory.blocks.size(), 2, "allocation count");
    for (unsigned i = 0; i < memory.blocks.size(); ++i) {
        const auto address = memory.address(i);
        trace.check(address, 4, "allocation address " + std::to_string(i));
        addresses.push_back(address);
    }
    return addresses;
}

inline void check_buildings(Reference& trace, const legion::MissionRuntime& game, const std::string& tag,
                            std::span<const std::uint32_t> pointers = {}) {
    const auto& gfx = game.graphics;
    // The two image slots are actual PE pointers after a callback.
    for (unsigned i = 0; i < game.buildings.size(); ++i) {
        auto b = game.buildings[i];
        for (unsigned offset : {0x3cu, 0x40u}) {
            auto bank = b.u32(offset);
            if (!bank || bank >= gfx.memory.blocks.size()) continue;
            if (!pointers.empty() && bank >= pointers.size())
                throw std::runtime_error(tag + "invalid building bank index");
            // Slot loads can already have active sprites at InitGame.
            // The PE emits its pointer table after these initial rows.
            b.set32(offset, pointers.empty() ?
                    gfx.memory.mission_address(bank, "Unknown initial building bank at 0x451650") :
                    pointers[bank]);
        }
        trace.bytes(b.bytes, tag + "building " + std::to_string(i));
    }
}

inline void check_pixels(Reference& trace, const legion::Frame& frame, const std::string& tag) {
    legion::Record<1280> row;
    for (unsigned y = 0; y < 480; ++y) {
        trace.read(row.bytes);
        for (unsigned x = 0; x < 640; ++x) {
            const auto expected = row.u16(x * 2), actual = frame[y * 640 + x];
            if (expected != actual)
                throw std::runtime_error(tag + " pixel (" + std::to_string(x) + "," + std::to_string(y)
                                         + ") expected " + std::to_string(expected) + " got " + std::to_string(actual));
        }
    }
}
}

