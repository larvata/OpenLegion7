#pragma once
#include "../source/sdl3/mission_events.hpp"
#include "../source/sdl3/surface.hpp"
#include "mission_runtime.hpp"

namespace check {
class Window {
    struct Video {
        Video() { if (!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError()); }
        ~Video() { SDL_Quit(); }
    } video;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window{
        SDL_CreateWindow("7th Legion", 640, 480, 0), SDL_DestroyWindow};
public:
    Window() {
        if (!window) throw std::runtime_error(SDL_GetError());
        SDL_PumpEvents();
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    }
    void present(const legion::Frame& frame) { legion_sdl::present(window.get(), frame, true); }
    void send(legion::MissionRuntime& game, SDL_Event event) {
        if (!SDL_PushEvent(&event)) throw std::runtime_error(SDL_GetError());
        // A prior SDL_PollEvent batch can end before our newly pushed entry.
        if (!legion_sdl::poll_event(game) && !legion_sdl::poll_event(game))
            throw std::runtime_error("Lost scripted SDL event");
    }
    // Apply the requested raw sample via button and key edges. WndProc
    // receives the corresponding messages between the same two frames.
    void input(legion::MissionRuntime& game, const legion::Record<12>& sample,
               const std::array<std::uint8_t, 256>& physical) {
        auto& input = game.state.input;
        SDL_Event motion{};
        motion.type = SDL_EVENT_MOUSE_MOTION;
        motion.motion.x = sample.i16(0);
        motion.motion.y = sample.i16(2);
        send(game, motion);
        auto button = [&](int which, bool previous, bool down) {
            if (previous == down) return;
            SDL_Event event{};
            event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
            event.button.button = std::uint8_t(which);
            event.button.down = down;
            event.button.x = sample.i16(0);
            event.button.y = sample.i16(2);
            send(game, event);
        };
        button(SDL_BUTTON_LEFT, input.raw_left, sample.u16(4));
        button(SDL_BUTTON_RIGHT, input.raw_right, sample.u16(6));
        for (unsigned scan = 1; scan < input.keys_71b3e0.size(); ++scan) {
            const bool down = sample.u16(8) == scan || sample.u16(10) == scan;
            if (input.keys_71b3e0[scan] == down) continue;
            if (!physical[scan]) throw std::runtime_error("Unknown physical key " + std::to_string(scan));
            SDL_Event event{};
            event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
            event.key.scancode = SDL_Scancode(physical[scan]);
            event.key.down = down;
            send(game, event);
        }
    }
};
}
