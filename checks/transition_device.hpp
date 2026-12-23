#pragma once
#include "../source/sdl3/audio_stream.hpp"
#include "reference.hpp"
#include "soundtrack_trace.hpp"
#include <optional>

namespace {
// One callback counter per device. Closing the stream keeps the
// tracker's clock but subsequent positions start at zero again.
struct PlaybackClock {
    Reference& trace;
    unsigned& sleep;
    bool sdl;
    unsigned callbacks{}, bytes{}, played{};
    std::string name{"G1"};
};

struct Device {
    legion::MusicPlayback& sound;
    PlaybackClock& clock;
    Trace trace;
    unsigned elapsed{};
    std::optional<AudioStream> stream;
    std::vector<std::uint8_t> pcm;
    Device(legion::MusicPlayback& audio, PlaybackClock& c) :
        sound(audio), clock(c), trace{c.trace.stream(), c.name, sound, false} {
        if (clock.sdl) stream.emplace(sound, true);
    }
    void advance(unsigned ms) {
        while (ms) {
            const auto part = std::min(ms, sound.period_ms - elapsed % sound.period_ms);
            elapsed += part;
            ms -= part;
            if (stream) {
                const auto samples = stream->advance(part);
                pcm.insert(pcm.end(), samples.begin(), samples.end());
            }
            if (elapsed % sound.period_ms) continue;
            if (stream) {
                trace.interval(pcm);
                clock.played += unsigned(pcm.size());
                pcm.clear();
            } else trace.run(1);
            auto& wave = sound.output();
            const auto& ramp = wave.tracker->volumes.ramps[1];
            trace.check(ramp.current, 1, "effect level");
            trace.check(ramp.step, 1, "effect step");
            trace.check(ramp.target, 1, "effect target");
            clock.trace.bytes(wave.ring, clock.name + " timer " + std::to_string(trace.timer));
            clock.bytes += unsigned(wave.ring.size());
            ++clock.callbacks;
        }
    }
    void ramp(std::uint8_t level, std::uint8_t speed) {
        if (stream) stream->ramp(level, speed);
        else sound.music_level().set(level, speed);
    }
    void stop() {
        if (stream) stream->stop();
        else sound.stop();
    }
    void close() {
        stop();
        advance(sound.stop_ms);
        stream.reset();
        sound.close();
        clock.sleep += sound.stop_ms + sound.close_ms;
        sound.unload();
    }
};
}
