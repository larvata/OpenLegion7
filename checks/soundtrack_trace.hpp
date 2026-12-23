#pragma once
#include "music_playback.hpp"
#include <fstream>
#include <stdexcept>
#include <string>

namespace {
std::uint32_t checksum(std::span<const std::uint8_t> pcm, unsigned stride) {
    std::uint32_t hash = 0x811c9dc5;
    if (stride != 4) {
        for (auto byte : pcm) hash = (hash ^ byte) * 16777619;
        return hash;
    }
    if (pcm.size() % 4) throw std::runtime_error("Partial stereo frame in checksum");
    for (unsigned i = 0; i < pcm.size(); i += 4) {
        unsigned frame = pcm[i] | pcm[i+1] << 8 | pcm[i+2] << 16 | unsigned(pcm[i+3]) << 24;
        hash = (hash ^ frame) * 16777619;
    }
    return hash;
}

inline void check_interval(const legion::WaveOutput& wave, std::span<const std::uint8_t> pcm,
                           unsigned& position, auto check) {
    position += unsigned(pcm.size()) / wave.stride;
    check(position * wave.stride, 4, "device position");
    check(checksum(pcm, wave.stride), 4, "playback");
    check(wave.effects_cursor, 4, "effect cursor");
    check(wave.music_cursor, 4, "music cursor");
    check(wave.tick_left, 2, "tick left");
    check(wave.effects.tick_size, 2, "tick size");
    check(wave.tick, 4, "ticks");
    auto ramp = wave.tracker->volumes.ramps[0];
    check(ramp.current, 1, "current");
    check(ramp.step, 1, "step");
    check(ramp.target, 1, "target");
    check(wave.tracker->player.playing, 1, "playing");
    check(checksum(wave.ring, wave.stride), 4, "ring");
}

struct Trace {
    std::ifstream& input;
    std::string stem;
    legion::MusicPlayback& audio;
    bool irregular;
    unsigned timer = 0, position = 0;
    unsigned read(unsigned width) {
        unsigned original = 0;
        for (unsigned i = 0; i < width; ++i) {
            int byte = input.get();
            if (byte == EOF) throw std::runtime_error("Truncated soundtrack trace");
            original |= unsigned(byte) << (8 * i);
        }
        return original;
    }
    void check(unsigned value, unsigned width, const char* field) {
        unsigned original = read(width);
        if (value != original)
            throw std::runtime_error(stem + " timer " + std::to_string(timer) + " " + field +
                " port " + std::to_string(value) + " original " + std::to_string(original));
    }
    void levels() {
        for (auto ramp : audio.output().tracker->volumes.ramps) {
            check(ramp.current, 1, "volume");
            check(ramp.step, 1, "volume step");
            check(ramp.target, 1, "volume target");
        }
    }
    void interval(std::span<const std::uint8_t> pcm) {
        const auto& wave = audio.output();
        ++timer;
        check_interval(wave, pcm, position, [this](auto value, auto width, const char* name) {
            check(value, width, name);
        });
    }
    void run(unsigned calls) {
        const auto& wave = audio.output();
        for (unsigned i = 0; i < calls; ++i) {
            const unsigned bytes = irregular ? 4096 * ((timer + 1) * 125 / 24)
                                             : (timer + 1) * wave.effects.rate / 8 * wave.stride;
            auto pcm = audio.render(bytes / wave.stride - position);
            audio.timer();
            interval(pcm);
        }
    }
};
}
