#include "tracker.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace legion {
using Byte = std::uint8_t;
using Word = std::uint16_t;

XmTracker::XmTracker(const std::filesystem::path& app, const XmModule& song, unsigned hz, bool start, Byte mode)
    : module(song), rate(hz), tables(app, mode), voices(song.channels), channels(song.channels) {
    if (song.flags != 2) throw std::runtime_error("Unported tracker mode at 0x48849e");
    if (!rate || rate > 65535) throw std::runtime_error("Invalid tracker rate");
    std::ifstream exe(find_file(app, "legion.exe"), std::ios::binary);
    auto read = [&](unsigned address, auto& words) {
        exe.seekg(address - 0x402400);
        for (auto& word : words) {
            int lo = exe.get();
            int hi = exe.get();
            if (!exe) throw std::runtime_error("Missing XM lookup tables");
            word = lo | hi << 8;
        }
    };
    read(0x4c739a, pitch);
    read(0x4c71d8, arpeggio);
    read(0x4c7298, sine);
    if (start && player.start(module, voices)) throw std::runtime_error("XM start failed at 0x489648");
}

// 0x489696, selector 1. The next row boundary increments this byte.
unsigned XmTracker::select_order(Byte requested) {
    if (requested >= 253) requested += 2 + order;
    if (requested > module.last_order) return 16;
    row_mask = 0;
    order = requested - 1;
    field_4c7c19 = 0;
    return 0;
}

void XmTracker::set_tempo(Byte value) {
    if (!value) throw std::runtime_error("Zero tempo at 0x488641");
    tempo = value;
    tick_size = rate * 5 / (2 * tempo);
}

// 0x487256. SHR then ADC rounds the quarter-period index before lookup.
void XmTracker::update_pitch(unsigned i) {
    auto& s = channels[i];
    if (!s.period) return;
    const unsigned shift = (21 - s.period / 3072) & 31;
    const auto denominator = pitch[(s.period % 3072 + 2) >> 2];
    if (!denominator) throw std::runtime_error("Zero pitch divisor at 0x487296");
    const std::uint32_t hz = (std::uint64_t(s.frequency) << shift) / denominator;
    auto& c = voices[i].channel;
    c.whole = hz / rate;
    s.fraction = ((hz % rate) << 16) / rate;
    c.fraction = s.fraction >> 8;
}

static void reset_envelopes(XmChannel& s) {
    s.volume.value = s.fade = 0x4000;
    s.pan.value = 0x2000;
    s.volume.point = s.pan.point = 0;
    s.volume.time = s.pan.time = 0;
}

// 0x487695 and delayed trigger 0x487f81.
void XmTracker::trigger(unsigned i, bool delayed) {
    auto& s = channels[i];
    auto& v = voices[i];
    if (s.instrument >= module.instruments.size()) return;
    const auto& ins = module.instruments[s.instrument];
    auto index = ins.record[37 + s.note];
    if (index >= ins.samples.size()) return;
    s.sample = index;
    const auto& sample = ins.samples[index];
    if (!delayed) v.channel.mask1 = 0;
    if (sample.pcm.empty()) return;
    v.samples = sample.pcm;
    v.loop = sample.loop_start();
    v.end = sample.length();
    v.cursor = v.phase = 0;
    s.frequency = sample.rate();
    v.channel.flags = sample.header[38];
    if (!delayed && (v.channel.flags & 32)) v.channel.pan = sample.header[36];
    v.channel.mask1 = 255;
    s.angle = 0;
    if (!delayed) reset_envelopes(s);
    update_pitch(i);
    if (delayed) s.command = s.parameter = 0;
}

// 0x48754b, selected by bit 1 of 0x54931e.
void XmTracker::read_row() {
    for (unsigned i = 0; i < channels.size(); ++i) {
        auto& s = channels[i];
        s.command = s.parameter = 0;
        s.period = s.base;
        update_pitch(i);
    }
    row += skip;
    if (!pattern) { skip = 1; return; }
    auto get = [&]() { return pattern->at(cursor++); };
    while (skip > 1) {
        while (auto tag = get()) cursor += ((tag >> 5) & 3) + ((tag >> 6) & 2);
        --skip;
    }
    while (auto tag = get()) {
        const unsigned i = tag & 31;
        auto& s = channels.at(i);
        auto& c = voices[i].channel;
        if (tag & 128) {
            s.parameter = get();
            s.command = get();
        }
        if (tag & 64) {
            const Byte instrument = get(), note = get();
            if (instrument && instrument <= 128) {
                s.instrument = instrument - 1;
                reset_envelopes(s);
            }
            if (note && note <= 128) {
                s.note = note - 1;
                if (s.note != 127) {
                    const Word period = 0x7800 - s.note * 256;
                    if (s.command == 3 || s.command == 5) s.target = period;
                    else {
                        s.period = s.base = period;
                        if (s.command != 14 || (s.parameter >> 4) != 13) trigger(i, false);
                    }
                }
            }
            if (instrument && s.instrument < module.instruments.size()) {
                const auto& ins = module.instruments[s.instrument];
                auto sample = ins.record[37 + s.note];
                if (sample < ins.samples.size()) c.level = ins.samples[sample].header[37];
                else if (ins.samples.empty() && !sample && ins.empty_volume) c.level = *ins.empty_volume;
                else throw std::runtime_error("Unknown instrument heap byte at 0x4877e3, instrument " +
                                              std::to_string(s.instrument + 1) +
                                              " sample " + std::to_string(sample) +
                                              " at row " + std::to_string(row));
            }
        }
        if (tag & 32) c.level = get();
    }
}

// 0x48781b dispatches through 0x4c7148, then 0x4c7188 for extended commands.
void XmTracker::command(unsigned i) {
    auto& s = channels[i];
    auto& v = voices[i];
    auto& c = v.channel;
    const Byte p = s.parameter, lo = p & 15, hi = p >> 4, elapsed = speed - countdown;
    if (!s.command && !p) return;
    auto clear = [&] { s.command = s.parameter = 0; };
    auto slide = [&](bool up, unsigned distance) {
        const Word limit = up ? s.period - 0x1c5 : 0xff00 - s.period;
        const auto step = std::min<unsigned>(distance, limit);
        s.base = s.period = up ? s.period - step : s.period + step;
        update_pitch(i);
    };
    switch (s.command) {
    case 0:
        if (elapsed) {
            const unsigned n = elapsed % 3;
            s.period = (unsigned(s.base) * arpeggio[n == 1 ? hi : n == 2 ? lo : 0]) >> 15;
            update_pitch(i);
        }
        break;
    case 1: case 2:
        if (elapsed) slide(s.command == 1, p * 16);
        break;
    case 3:
        if (p) s.slide = p;
        if (elapsed) {
            int delta = int(s.target) - s.period;
            int step = s.slide * 16;
            if (delta >= -step && delta <= step) clear();
            s.base = s.period = s.period + std::clamp(delta, -step, step);
            update_pitch(i);
        }
        break;
    case 4:
        if (lo) s.vibrato = (s.vibrato & 240) | lo;
        if (hi) s.vibrato = (s.vibrato & 15) | (hi << 4);
        if (elapsed) {
            s.angle = (s.angle + (s.vibrato >> 4)) & 63;
            s.period = s.base + ((std::int16_t(sine[s.angle]) * (s.vibrato & 15)) >> 3);
            update_pitch(i);
        }
        break;
    case 8:
        c.pan = p <= 128 ? (p+1)/2 : p < 132 ? (p-3)/2 : p <= 196 ? p-4 : 160;
        break;
    case 9:
        if (p) s.offset = p;
        v.cursor = std::min(unsigned(s.offset) * 256, v.end - 1);
        v.phase = 0;
        clear();
        break;
    case 10:
        if (elapsed) c.level = std::clamp(int(c.level) + (hi ? hi : -lo), 0, 64);
        break;
    case 11:
        if (p <= module.last_order) { order = p - 1; row_mask = 0; }
        clear();
        break;
    case 12:
        c.level = std::min<unsigned>(64, p);
        clear();
        break;
    case 13:
        skip = hi * 10 + lo + 1;
        row_mask = 0;
        clear();
        break;
    case 14:
        switch (hi) {
        case 0: case 15: break;
        case 1: case 2: if (!elapsed) slide(hi == 1, lo * 16); break;
        case 8: c.pan = lo * 4 + 2; break;
        case 9: if (lo && elapsed % lo == 0) v.cursor = v.phase = 0; break;
        case 10: if (!elapsed) c.level = std::min<int>(64, c.level + lo); break;
        case 11: if (!elapsed) c.level = std::max<int>(0, c.level - lo); break;
        case 12: if (lo < elapsed) c.level = 0; break;
        case 13: if (elapsed >= lo) trigger(i, true); break;
        case 14: delay = lo; clear(); break;
        default: throw std::runtime_error("Unported extended command at 0x487ca0");
        }
        break;
    case 15:
        if (!p) player.playing = false;
        else if (p <= 32) speed = countdown = p;
        else set_tempo(p);
        clear();
        break;
    default: throw std::runtime_error("Unported command at 0x487858");
    }
}

// 0x488062. Both envelopes add their signed 8.8 increment on the point tick.
void XmEnvelope::advance(const XmInstrument& ins, bool pan, bool released) {
    auto field = [&](unsigned offset) { return (ins.record[offset] >> (pan ? 4 : 0)) & 15; };
    const int flags = field(134);
    if (!(flags & 1)) return;
    auto offset = [&] { return (pan ? 175 : 139) + point * 3; };
    // Only eight pan points fit in INST. Larger indices spill into
    // the fade word and the following inline sample records.
    auto byte = [&](unsigned n) {
        if (n < ins.record.size()) return ins.record[n];
        n -= ins.record.size();
        if (n / 64 >= ins.samples.size() || n % 64 >= 56)
            throw std::runtime_error("Unknown envelope data at 0x48819e");
        return ins.samples[n / 64].header[n % 64];
    };
    auto word = [&](unsigned n) { return Word(byte(n) | byte(n+1) << 8); };
    if (time >= word(offset())) {
        if ((flags & 4) && point == field(138)) {
            point = field(137);
            time = word(offset());
        }
        if ((flags & 2) && !released && point == field(136)) return;
        if (point >= field(135)) return;
        const auto n = offset();
        value = byte(n + 2) << 8;
        const auto delta = std::int16_t((int(byte(n+5)) - byte(n+2)) * 256);
        const auto length = std::int16_t(word(n + 3) - word(n));
        step = length ? delta / length : delta;
        ++point;
    }
    value += step;
    ++time;
}

// 0x48848a. Installed XM modules start with repeat enabled.
Word XmTracker::advance() {
    ++ticks;
    if (player.playing && !--countdown) {
        countdown = speed;
        if (std::int8_t(--delay) < 0) {
            ++delay;
            if (!((row - last_row) & row_mask)) {
                row = row_mask = 255;
                for (unsigned attempts = 0;; ++attempts) {
                    if (attempts > 256) throw std::runtime_error("Cyclic order markers at 0x48865b");
                    if (order == 255 || order >= module.last_order) {
                        speed = countdown = module.speed;
                        set_tempo(module.tempo);
                        order = 255;
                    }
                    auto index = module.orders[++order];
                    if (index == 254) continue;
                    if (index == 255) { order = 255; continue; }
                    pattern = index < module.patterns.size() ? &module.patterns[index] : nullptr;
                    last_row = pattern ? pattern->at(0) : 63;
                    cursor = pattern ? 1 : 0;
                    break;
                }
            }
            read_row();
        }
    }
    if (player.playing)
        for (unsigned i = 0; i < channels.size(); ++i) command(i);
    volumes.advance();
    for (unsigned i = 0; i < channels.size(); ++i) {
        auto& s = channels[i];
        auto& c = voices[i].channel;
        if (s.instrument < module.instruments.size()) {
            const auto& ins = module.instruments[s.instrument];
            bool released = s.note == 127;
            s.volume.advance(ins, false, released);
            s.pan.advance(ins, true, released);
            if (released) {
                if (!(ins.record[134] & 1)) s.volume.value = 0;
                s.fade -= ins.record[199] | ins.record[200] << 8;
                if (std::int16_t(s.fade) < 0) s.fade = 0;
            }
        }
        c.master = volumes.channels[i].master;
        c.gain1 = s.volume.value >> 8;
        c.gain2 = s.fade >> 8;
        c.envelope = s.pan.value >> 8;
    }
    return tick_size;
}

std::vector<Byte> XmTracker::render(Word frames, Mixer mixer, std::span<MixerVoice> reserved) {
    auto next_tick = [&] {
        const auto length = advance();
        // 0x48833d updates all masters at the tick boundary, before
        // either group is mixed. The sample start tick selects the ramp.
        for (auto& voice : reserved)
            voice.channel.master = volumes.ramps[voice.channel.group != 0].current >> 1;
        return length;
    };
    const auto render_block = mixer == Mixer::scalar ? render_music_scalar : render_music_mmx;
    return render_block(tables, voices, tick_left, frames, next_tick, reserved);
}
}
