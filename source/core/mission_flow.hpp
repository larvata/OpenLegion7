#pragma once
#include "mission_runtime.hpp"
#include "menu.hpp"
#include <optional>

namespace legion {
// 0x41d217 and the decision at 0x45165b. The stream owner carries out
// the sound requests synchronously with the original display and clock.
struct MissionFlow {
    enum class Destination { mission = 0x4515fb, front = 0x451216, exit = 0x4516fe };
    enum class Sound { close_device = 0x486eda, load = 0x46f810, open = 0x46f5d0,
                       ramp = 0x489d51, start = 0x46f7f0, stop = 0x46f800,
                       unload = 0x46fbc0, close = 0x46f580 };
    struct Request {
        Sound action;
        unsigned first{}, second{};
        std::string_view file{};
    };
    MissionRuntime& game;
    MenuSession& menu;
    const SiegeSettings& settings;
    std::function<std::uint32_t()> ticks;
    std::function<void(Request)> audio;
    std::uint32_t end_tick{}, end_time{}, movie_index{};
    std::string movie{}, song{};
    bool loaded{};

    // The device owns the playback clock and serializes the changes
    // that can overlap consumption of the ring. The game decides when
    // to open a new module or discard the previous one.
    template<class Stream, class Context>
    static void playback(Request r, MissionRuntime& game, const AudioOptions& options,
                         std::optional<Stream>& stream, Context& context) {
        auto& sound = game.audio;
        if (options.use_sound != 1) return;
        switch (r.action) {
        case Sound::close_device:
        case Sound::close:
            stream.reset();
            if (sound.active()) sound.close();
            break;
        case Sound::load:
            sound.load_transition(game.app, r.file);
            break;
        case Sound::open:
            sound.open_transition(game.app, options);
            break;
        case Sound::ramp:
            if (stream) stream->ramp(std::uint8_t(r.first), std::uint8_t(r.second));
            else sound.music_level().set(r.first, r.second);
            break;
        case Sound::start:
            sound.start_transition();
            stream.emplace(sound, context);
            break;
        case Sound::stop:
            if (stream) stream->stop();
            break;
        case Sound::unload:
            if (stream) stream->close();
            stream.reset();
            break;
        }
    }

    Destination finish();
    void play_movie();
private:
    void fade();
    void credits();
};
}
