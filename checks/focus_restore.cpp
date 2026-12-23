#include "mission_step.hpp"
#include "reference.hpp"
#include <iostream>
#include <memory>

namespace {
struct Focus : legion::StepEvents {
    legion::MissionStep step{};
    legion::LoadingDisplay display;
    unsigned sleeps{}, reads{};
    std::uint32_t ticks() override { ++reads; return 0xfffeabcd; }
    void poll() override { throw std::runtime_error("Unexpected input poll in display restore"); }
    void sleep(std::uint32_t ms) override {
        if (ms || display.inhibit_9e2570 != 1 || ++sleeps > 3)
            throw std::runtime_error("Unexpected Sleep during reactivation");
        if (sleeps == 1) step.active_4aea54 = 1;
        if (sleeps == 3) step.inactive_4aea50 = 0;
    }
};
}

int verify_focus_restore(const char* reference, const char* app) {
    Reference trace(reference);
    legion::Record<20> header;
    trace.read(header.bytes);
    auto state = std::make_unique<legion::MissionStart>();
    auto data = std::make_unique<legion::MissionGraphics>();
    auto events = std::make_unique<Focus>();
    auto& display = events->display;
    auto& step = events->step;
    auto& p = data->palette;
    auto& memory = data->memory;
    auto loop = std::make_unique<legion::MissionLoop>();
    const std::filesystem::path folder(app);
    step.app = &folder;
    step.graphics_memory = &memory;
    p.palette_block = memory.allocate(768, false);
    p.xfd_block = memory.allocate(0x40000, false);
    p.buffers_ready = true;
    auto colors = memory.bytes(p.palette_block);
    for (unsigned i = 0; i < colors.size(); ++i) colors[i] = std::uint8_t(11 + 13*i);
    step.globals.mission_8574f8 = header.u16(4);
    step.active_4aea54 = header.u32(8);
    step.inactive_4aea50 = header.u32(12);
    display.inhibit_9e2570 = header.u16(16);
    loop->baseline = 0x3456;
    display.field_8564ec = 0x12340005;
    step.field_71b5f4 = 0x12340007;
    state->field_4afbe0 = state->field_6df0f8 = 5;
    state->field_507478 = 0xffff;
    legion::wait_for_display(*state, step, *loop, display, p, *events, header.i16(0));
    trace.check(events->sleeps, 4, "sleeps");
    trace.check(events->reads, 4, "clock reads");
    trace.check(step.active_4aea54, 4, "active");
    trace.check(step.inactive_4aea50, 4, "minimized");
    trace.check(loop->baseline, 4, "baseline");
    trace.check(display.field_8564ec, 4, "cursor ticks");
    trace.check(step.field_71b5f4, 4, "elapsed ticks");
    trace.check(state->field_4afbe0, 4, "step");
    trace.check(state->field_6df0f8, 2, "frame duration");
    trace.check(state->field_507478, 2, "speed");
    trace.check(display.inhibit_9e2570, 2, "inhibit");
    trace.bytes(colors, "palette");
    if (events->reads) {
        trace.bytes(p.red.bytes, "red");
        trace.bytes(p.green.bytes, "green");
        trace.bytes(p.blue.bytes, "blue");
        trace.bytes(p.remap.bytes, "remap");
        trace.bytes(p.source.bytes, "source");
        trace.rows(p.variants, "variants");
        trace.bytes(memory.bytes(p.xfd_block), "xfd");
        trace.bytes(p.tint.bytes, "tint");
        trace.rows(p.shades, "shades");
    }
    trace.finish();
    std::cout << "Matched focus state after " << events->sleeps << " waits\n";
    return 0;
}
