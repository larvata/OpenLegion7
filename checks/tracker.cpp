#include "tracker.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int verify_tracker(const char* reference, const char* app, legion::XmTracker::Mixer mixer, bool fresh) {
    std::ifstream input(reference, std::ios::binary);
    std::vector<std::string> names(fresh ? 1 : 49);
    for (auto& name : names)
        if (!std::getline(input, name, '\0')) throw std::runtime_error("Missing tracker name");
    // The probe reserves 0x200000..0x23ffff in zeroed multiboot memory.
    const std::vector<std::uint8_t> adjacent(0x40000 - 0x24800);
    std::vector<std::uint8_t> preceding;
    if (mixer == legion::XmTracker::Mixer::scalar) {
        preceding.resize(0x20000);
        if (!input.read(reinterpret_cast<char*>(preceding.data()), preceding.size()))
            throw std::runtime_error("Missing scalar gain memory");
    }
    unsigned frames = 0;
    for (auto& name : names) {
        auto split = name.find('/');
        auto m = legion::load_xm(app, name.substr(0,split), name.substr(split+1));
        for (auto& ins : m.instruments) {
            if (!ins.samples.empty()) continue;
            int byte = input.get();
            if (byte < 0) throw std::runtime_error("Missing heap input");
            if (fresh) {
                if (ins.empty_volume != byte)
                    throw std::runtime_error(name + " volume mismatch at 0x4877e3, instrument " +
                                             std::to_string(ins.record[8] + 1) +
                                             " original " + std::to_string(byte));
            } else ins.empty_volume = byte;
        }
        legion::XmTracker t(app, m, 44100);
        t.tables.adjacent = adjacent;
        t.tables.preceding = preceding;
        bool wrapped = false;
        unsigned previous_order = 0;
        for (unsigned block = 0; block < 122 || (!wrapped && t.player.playing); ++block) {
            auto check = [&](unsigned actual, unsigned expected, const std::string& field) {
                if (actual != expected)
                    throw std::runtime_error(name + " block " + std::to_string(block) + " " +
                        field + " port " + std::to_string(actual) + " original " + std::to_string(expected));
            };
            auto read = [&](unsigned width) {
                unsigned n = 0;
                for (unsigned i = 0; i < width; ++i) {
                    int b = input.get();
                    if (b == EOF) throw std::runtime_error("Missing tracker bytes");
                    n |= unsigned(b) << (8*i);
                }
                return n;
            };
            auto n = read(4);
            check(n, block >= 2 ? 16384 : block ? t.tick_size * t.countdown - 1 : 1, "frames");
            std::vector<std::uint8_t> pcm;
            try { pcm = t.render(n, mixer); }
            catch (const std::exception& e) {
                throw std::runtime_error(name + " block " + std::to_string(block) + " " + e.what());
            }
            frames += n;
            check(t.player.playing, read(1), "playing");
            for (auto value : {t.row, t.row_mask, t.tempo, t.speed, t.order, t.delay,
                               t.last_row, t.countdown, t.skip})
                check(value, read(1), "position");
            check(t.tick_left, read(2), "tick left");
            check(t.tick_size, read(2), "tick size");
            check(t.ticks, read(4), "ticks");
            // Bxx changes the order immediately but holds the previous
            // pattern until the next row. Guest allocations are 16-aligned
            // with a 16-byte prefix and an unshrunk 0xc101-byte reservation.
            if (!t.current_pattern()) throw std::runtime_error(name + " missing pattern");
            auto active = t.current_pattern() - m.patterns.data();
            const unsigned relative = t.cursor + (unsigned(active) - m.orders[t.order]) * 0xc120u;
            check(relative, read(4), "pattern cursor");
            if (block >= 2) {
                if (previous_order > t.order) wrapped = true;
                previous_order = t.order;
            }
            for (unsigned i = 0; block < 122 && i < m.channels; ++i) {
                auto& s = t.channels[i];
                auto& v = t.voices[i];
                auto& c = v.channel;
                std::array<unsigned,80> b{};
                for (auto& x : b) x = read(1);
                auto word = [&](unsigned p) { return b[p] | (b[p+1] << 8); };
                auto dword = [&](unsigned p) { return word(p) | (word(p+2) << 16); };
                auto field = [&](unsigned value, unsigned p, unsigned width = 1) {
                    check(value, width == 1 ? b[p] : width == 2 ? word(p) : dword(p),
                          "channel " + std::to_string(i) + " offset " + std::to_string(p));
                };
                check(v.loop, dword(8) - dword(4), "loop");
                check(v.end, dword(12) - dword(4), "end");
                check(v.cursor, dword(16) - dword(4), "cursor");
                field(v.phase,21); field(s.fraction,22,2); field(c.whole,24);
                field(c.pan,25); field(c.level,26); field(s.period,28,2); field(s.base,30,2);
                field(s.frequency,32,4); field(c.flags,36); field(s.instrument,37); field(s.sample,38);
                field(s.command,39); field(s.parameter,40); field(s.angle,41); field(s.vibrato,42);
                field(s.slide,49); field(s.target,50,2); field(s.offset,52); field(c.master,53);
                field(s.note,56); field(c.mask1,57); field(c.mask2,58);
                field(s.volume.value,60,2); field(s.volume.step,62,2); field(s.volume.time,64,2);
                field(s.volume.point,66); field(s.pan.point,67); field(s.pan.time,68,2);
                field(s.pan.step,70,2); field(s.pan.value,72,2); field(s.fade,74,2);
            }
            if (block >= 2) {
                std::uint32_t hash = 0x811c9dc5;
                for (unsigned i = 0; i < pcm.size(); i += 4) {
                    unsigned frame = pcm[i] | pcm[i+1] << 8 | pcm[i+2] << 16 | unsigned(pcm[i+3]) << 24;
                    hash = (hash ^ frame) * 16777619;
                }
                check(hash, read(4), "PCM hash");
                continue;
            }
            for (unsigned i = 0; i < pcm.size(); ++i) {
                auto byte = read(1);
                if (pcm[i] != byte) check(pcm[i], byte, "PCM byte " + std::to_string(i));
            }
        }
    }
    if (input.peek() != EOF) throw std::runtime_error("Unconsumed tracker reference");
    std::cout << "Matched " << frames << " stereo frames across " << names.size() << " XM module(s)\n";
    return 0;
}
