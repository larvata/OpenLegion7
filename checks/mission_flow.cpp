#include "mission_flow.hpp"
#include "live_clock.hpp"
#include "transition_device.hpp"
#include <iostream>

namespace {
using Flow = legion::MissionFlow;

struct Host final : legion::MissionHost {
    Reference trace;
    legion::Record<40> header;
    unsigned ms{}, flips{}, polls{}, movie_time{};
    explicit Host(const char* path) : trace(path) { trace.read(header.bytes); }
    void poll() override { ++polls; }
    void sleep(std::uint32_t amount) override { ms += amount; }
    std::uint32_t ticks() override { return movie_time; }
    std::uint32_t tick_count() override { return 0x2468ace0; }
    std::uint32_t epoch() override { return 0x347a1dde; }
    legion::Record<16> local_time() override { return {}; }
    legion::LoadingDisplay::Point cursor() override { return {320, 240}; }
    void field(std::string_view s) {
        trace.bytes({reinterpret_cast<const std::uint8_t*>(s.data()), s.size()}, "filename");
        trace.check(0, 1, "terminator");
    }
    void present(const legion::Frame& frame) override {
        check_pixels(trace, frame, "flow flip " + std::to_string(++flips));
        if (flips == 6 && header.u32(8) == 1) {
            field(std::string(header.u32(0) ? "BMission " : "GMission ") + std::to_string(header.i16(4)));
            field("Map");
            field("C:\\data\\Missions.ini");
            trace.check(999, 4, "profile default");
        }
    }
    static std::string path(std::string_view name) {
        return name.empty() || name.starts_with("SFX") ? std::string(name) : "C\\\\anim\\" + std::string(name);
    }
    void sound(Flow::Request request) {
        trace.check(unsigned(request.action), 4, "sound action");
        switch (request.action) {
        case Flow::Sound::load: field(path(request.file)); break;
        case Flow::Sound::open: case Flow::Sound::ramp:
            trace.check(request.first, 4, "first");
            trace.check(request.second, 4, "second");
            break;
        case Flow::Sound::start: case Flow::Sound::stop: case Flow::Sound::unload:
            trace.check(request.first, 4, "slot");
            break;
        default: break;
        }
    }
    void run(const char* app, bool mixed = false, bool sdl = false) {
        legion::CampaignState session;
        auto game = std::make_unique<legion::MissionRuntime>(app, legion::Campaign(header.u32(0)),
                                                             header.i16(4), session, *this);
        auto& s = game->state;
        auto& step = game->simulation;
        auto& display = game->display;
        s.field_668ccc = s.field_75ed40 = 1;
        s.team_rows.field_6df140[1] = header.u16(36);
        s.field_9e2d84 = header.u32(8);
        step.field_4b95e8 = header.u16(12);
        step.field_4b95e4 = header.u16(16);
        step.field_835034 = header.u16(20);
        step.sound_4d85a0 = header.u16(24);
        step.sound_4c4620 = header.u32(24);
        display.field_8564ec = 0x12340005;
        display.pointer_frame_4c4e74 = 0x7b7c7d7e;
        game->back.fill(0x2c16);
        game->loop.calls_index = 2;
        auto menu = std::make_unique<legion::MenuSession>(app, game->text, session.random, s.input,
                                                         game->loop, display, game->graphics.memory);
        PlaybackClock clock{trace, ms, sdl};
        std::optional<Device> device;
        menu->sleep = [&](unsigned amount) {
            if (device) device->advance(amount);
            sleep(amount);
        };
        menu->poll = [&] { poll(); };
        legion::SiegeSettings config{{57, 73, 44000, 3, header.u16(24)}, 1, 3, 68, header.u32(28), 0};
        if (mixed) {
            legion::Record<16> setup;
            trace.read(setup.bytes);
            config.audio = {setup.u16(8), setup.u16(12), setup.u32(0), setup.u32(4), 1};
            auto& audio = game->audio;
            audio.load_transition(app, "SFX\\bgm3.xm");
            audio.open_transition(app, config.audio);
            audio.set_volume(0, config.audio.music);
            audio.start_mission(app);
            device.emplace(audio, clock);
            device->advance(741);
        }
        Flow flow{*game, *menu, config, [&] {
            if (device && movie_time) device->advance(100);
            movie_time += 100;
            if (movie_time >= 600) s.input.keys_71b3e0[1] = 1;
            return movie_time;
        }, [&](auto cmd) {
            if (!mixed) return sound(cmd);
            if (cmd.action == Flow::Sound::load) clock.name = cmd.file;
            Flow::playback(cmd, *game, config.audio, device, clock);
        }};
        flow.loaded = step.sound_4d85a0 == 1;
        const auto destination = flow.finish();
        auto d = [&](unsigned value, const char* field) { trace.check(value, 4, field); };
        auto w = [&](unsigned value, const char* field) { trace.check(value, 2, field); };
        d(unsigned(destination), "next branch");
        d(ms, "sleep");
        d(flips, "flips");
        d(polls, "polls");
        d(display.field_8564ec, "cursor ticks");
        d(display.field_7533c8, "cursor samples");
        d(flow.movie_index, "movie index");
        d(display.pointer_frame_4c4e74, "pointer");
        d(display.pointer_bank_4c4e70, "pointer bank");
        d(s.reset.field_4aede8, "loading");
        d(game->loading, "between missions");
        d(flow.end_tick, "tick count");
        d(flow.end_time, "epoch");
        d(movie_time, "movie clock");
        w(step.field_835034, "save request");
        w(step.field_4b95e4, "quit");
        w(step.field_4b95e8, "result");
        w(s.field_75ed40, "in game");
        w(s.input.keys_71b3e0[1], "escape");
        w(game->loop.calls_index, "stack");
        w(s.field_4aee00, "computer");
        w(flow.loaded, "music");
        if (s.field_9e2d84 == 1 && s.profile.map_6cdf10 != header.u16(32))
            throw std::runtime_error("Next campaign map mismatch");
        for (const auto& file : {flow.movie, flow.song}) {
            legion::Record<40> row;
            auto name = path(file);
            if (name.size() >= row.bytes.size()) throw std::runtime_error("Long movie filename");
            std::copy(name.begin(), name.end(), row.bytes.begin());
            trace.bytes(row.bytes, "movie name");
        }
        check_pixels(trace, game->back, "final back buffer");
        trace.finish();
        if (mixed) {
            if (device || game->audio.active() || game->audio.loaded() || !clock.callbacks)
                throw std::runtime_error("Incomplete transition playback");
            if (sdl) std::cout << "Checked " << clock.played << " PCM bytes from SDL\n";
            std::cout << "Matched " << clock.callbacks << " transition callbacks and " << clock.bytes << " ring bytes\n";
        }
        std::cout << "Matched " << flips << " transition surfaces and route " << std::hex
                  << unsigned(destination) << "\n";
    }
};
}

int verify_mission_flow(const char* reference, const char* app) {
    Host(reference).run(app);
    return 0;
}

int verify_window_audio(const char* reference, const char* app) {
    Host(reference).run(app, true, true);
    return 0;
}

int verify_transition_audio(const char* reference, const char* app) {
    Host(reference).run(app, true);
    return 0;
}
