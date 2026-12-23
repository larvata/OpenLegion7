#include "mission_loop.hpp"
#include "reference.hpp"
#include "files.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
struct Script final : legion::MissionEvents {
    Reference& trace;
    unsigned id, tick, polls{};
    legion::MissionLoop loop;
    legion::FogImage image;
    std::array<std::uint8_t, 16740> bank{};

    Script(Reference& reference, unsigned scenario, const char* app)
        : trace(reference), id(scenario), tick(1048) {
        loop.baseline = 1000;
        loop.running = 1;
        loop.frames = {{{7,8},{2,10},{9,12}}};
        loop.initialize_frames();
        loop.queued = 11;
        loop.field_4b570c = 33;
        loop.fog = {id * 0x1ff000, id * 0x3f0000, id * 0x3fe000, id * 0x210000};
        constexpr const char* names[]{"foggy.bim", "snowfog.bim", "indfog.bim"};
        std::ifstream input(legion::find_file(legion::find_file(app, "gfx"), names[id % 3]),
                            std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(bank.data()), bank.size()))
            throw std::runtime_error("Cannot read installed fog bank");
        legion::build_fog(bank, image);
        loop.history_index = 0xffff - id;
        for (auto& slot : loop.history) slot.fill(0x55);
        loop.text.fill(0x41);
        if (id != 1) loop.text[id] = 0;
        if (id == 1) tick = 1128;
        if (id == 2) {
            loop.baseline = 0xffffffe2;
            tick = 18;
        }
        if (id >= 3) tick = 1210;
        if (id == 7) loop.running = 2;
        loop.players = 1;
        loop.pause = 5;
        loop.field_4af818 = 77;
        if (id == 1) loop.options_request = loop.field_716632 = 1, loop.players = 2;
        if (id == 2) loop.options_request = 1, loop.players = 2;
        if (id == 5) loop.options_request = 9, loop.players = 3, loop.pause = 0;
        if (id == 6) loop.players = -1;
    }
    void check(unsigned value, const char* name) {
        trace.check(value, 4, "loop " + std::to_string(id) + " " + name);
    }
    void headers() {
        auto address = [](unsigned index) { return 0xa580c0 + 0xe008 * index; };
        check(address(loop.current), "current");
        check(address(loop.next), "next");
        for (unsigned i = 0; i < 3; ++i) {
            if (i == 1) check(address(loop.display), "display");
            check(loop.frames[i].status, "status");
            check(loop.frames[i].count, "count");
        }
        check(loop.queued, "queued");
    }
    std::uint32_t ticks() override {
        check(++tick, "tick");
        return tick;
    }
    void step(std::uint32_t mode) override {
        check(mode, "step argument");
        check(loop.baseline, "step baseline");
        headers();
        loop.frames[loop.current].count = 17;
        loop.queued = 18;
        if (id == 3) loop.running = 0;
        if (id == 6) {
            loop.baseline = 333;
            loop.running = 2;
        }
    }
    void before_check_keys() override {
        headers();
        check(loop.fog.x, "fog x");
        check(loop.fog.y, "fog y");
        check(loop.fog.transposed_x, "second fog x");
        check(loop.fog.transposed_y, "second fog y");
        trace.bytes(bank, "loop " + std::to_string(id) + " fog bank");
        check(loop.field_4b570c, "before history");
    }
    void poll() override {
        if (peek_remove()) {
            translate();
            dispatch();
        }
    }
    bool peek_remove() {
        check(0x3ff400 - 0x44, "message");
        check(0x1234, "window");
        check(0, "first");
        check(0, "last");
        check(1, "remove");
        return ++polls & 1;
    }
    void translate() {
        check(0x54, "translate");
        check(0x3ff400 - 0x44, "translated message");
    }
    void dispatch() {
        check(0x44, "dispatch");
        check(0x3ff400 - 0x44, "dispatched message");
        if (id == 4 || (id == 5 && polls == 3)) loop.running = 0;
    }
};
}

int verify_mission_loop(const char* reference, const char* app) {
    Reference trace(reference);
    for (unsigned id = 0; id < 8; ++id) {
        Script script(trace, id, app);
        trace.check(legion::advance_mission(script.loop, script, script.bank, script.image), 1, "repeat");
        script.check(script.loop.baseline, "baseline");
        script.check(script.loop.elapsed, "elapsed");
        script.check(script.loop.running, "running");
        script.headers();
        script.check(script.loop.submitted, "submitted");
        script.check(script.loop.field_4b570c, "iteration flag");
        script.check(script.loop.history_index, "history index");
        script.check(script.loop.pause, "pause");
        script.check(script.loop.field_4af818, "options flag");
        script.check(script.loop.options_request, "options request");
        trace.bytes(script.loop.history[63 - id], "key history slot");
        trace.bytes(script.loop.history[(64 - id) & 63], "history slot");
    }
    trace.finish();
    std::cout << "Matched 8 mission scheduler and fog traces\n";
    return 0;
}
