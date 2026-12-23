#include "mixer.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

int verify_mixer(const char* path, const char* app) {
    std::ifstream input(path, std::ios::binary);
    auto byte = [&]() -> std::uint8_t {
        const int n = input.get();
        if (n == EOF) throw std::runtime_error("Truncated mixer trace");
        return n;
    };
    auto word = [&] {
        std::uint32_t n = 0;
        for (int shift = 0; shift < 32; shift += 8) n |= std::uint32_t(byte()) << shift;
        return n;
    };
    int block_case = -1;
    auto check = [&](std::int64_t actual, std::int64_t expected, const char* field, unsigned index) {
        if (actual != expected) {
            if (block_case >= 0) std::cerr << "PCM test " << block_case << " ";
            std::cerr << field << "[" << index << "] expected " << expected << " got " << actual << '\n';
            throw std::runtime_error("Mixer mismatch");
        }
    };
    const std::array modes{byte(), byte()};
    legion::MixerVolumes volumes;
    for (auto& channel : volumes.channels) channel.group = word();
    const auto count = word();
    check(count, 649, "ramp count", 0);
    std::vector<std::array<std::uint8_t, 3>> steps(count);
    for (auto& step : steps)
        for (auto& value : step) value = byte();
    const auto cases = word();
    check(cases, 720, "dispatch count", 0);
    std::vector<std::array<std::uint8_t, 82>> records(cases);
    for (auto& record : records)
        for (auto& value : record) value = byte();

    check(byte(), 0, "alignment", 0);
    std::array<std::uint8_t, 512> samples;
    for (auto& value : samples) value = byte();
    auto signed_word = [&]() {
        const int lo = byte();
        return std::int16_t(lo | byte() << 8);
    };
    std::array<legion::StereoFrame, 36> initial;
    for (auto& frame : initial) frame = {signed_word(), signed_word()};
    std::array<std::array<std::uint8_t, 9>, 256> mixes;
    for (auto& mix : mixes)
        for (auto& value : mix) value = byte();

    std::vector<legion::MixerVoice> initial_voices;
    for (unsigned i = 0; i < 12; ++i) {
        std::array<std::uint8_t, 80> r;
        for (auto& value : r) value = byte();
        legion::MixerChannel c{r[0x4c], r[0x35], r[0x1a], r[0x39], r[0x3a], r[0x3d], r[0x4b],
                               r[0x19], r[0x49], r[0x24], r[0x17], r[0x18]};
        initial_voices.push_back({c, samples, r[8], r[12], r[16], r[0x15]});
    }
    for (auto mode : modes) {
        check(mode, byte(), "mode", 0);
        legion::MixerTables tables(app, mode);
        for (auto* table : {&tables.high, &tables.low})
            for (unsigned i = 0; i < table->size(); ++i)
                check((*table)[i], std::int32_t(word()), table == &tables.high ? "high" : "low", i);
        for (unsigned i = 0; i < tables.clip.size(); ++i) check(tables.clip[i], byte(), "clip", i);
        for (unsigned i = 0; i < tables.interpolation.size(); ++i)
            check(tables.interpolation[i], byte(), "interpolation", i);
    }
    for (unsigned i = 0; i < count; ++i) {
        for (auto value : steps[i]) check(value, byte(), "command", i);
        auto [group, level, speed] = steps[i];
        check(volumes.ramps.at(group).set(level, speed), byte(), "result", i);
        volumes.advance();
        for (auto ramp : volumes.ramps) {
            check(ramp.current, byte(), "current", i);
            check(ramp.step, byte(), "step", i);
            check(ramp.target, byte(), "target", i);
        }
        for (auto& channel : volumes.channels) check(channel.master, byte(), "channel", i);
    }
    const legion::MixerTables normal(app, 0), filtered(app, 4);
    for (unsigned i = 0; i < cases; ++i) {
        auto& r = records[i];
        legion::MixerChannel c{0, r[0x35], r[0x1a], r[0x39], r[0x3a], r[0x3d], r[0x4b],
                               r[0x19], r[0x49], r[0x24], r[0x17], r[0x18]};
        auto dispatch = (r[81] ? filtered : normal).dispatch(c, r[80]);
        check(dispatch ? dispatch->flags : 255, byte(), "flags", i);
        check(dispatch ? dispatch->left : 255, byte(), "left", i);
        check(dispatch ? dispatch->right : 255, byte(), "right", i);
        check(255, byte(), "padding", i);
        check(dispatch ? dispatch->table_offset : 0, std::int32_t(word()), "offset", i);
    }
    for (unsigned i = 0; i < mixes.size(); ++i) {
        auto [flags, left, right, phase, fraction, whole, length, start, mode] = mixes[i];
        auto frames = initial;
        legion::mix_stereo_mmx(frames, start, length, samples, phase, whole * 256 + fraction,
                               {flags, left, right, 0});
        for (auto frame : frames) {
            check(frame.left, signed_word(), "accumulator L case", i);
            check(frame.right, signed_word(), "accumulator R case", i);
        }
        auto pcm = legion::convert_stereo_mmx(std::span(frames).subspan(start, length), mode);
        for (auto value : pcm) check(value, byte(), "PCM case", i);
    }
    // Five groups per backend: music only, effects alone, effects over
    // music, then the same two effects passes with delay enabled.
    for (unsigned test = 0; test < 120; ++test) {
        const bool scalar = test >= 40;
        const unsigned group = scalar ? (test - 40) / 16 : test / 8;
        const unsigned mode = !scalar ? 1 + 2 * (test & 3) + ((test & 4) ? 128 : 0)
                                        : (test & 7) + (((test - 40) & 8) ? 128 : 0);
        const legion::MixerTables tables(app, mode);
        auto voices = initial_voices;
        std::uint16_t ticks = 5000;
        auto block = !scalar ? legion::render_music_mmx(tables, voices, ticks, 4103)
                               : legion::render_music_scalar(tables, voices, ticks, 4103);
        std::optional<legion::StereoDelay> delay;
        std::optional<legion::ScalarDelay> scalar_delay;
        if (group) {
            voices = initial_voices;
            for (auto& voice : voices) voice.channel.group ^= 1;
            ticks = 37;
            if (group >= 3) {
                const std::array<legion::DelayTap, 6> taps{{{1,25},{2,30},{4,27},{7,14},{9,19},{17,8}}};
                if (scalar) scalar_delay.emplace(44000, 71, 8250, taps).position = 32760;
                else delay.emplace(44000, 71, 11000, taps).position = 32760;
            }
            if (scalar)
                legion::render_effects_scalar(tables, voices, ticks, 113, group % 2 == 0, block,
                                               scalar_delay ? &*scalar_delay : nullptr);
            else
                legion::render_effects_mmx(tables, voices, ticks, 113, group % 2 == 0,
                                           block, delay ? &*delay : nullptr);
        }
        block_case = test;
        for (unsigned i = 0; i < block.size(); ++i) check(block[i], byte(), "block PCM", i);
        check(ticks, signed_word(), "remaining tick", 0);
        for (unsigned i = 0; i < voices.size(); ++i) {
            check(voices[i].cursor, word(), "cursor", i);
            check(voices[i].phase, byte(), "phase", i);
            check(voices[i].channel.mask1, byte(), "active", i);
        }
        if (delay || scalar_delay) {
            const legion::MixerDelay& state = delay ? static_cast<const legion::MixerDelay&>(*delay)
                                                    : static_cast<const legion::MixerDelay&>(*scalar_delay);
            check(state.position, word(), "delay position", test);
            check(delay ? std::uint16_t(delay->previous) * 65537u : std::uint32_t(scalar_delay->previous),
                  word(), "delay history", test);
            for (unsigned i = 0; i < 4103; ++i)
                check(state.ring[(32760 + i) & 32767], signed_word(), "delay ring", i);
        }
    }
    for (unsigned mode = 0; mode < 4; ++mode) {
        legion::MixerTables tables(app, mode);
        std::array<std::uint8_t, 5 * 1024> preceding{};
        for (unsigned j = 0; j < 1024; j += 4) {
            preceding[j] = 0x45;
            preceding[j+1] = 0x23;
            preceding[j+2] = 1;
        }
        tables.preceding = preceding;
        block_case = mode;
        for (unsigned i = 0; i < mixes.size(); ++i) {
            auto [flags, left, right, phase, fraction, whole, length, start, output] = mixes[i];
            if ((mode & 1) && i == 16) {
                left = 251;
                right = 26;
            }
            std::array<std::uint32_t, 72> buffer;
            for (unsigned j = 0; j < buffer.size(); ++j) buffer[j] = 0x0e00ffffu + 0x100103u * j;
            legion::mix_scalar(tables, buffer, 0, length, samples, phase, whole * 256 + fraction,
                               {flags, left, right, 0});
            for (auto value : buffer) check(value, word(), "scalar accumulator", i);
            auto active = std::span(buffer).first(length * (1 + (mode & 1)));
            for (auto value : legion::convert_scalar(tables, active)) check(value, byte(), "scalar PCM", i);
        }
    }
    if (input.peek() != EOF) throw std::runtime_error("Extra mixer trace data");
    std::cout << "Matched both mixer tables, " << count << " volume updates and "
              << cases << " sample dispatches, 256 MMX and 1024 scalar mixes and 120 music/effect blocks of 4103 frames\n";
    return 0;
}
