#include "xm.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int verify_xm(const char* reference, const char* app) {
    std::ifstream input(reference, std::ios::binary);
    std::array<std::string, 49> names;
    for (auto& name : names)
        if (!std::getline(input, name, '\0')) throw std::runtime_error("Missing XM name");
    unsigned patterns = 0, instruments = 0, samples = 0, empty = 0, nonzero = 0;
    for (const auto& name : names) {
        auto split = name.find('/');
        auto m = legion::load_xm(app, name.substr(0, split), name.substr(split + 1));
        auto check = [&](unsigned value, const char* field, unsigned i = 0) {
            int original = input.get();
            if (original != int(value))
                throw std::runtime_error(name + " " + field + " offset " + std::to_string(i) +
                    " original " + std::to_string(original) + " port " + std::to_string(value));
        };
        auto compare = [&](const auto& data, const char* field) {
            for (unsigned i = 0; i < data.size(); ++i) check(data[i], field, i);
        };
        auto size = [&](unsigned n) {
            for (unsigned i = 0; i < 4; ++i) check((n >> (8 * i)) & 255, "allocation", i);
        };
        compare(m.title, "title");
        check(m.last_order, "last order");
        check(m.speed, "speed");
        check(m.tempo, "tempo");
        check(0, "device");
        check(0, "playing");
        check(1, "repeat");
        check(m.flags, "flags");
        check(m.channels, "channels");
        compare(m.orders, "orders");
        for (const auto& pattern : m.patterns) {
            ++patterns;
            size(pattern.size());
            compare(pattern, "pattern");
        }
        for (auto& instrument : m.instruments) {
            ++instruments;
            compare(instrument.record, "instrument");
            if (instrument.samples.empty()) {
                ++empty;
                check(instrument.empty_volume.value(), "empty volume", instrument.record[8]);
                if (*instrument.empty_volume) ++nonzero;
            }
            for (auto& sample : instrument.samples) {
                ++samples;
                compare(sample.header, "sample");
                if (!sample.pcm.empty()) size(sample.pcm.size());
                compare(sample.pcm, "PCM");
            }
        }
        legion::XmPlayback player;
        std::array<legion::MixerVoice,64> voices{};
        for (auto& v : std::span(voices).first(8)) v.channel.mask2 = 255;
        auto music = std::span(voices).subspan(8);
        for (bool start : {true, false}) {
            if (start ? player.start(m, music) : player.stop(m, music))
                throw std::runtime_error("XM playback transition failed");
            check(player.playing, "playing");
            for (auto& v : voices) {
                check(v.channel.pan, "pan");
                check(v.channel.mask2, "mask");
            }
        }
    }
    if (input.peek() != EOF) throw std::runtime_error("Unconsumed XM reference");
    std::cout << "Matched 49 modules, " << patterns << " patterns, " << instruments
              << " instruments and " << samples << " samples, " << empty
              << " empty volumes (" << nonzero << " nonzero)\n";
    return 0;
}
