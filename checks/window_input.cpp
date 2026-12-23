#include "sdl_fixture.hpp"
#include "reference.hpp"
#include <iostream>

namespace {
struct InputHost : legion::MissionHost {
    unsigned sleeps{}, elapsed{};
    void sleep(std::uint32_t ms) override { ++sleeps; elapsed += ms; }
    std::uint32_t ticks() override { return elapsed; }
    std::uint32_t tick_count() override { return elapsed; }
    std::uint32_t epoch() override { return 0; }
    legion::Record<16> local_time() override { return {}; }
    legion::LoadingDisplay::Point cursor() override { return {}; }
    void poll() override { throw std::runtime_error("Nested input poll"); }
    void present(const legion::Frame&) override { throw std::runtime_error("Unexpected input flip"); }
};

SDL_Event message(const legion::Record<24>& row) {
    SDL_Event event{};
    const auto action = row.u16(0);
    switch (action) {
    case 1: case 2: case 3:
        event.type = action == 3 ? SDL_EVENT_KEY_UP : SDL_EVENT_KEY_DOWN;
        event.key.scancode = SDL_Scancode(row.u16(2));
        event.key.down = action != 3;
        event.key.repeat = action == 2;
        break;
    case 4:
        event.type = SDL_EVENT_MOUSE_MOTION;
        event.motion.x = row.i16(4);
        event.motion.y = row.i16(6);
        break;
    case 5: case 6:
        event.type = action == 5 ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.button = std::uint8_t(row.u16(2));
        event.button.down = action == 5;
        event.button.x = row.i16(4);
        event.button.y = row.i16(6);
        break;
    case 7: event.type = SDL_EVENT_WINDOW_FOCUS_LOST; break;
    case 8: event.type = SDL_EVENT_WINDOW_FOCUS_GAINED; break;
    case 9: event.type = SDL_EVENT_WINDOW_MINIMIZED; break;
    case 10: event.type = SDL_EVENT_WINDOW_RESTORED; break;
    default: throw std::runtime_error("Unknown window input");
    }
    return event;
}
}

int verify_window_input(const char* reference, const char* app) {
    Reference trace(reference);
    check::Window window;
    InputHost host;
    legion::CampaignState session;
    auto game = std::make_unique<legion::MissionRuntime>(app, legion::Campaign::good, 1, session, host);
    auto& input = game->state.input;
    auto& sim = game->simulation;
    auto& display = game->display;
    auto& renderer = game->renderer;
    auto& loop = game->loop;
    loop.surface = 1;
    legion::Record<4> n;
    trace.read(n.bytes);
    if (!n.u32(0)) throw std::runtime_error("Missing window comparison");
    for (unsigned i = 0; i < n.u32(0); ++i) {
        legion::Record<24> row;
        trace.read(row.bytes);
        auto setup = row.u32(8);
        if (setup & 1) {
            for (unsigned j = 0; j < 3; ++j) {
                loop.frames[j].status = 2 - j;
                loop.frames[j].count = game->queues[j].count = 5 + 2*j;
            }
            renderer.height = 416;
            renderer.cursor_bank = 123;
            display.inhibit_9e2570 = (setup >> 1) & 1;
            game->state.field_6e5a60 = (setup >> 2) & 1;
            input.field_5474a8 = (setup >> 3) & 1;
        }
        host.sleeps = host.elapsed = 0;
        window.send(*game, message(row));
        const auto tag = "event " + std::to_string(i) + " ";
        trace.check(input.raw_x, 2, tag + "x");
        trace.check(input.raw_y, 2, tag + "y");
        trace.check(input.raw_left, 2, tag + "left");
        trace.check(input.raw_right, 2, tag + "right");
        trace.check(display.inhibit_9e2570, 2, tag + "inhibit");
        for (unsigned j = 0; j < input.keys_71b3e0.size(); ++j)
            trace.check(input.keys_71b3e0[j], 2, tag + "key " + std::to_string(j));
        trace.check(input.field_507364, 4, tag + "poll wait");
        trace.check(sim.inactive_4aea50, 4, tag + "minimized");
        trace.check(sim.active_4aea54, 4, tag + "active");
        trace.check(host.sleeps, 4, tag + "sleeps");
        trace.check(host.elapsed, 4, tag + "elapsed");
        for (unsigned j = 0; j < 3; ++j) {
            trace.check(loop.frames[j].status, 4, tag + "queue status");
            trace.check(loop.frames[j].count, 4, tag + "queue count");
            if (game->queues[j].count != loop.frames[j].count)
                throw std::runtime_error(tag + "stale display queue");
        }
        trace.check(loop.surface, 1, tag + "device");
        trace.check(display.primary != nullptr, 1, tag + "primary");
        trace.check(display.locked, 1, tag + "lock");
        trace.check(display.renderer != nullptr, 1, tag + "descriptor");
        if (display.renderer) {
            trace.check(renderer.height, 4, tag + "height");
            trace.check(renderer.cursor_bank, 4, tag + "bank");
        }
    }
    trace.finish();
    for (auto kind : {SDL_EVENT_QUIT, SDL_EVENT_WINDOW_CLOSE_REQUESTED}) {
        SDL_Event event{};
        event.type = kind;
        try {
            window.send(*game, event);
            throw std::runtime_error("Missed window close request");
        } catch (const legion_sdl::Closed&) {}
    }
    std::cout << "Matched " << n.u32(0) << " window events and handled both SDL close signals\n";
    return 0;
}
