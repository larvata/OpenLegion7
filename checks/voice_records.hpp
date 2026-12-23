#pragma once
#include "music_playback.hpp"
#include "reference.hpp"

namespace {
// play_loop.inc writes the order and the audible channel parameters
// before the next 50 ms playback interval.
inline void check_audio_frame(Reference& trace, const legion::MusicPlayback& audio, const std::string& tag) {
    auto dword = [&](std::uint32_t v, const char* name) { trace.check(v, 4, tag + name); };
    const auto& wave = audio.output();
    const auto& tracker = *wave.tracker;
    dword(audio.requested_order, "music request");
    trace.check(tracker.order, 1, tag + "order");
    trace.check(tracker.row_mask, 1, tag + "row mask");
    trace.check(tracker.field_4c7c19, 1, tag + "order reset");
    for (auto ramp : tracker.volumes.ramps) {
        trace.check(ramp.current, 1, tag + "volume");
        trace.check(ramp.step, 1, tag + "step");
        trace.check(ramp.target, 1, tag + "target");
    }
    for (auto v : audio.channel_sources) dword(v, "source");
    for (const auto& v : wave.effects.voices) {
        trace.check(v.channel.pan, 1, tag + "pan");
        trace.check(v.channel.level, 1, tag + "level");
        dword(v.channel.group, "start tick");
    }
}

// The PE stores absolute sample positions in the first five dwords.
// 16-bit samples use word addresses. In either unit, subtracting the
// base in +4 gives the indices in MixerVoice.
inline void check_voices(Reference& trace, const legion::MusicPlayback& audio, const std::string& tag) {
    const auto voices = audio.effect_voices();
    if (voices.size() != 8) throw std::runtime_error(tag + "missing effect channels");
    for (std::size_t i = 0; i < voices.size(); ++i) {
        legion::Record<80> row;
        trace.read(row.bytes);
        const auto& v = voices[i];
        const auto& c = v.channel;
        auto compare = [&](unsigned expected, unsigned actual, const char* name) {
            if (expected != actual)
                throw std::runtime_error(tag + "effect " + std::to_string(i) + " " + name + " expected "
                                         + std::to_string(expected) + " got " + std::to_string(actual));
        };
        compare(row.u32(8) - row.u32(4), v.loop, "loop");
        compare(row.u32(12) - row.u32(4), v.end, "end");
        compare(row.u32(16) - row.u32(4), v.cursor, "cursor");
        compare(row.bytes[21], v.phase, "phase");
        compare(row.bytes[23], c.fraction, "fraction");
        compare(row.bytes[24], c.whole, "whole");
        compare(row.bytes[25], c.pan, "pan");
        compare(row.bytes[26], c.level, "level");
        compare(row.bytes[36], c.flags, "format");
        compare(row.bytes[53], c.master, "master");
        compare(row.bytes[57], c.mask1, "active mask");
        compare(row.bytes[58], c.mask2, "enable mask");
        compare(row.bytes[61], c.gain1, "gain 1");
        compare(row.bytes[73], c.envelope, "envelope");
        compare(row.bytes[75], c.gain2, "gain 2");
        compare(row.u32(76), c.group, "start tick");
    }
}
}
