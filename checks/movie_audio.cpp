#include "soundtrack_trace.hpp"
#include "mission_flow.hpp"
#include "front_startup.hpp"
#include "live_clock.hpp"
#include <iostream>

namespace {
// 32-bit FNV-1a, one little-endian pair of RGB565 pixels per word.
std::uint32_t image_hash(const legion::Frame& frame) {
    std::uint32_t hash = 0x811c9dc5;
    for (unsigned i = 0; i < frame.size(); i += 2)
        hash = (hash ^ (frame[i] | unsigned(frame[i+1]) << 16)) * 16777619;
    return hash;
}
}

int verify_movie_audio(const char* reference, const char* app) {
    using Flow = legion::MissionFlow;
    std::ifstream input(reference, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open movie trace");
    Clock host;
    legion::CampaignState campaign;
    auto game = std::make_unique<legion::MissionRuntime>(app, legion::Campaign::good, 1, campaign, host);
    auto menu = std::make_unique<legion::MenuSession>(app, game->text, campaign.random,
                                                      game->state.input, game->loop, game->display, game->graphics.memory);
    auto& audio = game->audio;
    Trace trace{input, "cinematic", audio, false};
    const auto index = trace.read(4), side = trace.read(4);
    const auto cancel = trace.read(4), irregular = trace.read(4);
    std::array<unsigned, 8> cadence{};
    for (auto& n : cadence) n = trace.read(4);
    if ((index > 14 && index != 999) || side > 1) throw std::runtime_error("Invalid movie request");
    auto config = legion::read_settings(app);
    // The reference has an active waveOut device irrespective of the
    // installation's UseSound flag.
    config.audio.use_sound = 1;
    unsigned reads = 0;
    auto advance = [&](unsigned delay) {
        host.now += delay;
        if (audio.active()) trace.run(host.now / 125 - trace.timer);
    };
    auto ticks = [&] {
        if (reads) advance(irregular ? cadence[reads & 7] : 100);
        ++reads;
        return host.now;
    };
    menu->poll = [&] {
        host.poll();
        if (host.polls == cancel) game->state.input.keys_71b3e0[1] = 1;
    };
    menu->sleep = [&](unsigned ms) {
        trace.check(ms, 4, "sleep duration");
        advance(ms);
    };
    host.observe = [&](const legion::Frame& frame) {
        trace.check(host.now, 4, "flip time");
        trace.check(image_hash(frame), 4, "frame checksum");
    };
    auto unload = [&] {
        audio.stop();
        menu->sleep(audio.stop_ms);
        audio.close();
        menu->sleep(audio.close_ms);
        audio.unload();
    };
    std::string video = "intro.ws1", song = "intro.xm";
    if (index == 999) {
        trace.stem = "intro";
        legion::MenuActions actions;
        using A = legion::FrontStartup::Audio;
        legion::FrontStartup startup{*menu, actions, config, ticks, [&](A stage) {
            if (stage == A::intro) audio.open_cinematic(app, "intro", config.audio);
            else if (stage == A::finish_intro) {
                audio.fade();
                menu->sleep(audio.fade_ms);
                audio.stop();
                unload();
            } else throw std::runtime_error("Unexpected intro request");
        }};
        startup.intro();
    } else {
        game->state.field_668ccc = 1;
        game->state.team_rows.field_6df140[1] = std::uint16_t(side);
        game->simulation.globals.mission_8574f8 = std::uint16_t(index + 2);
        game->simulation.sound_4d85a0 = 1;
        auto action = [&](Flow::Request request) {
            using S = Flow::Sound;
            switch (request.action) {
            case S::load:
                trace.stem = std::string(request.file);
                audio.load_transition(app, request.file);
                break;
            case S::open: audio.open_transition(app, config.audio); break;
            case S::start: audio.start_transition(); break;
            case S::ramp:
                if (audio.active()) audio.music_level().set(request.first, request.second);
                break;
            case S::stop: audio.stop(); break;
            case S::unload: unload(); break;
            case S::close_device: case S::close: if (audio.active()) audio.close(); break;
            }
        };
        Flow flow{*game, *menu, config, ticks, action};
        flow.play_movie();
        video = flow.movie;
        song = flow.song;
    }
    trace.check(audio.active(), 1, "device");
    trace.check(audio.playing(), 1, "playing");
    trace.check(audio.loaded(), 2, "loaded");
    trace.check(audio.channels(), 1, "channels");
    trace.check(host.now, 4, "elapsed");
    trace.check(host.polls, 4, "polls");
    trace.check(reads, 4, "clock reads");
    trace.check(host.flips, 4, "flips");
    for (const auto& file : {video, song}) {
        const auto name = "C\\\\anim\\" + file;
        if (name.size() >= 40) throw std::runtime_error("Unexpected media name");
        for (unsigned i = 0; i < 40; ++i)
            trace.check(i < name.size() ? name[i] : 0, 1, "media name");
    }
    for (auto pixel : game->primary) trace.check(pixel, 2, "final pixel");
    if (input.peek() != EOF) throw std::runtime_error("Unconsumed movie trace");
    std::cout << "Matched " << trace.stem << " with " << host.flips << " frames and "
              << trace.timer << " callbacks\n";
    return 0;
}
