#pragma once
#include "menu.hpp"
#include "live_clock.hpp"
#include <iostream>
#include <memory>
#include <sstream>

namespace {
struct Labels : legion::SaveFiles {
    std::array<legion::Record<24>, 11> data;
    unsigned count{};
    std::unique_ptr<std::istream> read(std::string_view path) override {
        if (path != "data\\save" + std::to_string(count % data.size()) + ".sav")
            throw std::runtime_error("Unexpected slot lookup");
        auto& row = data.at(count++ % data.size());
        if (!row.u32(0)) return {};
        return std::make_unique<std::istringstream>(std::string(reinterpret_cast<char*>(&row.bytes[4]), 20));
    }
    std::unique_ptr<std::ostream> write(std::string_view) override { throw std::runtime_error("Unexpected write"); }
    void remove(std::string_view) override { throw std::runtime_error("Unexpected delete"); }
};
struct MenuFixture {
    Reference trace;
    legion::Record<12> header;
    Labels files;
    legion::Record<16> params;
    std::vector<legion::Record<16>> actions;
    legion::GameText text;
    legion::Random rng;
    legion::MissionInput input;
    std::unique_ptr<legion::MissionLoop> log = std::make_unique<legion::MissionLoop>();
    std::unique_ptr<legion::Frame> primary = std::make_unique<legion::Frame>();
    std::unique_ptr<legion::Frame> back = std::make_unique<legion::Frame>();
    legion::LoadingDisplay display;
    legion::Battlefield renderer;
    unsigned flips{}, polls{}, clicks{}, slept{}, count{};
    legion::GraphicMemory menu_memory;
    legion::MenuSession menu;

    MenuFixture(const char* reference, const char* app, bool params_present)
        : trace(reference), text(legion::load_game_text(app)), menu(app, text, rng, input, *log, display, menu_memory) {
        trace.read(header.bytes);
        count = header.u32(4);
        if (!count || count > 240) throw std::runtime_error("Invalid menu action count");
        for (auto& row : files.data) trace.read(row.bytes);
        if (params_present) trace.read(params.bytes);
        actions.resize(count);
        for (auto& sample : actions) trace.read(sample.bytes);
        rng.seed(header.u32(8));
        input.raw_x = 320;
        input.raw_y = 240;
        display.renderer = &renderer;
        display.primary = primary.get();
        display.back = back.get();
        display.lock_back = [&] { return back.get(); };
        display.cursor_position = [&] {
            return legion::LoadingDisplay::Point{std::uint32_t(input.raw_x), std::uint32_t(input.raw_y)};
        };
        display.present = [&](const legion::Frame& frame) {
            const auto tag = "menu flip " + std::to_string(++flips);
            check_pixels(trace, frame, tag);
            for (auto value : renderer.span_level) trace.check(value, 2, tag + " scratch levels");
            for (auto value : renderer.span_color) trace.check(value, 2, tag + " scratch colors");
            check_allocations(trace, menu_memory);
        };
        menu.poll = [&] { ++polls; };
        menu.sleep = [&](unsigned ms) { slept += ms; };
        menu.click = [&] {
            for (int arg : {0x1357, 0, 64, 22000, 0, 0x1357, 0, 64, 21200, 64}) trace.check(arg, 4, "click");
            clicks += 2;
        };
    }
    void sample_input(unsigned i) {
        const auto& sample = actions[i];
        input.raw_x = sample.i16(0);
        input.raw_y = sample.i16(2);
        input.raw_left = sample.u16(4);
        input.keys_71b3e0.fill(0);
        for (int pos = 6; pos < 16; pos += 2)
            if (auto code = sample.u16(pos)) input.keys_71b3e0.at(code) = 1;
    }
};
}
