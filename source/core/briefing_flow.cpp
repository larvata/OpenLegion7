#include "mission_runtime.hpp"
#include "briefing.hpp"
#include "ws1.hpp"
#include <cstdlib>

namespace legion {
// 0x40e820..0x40f2cf. Escape latches "skip" for the rest of the
// sequence. Skipping suppresses waits and some flips, but keeps decoding.
void MissionRuntime::briefing() {
    display.pointer_frame_4c4e74 = display.pointer_bank_4c4e70 = 0;
    if (std::int16_t(state.field_803c40) > 1 || options.mode) return;
    auto& memory = graphics.memory;
    const auto first = memory.blocks.size();
    const auto side = Campaign(options.side);
    const auto assets = load_briefing_assets(app, side, memory, graphics.palette);
    const auto& lines = prepared.briefing;
    const bool good = side == Campaign::good;
    auto& m = state.input;
    auto left = [&] { m.read_left([this] { host.poll(); }); };
    bool skip = false;
    auto escape = [&] { if (m.keys_71b3e0[1]) skip = true; };
    auto wait_frame = [&](std::uint32_t& previous, std::uint32_t& elapsed) {
        while (std::int32_t(elapsed) < 50 && !skip) {
            escape();
            const auto now = host.frame_ticks();
            elapsed += std::uint32_t(std::abs(std::int64_t(std::int32_t(now - previous))));
            previous = now;
        }
        elapsed -= 50;
    };
    {
        Ws1 opening(app, good ? "LA" : "CA");
        escape();
        std::uint32_t elapsed = 0, previous = host.ticks();
        while (opening.next(back)) {
            if (!skip) display.flip();
            left();
            wait_frame(previous, elapsed);
            escape();
        }
    }
    display.flip();
    BriefingText body(text, options.number);
    auto start_draw = [&] {
        simulation.field_a820e4 = 0;
        simulation.field_a820dc = 1;
    };
    auto character_delay = [&] {
        escape();
        start_draw();
        auto ticks = display.field_8564ec;
        left();
        while (std::int32_t(ticks) < 2 && !skip) {
            host.sleep(16); // 0x494900
            display.update_cursor();
            escape();
            ticks = display.field_8564ec;
        }
        display.field_8564ec = 0;
    };
    // 0x40eac4. An empty row still completes, without a character wait.
    for (unsigned i = 0; i <= lines.size(); ++i) {
        while (!i ? body.character < body.heading.size() :
               body.character < lines[i - 1].size() && lines[i - 1][body.character]) {
            character_delay();
            body.advance(back, assets, lines);
            if (!skip) display.flip();
        }
        start_draw();
        body.advance(back, assets, lines);
        if (!i || !skip) display.flip();
        if (!i) escape();
    }
    escape();
    display.flip();
    while (body.frame) {
        character_delay();
        body.advance(back, assets, lines);
        if (!skip) display.flip();
    }
    display.flip();

    {
        Ws1 closing(app, good ? "LB" : "CB");
        std::uint32_t elapsed = 0, previous = host.ticks();
        while (closing.next(back)) {
            start_draw();
            body.full_heading(back, assets);
            left();
            escape();
            body.full_body(back, assets, lines);
            if (!skip) display.flip();
            left();
            escape();
            wait_frame(previous, elapsed);
        }
    }
    display.flip();
    start_draw();
    body.full_heading(back, assets);
    body.full_body(back, assets, lines);
    display.flip();
    left();
    left();
    // The other three calls to 0x408070 name static palettes. NEWFONT.COL
    // remains in slot first+1 and the other two holes are not compacted.
    memory.release(first);
    memory.release(first + 2);
    memory.release(first + 3);
}
}
