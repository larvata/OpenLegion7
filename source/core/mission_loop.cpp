#include "mission_loop.hpp"
#include <stdexcept>
#include <utility>

namespace legion {
void MissionEvents::step(std::uint32_t) {
    throw std::runtime_error("Unported mission step at 0x416fe0");
}

void MissionEvents::open_options() {
    throw std::runtime_error("Missing mission menu at 0x41c8ef");
}

void MissionEvents::submit() {
    throw std::runtime_error("Unported DirectDraw lock at 0x492c7f");
}

void MissionLoop::record(std::span<const std::uint8_t> source) {
    auto& slot = history[history_index & 63];
    bool padding = false;
    for (unsigned i = 0; i < 256; ++i) {
        if (i >= source.size() || !source[i]) padding = true;
        slot[i] = padding ? 0 : source[i];
    }
    history_index = (history_index + 1) & 63;
}

// The pushes (0x40ccf0 and ten more) address 0x4e7358 + (int16 index << 10)
// without masking; the history ring 0x4f7358 follows the 64 call slots.
void MissionLoop::enter(std::span<const std::uint8_t> source) {
    const auto index = std::int32_t(std::int16_t(calls_index));
    if (index < 0 || index >= 128) throw std::runtime_error("Call trace push outside 0x4e7358..0x507358");
    auto& slot = index < 64 ? calls[std::size_t(index)] : history[std::size_t(index - 64)];
    bool padding = false;
    for (unsigned i = 0; i < 256; ++i) {
        if (i >= source.size() || !source[i]) padding = true;
        slot[i] = padding ? 0 : source[i];
    }
    calls_index = (calls_index + 1) & 63;
}

void check_keys(MissionLoop& loop, MissionEvents& events) {
    static constexpr char text[] = "Check keys ESC..."; // 0x4b800c
    loop.record({reinterpret_cast<const std::uint8_t*>(text), sizeof text});
    if (loop.options_request && !loop.field_716632) {
        loop.options_request = 0;
        if (loop.players <= 1) {
            loop.field_4af818 = 1;
            events.open_options();
            loop.baseline = events.ticks(); // 0x41ccf9
        } else {
            // 0x41c8d8 toggles pause and skips the baseline reset.
            loop.pause = 1 - loop.pause;
        }
    } else {
        loop.baseline = events.ticks(); // 0x41ccf9
    }
    loop.field_4af818 = 0;
}

// 0x492b70 leaves status words intact.
void MissionLoop::initialize_frames() {
    current = 0;
    display = 1;
    next = 2;
    for (auto& frame : frames) frame.count = 0;
}

bool advance_mission(MissionLoop& loop, MissionEvents& events,
                     bim::Bytes fog_bank, const FogImage& fog_image) {
    if (loop.running != 1) return false;
    do {
        loop.elapsed = events.frame_ticks() - loop.baseline;
    } while (loop.elapsed < 50);
    const auto steps = loop.elapsed / 50;
    loop.baseline += steps * 50;

    auto step = [&] {
        // 0x492ba0 and 0x492bf0 bracket the simulation call.
        std::swap(loop.current, loop.next);
        loop.frames[loop.current].count = 0;
        loop.queued = 0;
        events.step(1);
        loop.frames[loop.current].status = 2;
    };
    // Dispatch can clear running. Only the final step tests it on entry.
    for (auto i = steps - 1; i; --i) {
        step();
        if (!loop.running) break;
        events.poll();
        loop.step_stack = loop.window_ac2930; // 0x41d12f, PeekMessageA HWND
    }
    if (loop.running) step();
    for (unsigned i = 0; i < 10; ++i) events.poll();
    loop.fog.animate(fog_bank, fog_image); // 0x41d1b7
    events.before_check_keys();
    check_keys(loop, events);
    loop.record(loop.text); // 0x41d1ce

    // The call at 0x41d1e0 pushes this return address after three
    // arguments. The controlled Lock writes only descriptor +36.
    loop.step_stack = 0x41d1e5;
    // 0x492c00 submits the previous queue, even on exit.
    loop.submitted = 1;
    std::swap(loop.display, loop.next);
    for (unsigned i = 0; i < loop.frames.size(); ++i) {
        if (i != loop.display && loop.frames[i].status == 2)
            loop.frames[i].status = 0;
    }
    if (loop.surface) events.submit();
    // 0x493f2e skips the flip when 0x4d7db4 is zero.
    loop.frames[loop.display] = {};
    loop.field_4b570c = 0;
    return loop.running == 1;
}
}
