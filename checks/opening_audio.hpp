#pragma once
#include "../source/sdl3/front_audio.hpp"
#include "reference.hpp"
#include "soundtrack_trace.hpp"
#include <iostream>

namespace {
struct OpeningAudio final : AudioObserver {
    using Stage = legion::FrontStartup::Audio;
    Reference& reference;
    unsigned& sleep;
    legion::MusicPlayback audio;
    Trace trace;
    std::optional<AudioStream> stream;
    std::vector<std::uint8_t> pcm;
    unsigned callbacks{}, played{}, bytes{}, devices{};

    OpeningAudio(Reference& ref, unsigned& ms) :
        reference(ref), sleep(ms), trace{ref.stream(), "opening", audio, false} {}

    void submitted(std::span<const std::uint8_t> data) override {
        pcm.insert(pcm.end(), data.begin(), data.end());
    }
    void updated(const legion::WaveOutput& wave) override {
        trace.interval(pcm);
        played += unsigned(pcm.size());
        pcm.clear();
        const auto& ramp = wave.tracker->volumes.ramps[1];
        trace.check(ramp.current, 1, "effects level");
        trace.check(ramp.step, 1, "effects step");
        trace.check(ramp.target, 1, "effects target");
        reference.bytes(wave.ring, trace.stem + " ring " + std::to_string(trace.timer));
        bytes += unsigned(wave.ring.size());
        ++callbacks;
    }
    void advance(unsigned ms) {
        if (stream) stream->advance(ms);
    }
    void bind(legion::MenuSession& menu, legion::MenuActions& events) {
        menu.sleep = [&](unsigned ms) { advance(ms); sleep += ms; };
        menu.click = [&] { stream->click(); };
        events.centered_click = [&] { stream->centered_click(); };
        events.volume = [&](unsigned channel, std::uint8_t level) { stream->volume(channel, level); };
        events.ramp = [&](std::uint8_t level, unsigned speed) { stream->ramp(level, std::uint8_t(speed)); };
        events.reopen = [&](const auto& options) {
            stream->reopen(menu.app, options);
            closed();
            opened("options");
        };
    }
    void closed() {
        trace.check(0, 4, "timeKillEvent");
        trace.check(trace.timer, 4, "last callback");
    }
    void opened(const char* name) {
        pcm.clear();
        trace.stem = name;
        trace.position = trace.timer = 0;
        const auto& wave = audio.output();
        const auto rate = wave.effects.rate;
        trace.check(1, 4, "timeSetEvent");
        trace.check(1, 2, "PCM");
        trace.check(wave.effects.tables.format & 1 ? 2 : 1, 2, "channels");
        trace.check(rate, 4, "sample rate");
        trace.check(rate * wave.stride, 4, "byte rate");
        trace.check(wave.stride, 2, "stride");
        trace.check(wave.effects.tables.format & 2 ? 16 : 8, 2, "bits");
        trace.check(audio.loaded(), 2, "module");
        trace.check(wave.effects_cursor, 4, "initial effect cursor");
        trace.check(wave.music_cursor, 4, "initial music cursor");
        trace.check(wave.tick_left, 2, "remaining tick");
        trace.check(wave.tick, 4, "initial tick");
        trace.check(unsigned(wave.ring.size()), 4, "ring size");
        reference.bytes(wave.ring, trace.stem + " initial ring");
        ++devices;
    }
    void play(Stage stage, const std::filesystem::path& app, const legion::AudioOptions& config) {
        const bool was_open = audio.active();
        play_front_audio(stage, audio, stream, app, config, true, this);
        if (was_open && stage != Stage::fade) closed();
        if (stage == Stage::finish_intro) sleep += audio.fade_ms;
        if (stage == Stage::finish_intro || stage == Stage::menu || stage == Stage::close)
            sleep += audio.stop_ms + audio.close_ms;
        if (stage == Stage::initial_device) opened("opening");
        if (stage == Stage::reopen_device) opened("before title");
        if (stage == Stage::intro) opened("intro");
        if (stage == Stage::title) opened("title");
        if (stage == Stage::menu) opened("menu");
    }
    void finish(bool quit) {
        if (quit != audio.active() || !callbacks) throw std::runtime_error("Incomplete opening audio");
        std::cout << "Matched " << devices << " devices, " << callbacks << " opening callbacks, " << played
                  << " PCM bytes from SDL and " << bytes << " ring bytes\n";
    }
};
}
