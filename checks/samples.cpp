#include "wave_output.hpp"
#include "direct_audio.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int verify_samples(const char* reference, const char* app) {
    std::ifstream input(reference, std::ios::binary);
    std::array<std::string, 105> names;
    for (auto& name : names)
        if (!std::getline(input, name, '\0')) throw std::runtime_error("Missing sample name");
    legion::SampleBank bank;
    unsigned index = 0, rejected = 0;
    for (const auto& name : names) {
        auto slot = bank.load(app, name);
        ++index;
        const auto& sample = bank.at(slot);
        if (input.get() != int(!sample)) throw std::runtime_error(name + " load result differs");
        if (input.get() != int(sample.has_value())) throw std::runtime_error(name + " pointer differs");
        if (input.get() != int(slot)) throw std::runtime_error(name + " sample slot differs");
        if (!sample) {
            ++rejected;
            continue;
        }
        auto compare = [&](const auto& bytes, const char* field) {
            for (unsigned i = 0; i < bytes.size(); ++i)
                if (bytes[i] != input.get())
                    throw std::runtime_error(name + " " + field + " mismatch at " + std::to_string(i));
        };
        compare(sample->header, "header");
        std::uint32_t allocation{};
        for (unsigned shift = 0; shift < 32; shift += 8)
            allocation |= std::uint32_t(input.get()) << shift;
        if (allocation != sample->pcm.size()) throw std::runtime_error(name + " allocation differs");
        compare(sample->pcm, "pcm");
    }
    legion::Effects effects(app);
    auto read = [&](unsigned count) {
        unsigned value = 0;
        for (unsigned i = 0; i < count; ++i) {
            int byte = input.get();
            if (byte == EOF) throw std::runtime_error("Missing playback trace");
            value |= unsigned(byte) << (8 * i);
        }
        return value;
    };
    if (read(4) != effects.rate || read(2) || read(2) != effects.tick_size ||
        read(1) != effects.tables.format) throw std::runtime_error("Mixer setup differs");
    auto sample = [&](const char* name) -> const legion::Sample& {
        return bank.at(1 + (std::find(names.begin(), names.end(), name) - names.begin())).value();
    };
    auto compare_playback = [&](unsigned count, unsigned frames) {
        for (unsigned i = 0; i < count; ++i) {
            auto& c = effects.voices[i].channel;
            std::array<unsigned char, 80> record{};
            for (auto& byte : record) byte = read(1);
            if (record[23] != c.fraction || record[24] != c.whole || record[25] != c.pan ||
                record[26] != c.level || record[36] != c.flags || record[53] != c.master ||
                record[57] != c.mask1 || record[58] != c.mask2 || record[76] != c.group)
                throw std::runtime_error("Effect slot differs at " + std::to_string(i));
        }
        auto pcm = effects.render(frames);
        for (unsigned i = 0; i < pcm.size(); ++i)
            if (read(1) != pcm[i])
                throw std::runtime_error("Effect PCM differs at byte " + std::to_string(i));
    };
    auto& click = sample("opclick.wav");
    effects.menu_click(click, 1);
    compare_playback(2, 18000);
    for (unsigned tick = 2; tick <= 5; ++tick) effects.menu_click(click, tick);
    effects.play(sample("ok.smp"), 6, 0, 255, 0xffffffff, 255);
    compare_playback(8, 4097);
    unsigned scenario = 0;
    for (auto options : {legion::audio_options(app), legion::AudioOptions{21, 117, 22050, 3},
                         legion::AudioOptions{21, 117, 11025, 3}}) {
        legion::WaveOutput wave(app, options);
        if (++scenario == 3) wave.effects.menu_click(click, wave.tick);
        for (unsigned i = 0; i < 10; ++i) {
            wave.update(22051 + i * 22050);
            if (read(4) != wave.effects_cursor || read(4) != wave.music_cursor ||
                read(2) != wave.tick_left || read(2) != wave.effects.tick_size)
                throw std::runtime_error("Wave cursor mismatch at callback " + std::to_string(i));
            if (read(4) != wave.tick || read(1) != wave.effects.voices[0].channel.master)
                throw std::runtime_error("Wave tick mismatch at callback " + std::to_string(i));
            for (unsigned j = 0; j < wave.ring.size(); ++j)
                if (read(1) != wave.ring[j])
                    throw std::runtime_error("Wave ring mismatch at callback " + std::to_string(i) +
                                             " byte " + std::to_string(j));
            if (!i) wave.effects.menu_click(click, wave.tick);
        }
    }
    using Op = legion::WaveOperation;
    auto descriptor = [](const legion::WaveFormat& f, const auto& check) {
        check(1, 2, "PCM");
        check(f.channels, 2, "channels");
        check(f.rate, 4, "sample rate");
        check(f.bytes_per_second, 4, "byte rate");
        check(f.stride, 2, "alignment");
        check(f.bits, 2, "bits");
        check(0, 2, "extension");
    };
    unsigned formats = 0, callbacks = 0;
    auto format_case = [&](unsigned rate, unsigned mode, unsigned reject, bool fail_open = false) {
        ++formats;
        auto check = [&](unsigned value, unsigned width, const char* field) {
            const auto expected = read(width);
            if (value != expected)
                throw std::runtime_error("Wave case " + std::to_string(formats) + " " + field +
                    " expected " + std::to_string(expected) + " got " + std::to_string(value));
        };
        const legion::AudioOptions options{128, 128, rate, mode};
        auto device = legion::select_wave_device(options, [&](const auto& f, Op op) {
            check(op == Op::query ? 9 : 0, 4, "open flags");
            descriptor(f, check);
            if (op == Op::open) return !fail_open;
            if (!reject) return true;
            --reject;
            return false;
        });
        check(device.error, 4, "result");
        check(device.rate, 4, "mixer rate");
        check(device.mode, 1, "mixer mode");
        if (device.error) return;
        legion::WaveOutput wave(app, options, device);
        check(wave.effects_cursor, 4, "effects start");
        check(wave.music_cursor, 4, "music start");
        check(wave.ring.size(), 4, "ring size");
        descriptor(device.format, check);
        auto compare_ring = [&] {
            for (unsigned j = 0; j < wave.ring.size(); ++j)
                if (read(1) != wave.ring[j])
                    throw std::runtime_error("Wave case " + std::to_string(formats) +
                        " ring byte " + std::to_string(j) + " callback " + std::to_string(callbacks));
        };
        compare_ring();
        for (unsigned i = 0; i < 3; ++i) {
            const auto step = device.format.bytes_per_second / 8;
            wave.update(1 + step * (i == 2 ? 9 : i + 1));
            ++callbacks;
            check(wave.effects_cursor, 4, "effects cursor");
            check(wave.music_cursor, 4, "music cursor");
            check(wave.tick_left, 2, "remaining tick");
            check(wave.effects.tick_size, 2, "tick size");
            check(wave.tick, 4, "tick");
            check(wave.effects.voices[0].channel.master, 1, "volume");
            compare_ring();
            if (!i) {
                wave.effects.menu_click(click, wave.tick);
                wave.effects.play(sample("ok.smp"), wave.tick, 0, 255, 0xffffffff, 255);
            }
        }
    };
    for (unsigned n = 0; n <= 12; ++n) format_case(44000, 3, n);
    for (unsigned rate : {44000, 22050, 11025})
        for (unsigned mode = 0; mode < 8; ++mode) format_case(rate, mode, 0);
    format_case(11025, 3, 3);
    format_case(11025, 3, 4);
    format_case(44000, 3, 2, true);
    for (unsigned rate : {33074, 33075, 4000}) format_case(rate, 3, 0);
    for (unsigned test = 0; test <= 13; ++test) {
        auto check = [&](unsigned value, unsigned width, const char* field) {
            const auto expected = read(width);
            if (value != expected)
                throw std::runtime_error("DirectSound case " + std::to_string(test) + " " + field +
                    " expected " + std::to_string(expected) + " got " + std::to_string(value));
        };
        ScriptedAudio direct(test, [&](unsigned id) { check(id, 1, "device operation"); });
        const legion::AudioOptions options{128, 128, 44000, test == 10 || test == 11 ? 0u : 3u};
        unsigned rejected_queries = test == 13 ? 1 : 0;
        const unsigned channels = test == 9 || test == 11 ? 0 : test == 12 ? 65 : 8;
        auto device = legion::select_wave_device(options, [&](const auto& f, Op op) {
            if (op == Op::reset || op == Op::close) {
                check(op == Op::reset ? 17 : 18, 1, "wave cleanup");
                return true;
            }
            check(op == Op::query ? 9 : 0, 4, "open flags");
            descriptor(f, check);
            if (op == Op::open) return test != 11;
            if (!rejected_queries) return true;
            --rejected_queries;
            return false;
        }, test ? &direct : nullptr, channels);
        check(device.error, 4, "result");
        check(device.rate, 4, "rate");
        check(device.mode, 1, "mode");
        check(device.error ? 0 : device.direct ? 0x486294 : 0x4864f7, 4, "timer");
        check(device.error ? 0 : device.direct ? 0x4c7120 : 0x4c70f8, 4, "driver");
        if (device.error) {
            check(0, 4, "inactive effects");
            check(0, 4, "inactive music");
            continue;
        }
        legion::WaveOutput wave(app, options, device);
        check(wave.effects_cursor, 4, "effects start");
        check(wave.music_cursor, 4, "music start");
        if (!device.direct) continue;
        direct.output = &wave;
        std::fill(wave.ring.begin(), wave.ring.end(), 0x5a);
        for (; direct.tick < 5; ++direct.tick) {
            direct.locks = 0;
            wave.update_direct();
            check(wave.effects_cursor, 4, "effects cursor");
            check(wave.music_cursor, 4, "music cursor");
            check(wave.tick_left, 2, "remaining tick");
            check(wave.effects.tick_size, 2, "tick size");
            check(wave.tick, 4, "tick");
            check(wave.callback_busy(), 4, "busy");
            for (auto value : wave.ring) check(value, 1, "working buffer");
            for (auto value : direct.buffer) check(value, 1, "device buffer");
            if (!direct.tick) wave.effects.menu_click(click, wave.tick);
        }
        wave.close_direct();
        check(wave.direct_active(), 4, "released device");
        check(0, 4, "driver cleared");
    }
    if (input.peek() != EOF) throw std::runtime_error("Unconsumed effect samples");
    std::cout << "Matched " << index - rejected << " sample records and " << rejected << " rejections, "
              << formats << " wave format cases and " << 30 + callbacks << " wave callbacks and 14 DirectSound cases\n";
    return 0;
}
