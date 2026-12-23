#include "mission_options.hpp"
#include "menu_fixture.hpp"

namespace {
struct OptionsTest : MenuFixture, legion::MissionEvents {
    using MenuFixture::MenuFixture;
    legion::MissionStart state{};
    legion::MissionStep step{};
    legion::MissionGraphics graphics{};
    legion::SiegeSettings config{{64, 64, 44000, 3, 0}, 1, 3, 68, 1, 0};
    unsigned writes{}, saves{}, saved{};
    void d(unsigned value, const char* name) { trace.check(value, 4, name); }
    void w(std::uint16_t value, const char* name) { trace.check(value, 2, name); }
    void field(std::string_view value) {
        trace.bytes({reinterpret_cast<const std::uint8_t*>(value.data()), value.size()}, "profile");
        trace.check(0, 1, "terminator");
    }
    std::uint32_t ticks() override { return 0x1234abcd; }
    void poll() override { ++polls; }
    void open_options() override {
        if (!log->field_4af818 || log->options_request)
            throw std::runtime_error("Options entry flags differ");
        legion::MenuActions events;
        events.sound = events.music = 64;
        events.ramp = [&](auto level, auto delay) {
            d(level, "ramp target");
            d(delay, "ramp time");
        };
        events.volume = [&](auto channel, auto level) {
            if (level != (channel ? config.audio.sound : config.audio.music))
                throw std::runtime_error("Options volume mismatch");
        };
        events.persist = [&](const auto& settings) {
            settings.write_options([&](auto key, auto value) {
                field("options");
                field(key);
                field(value);
                field("C:\\siege.ini");
                ++writes;
            });
        };
        events.reopen = [&](const auto& audio) {
            d(audio.rate, "device rate");
            d(audio.type, "device mode");
        };
        auto save = [&](std::int16_t id, std::string_view title) {
            ++saves;
            saved = id;
            field(title);
        };
        legion::MissionOptions dialog(menu, events, config, files,
            {state, step, graphics, params.i16(0), params.u32(8) >> 3, save});
        for (unsigned i = 0; i < count; ++i) {
            sample_input(i);
            if (dialog.advance() != (i + 1 < count))
                throw std::runtime_error("Options result mismatch on update " + std::to_string(i));
        }
        log->options_request = input.keys_71b3e0[1];
        log->running = state.field_6e5a60;
    }
    void run() {
        auto& p = graphics.palette;
        auto& memory = graphics.memory;
        p.palette_block = memory.allocate(768, false);
        p.xfd_block = memory.allocate(0x40000, false);
        p.buffers_ready = true;
        auto colors = memory.bytes(p.palette_block);
        for (unsigned i = 0; i < 768; ++i) colors[i] = std::uint8_t(i);
        colors[9] = std::uint8_t(params.u32(4));
        display.field_8564ec = 0x12340005;
        state.field_aa2820.bytes[0] = 3;
        state.field_668ccc = state.field_6e5a60 = state.field_803c40 = 1;
        state.field_4afbe0 = params.u32(12);
        step.sound_4c4620 = params.u32(8) & 1;
        config.depth = (params.u32(8) >> 1) & 1;
        config.resolution = (params.u32(8) >> 2) & 1;
        step.globals.mission_8574f8 = params.u16(4);
        step.field_4b95e8 = 321;
        step.field_835034 = 0xffff;
        log->players = log->running = log->options_request = 1;
        legion::check_keys(*log, *this);
        d(count, "inputs");
        d(clicks, "clicks");
        d(files.count, "slot opens");
        w(saves, "save calls");
        w(saved, "saved slot");
        d(slept, "sleep ms");
        d(flips, "flips");
        d(polls, "polls");
        d(rng.state(), "random");
        d(menu.field_4c5894, "screen");
        d(menu.blink, "blink");
        d(menu.logo_frame, "logo");
        d(display.field_8564ec, "cursor ticks");
        d(display.field_7533c8, "cursor polls");
        d(config.audio.rate, "rate");
        d(config.audio.type, "format");
        d(config.resolution, "resolution");
        d(config.depth, "depth");
        d(writes, "profile writes");
        d(state.field_4afbe0, "step");
        d(log->field_4af818, "in options");
        d(log->baseline, "baseline");
        d(state.reset.counters_40f5f6[8][1], "exit");
        d(graphics.screen.field_4d8578, "mode");
        w(step.field_835034, "load request");
        w(step.field_4b95e4, "quit");
        w(step.field_4b95e8, "result");
        w(config.audio.music, "music");
        w(config.audio.sound, "sound");
        w(state.field_507478, "speed");
        w(config.detail, "detail");
        w(config.brightness, "brightness");
        w(menu.field_4c4e78, "focus");
        w(menu.under, "hover");
        w(menu.selected, "choice");
        w(menu.previous, "previous");
        w(menu.left, "left");
        w(log->history_index, "history");
        w(log->calls_index, "calls");
        w(log->options_request, "escape");
        w(log->running, "running");
        w(state.field_77b760, "redraw");
        for (auto row : menu.rows) {
            // 0x40e340's label is relative to its own EBP.
            for (auto off : {12, 40}) if (row.i32(off) < 0) row.set32(off, 0x3fef7c + row.u32(off));
            trace.bytes(row.bytes, "menu control");
        }
        for (auto& row : log->history) trace.bytes(row, "history");
        for (auto& row : menu.load_labels) trace.bytes({reinterpret_cast<std::uint8_t*>(row.data()), row.size()}, "slots");
        trace.bytes(step.preview_8319f0.bytes, "thumbnail");
        trace.bytes(colors, "palette");
        trace.bytes(p.red.bytes, "red");
        trace.bytes(p.green.bytes, "green");
        trace.bytes(p.blue.bytes, "blue");
        trace.bytes(p.remap.bytes, "remap");
        trace.bytes(p.source.bytes, "source");
        trace.rows(p.variants, "variants");
        trace.bytes(memory.bytes(p.xfd_block), "xfd");
        trace.bytes(p.tint.bytes, "tint");
        trace.rows(p.shades, "shades");
        check_pixels(trace, *back, "back on return");
        check_allocations(trace, menu_memory);
        trace.finish();
        std::cout << "Matched " << count << " options updates and " << flips << " RGB565 surfaces\n";
    }
};
}

int verify_mission_options(const char* reference, const char* app) {
    std::make_unique<OptionsTest>(reference, app, true)->run();
    return 0;
}
