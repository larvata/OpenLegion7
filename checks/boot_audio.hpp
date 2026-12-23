#pragma once
#include "../source/sdl3/audio_observer.hpp"
#include "reference.hpp"
#include "soundtrack_trace.hpp"
#include <vector>

namespace {
struct BootAudio final : legion_sdl::AudioObserver {
    Reference& trace;
    unsigned timer{}, position{}, bytes{};
    std::vector<std::uint8_t> pcm;
    bool done{};
    unsigned changes{};
    // The SDL smoke route fades after the last frame. The PE capture
    // ends at that frame, before any artificial shutdown.
    static constexpr unsigned intervals = 120 * 50 / legion::MusicPlayback::period_ms;

    explicit BootAudio(Reference& reference) : trace(reference) {}
    void reopened(const legion::WaveOutput& wave) override {
        ++changes;
        trace.check(wave.effects.rate, 4, "device rate");
        trace.check(wave.stride, 2, "device stride");
        trace.check(unsigned(wave.ring.size()), 4, "buffer length");
        // timeSetEvent starts at byte zero. A partial interval before
        // the device closed has no corresponding 0x4864f7 call.
        position = 0;
        pcm.clear();
    }
    void submitted(std::span<const std::uint8_t> data) override {
        if (!done) pcm.insert(pcm.end(), data.begin(), data.end());
    }
    void updated(const legion::WaveOutput& wave) override {
        if (done) return;
        const auto tag = "mission timer " + std::to_string(++timer) + " ";
        check_interval(wave, pcm, position, [&](auto value, auto width, const char* name) {
            trace.check(value, width, tag + name);
        });
        bytes += unsigned(pcm.size());
        pcm.clear();
        const auto& ramp = wave.tracker->volumes.ramps[1];
        trace.check(ramp.current, 1, tag + "effect level");
        trace.check(ramp.step, 1, tag + "effect step");
        trace.check(ramp.target, 1, tag + "effect target");
        trace.bytes(wave.ring, tag + "ring");
    }
};
}
