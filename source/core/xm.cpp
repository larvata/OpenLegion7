#include "xm.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace legion {
namespace {
using Byte = std::uint8_t;
using Bytes = std::span<const Byte>;

Bytes take(Bytes& data, std::size_t count) {
    if (count > data.size()) throw std::runtime_error("Truncated XM data");
    auto result = data.first(count);
    data = data.subspan(count);
    return result;
}

unsigned get(Bytes data, unsigned offset, unsigned width = 2) {
    if (offset + width > data.size()) throw std::runtime_error("Truncated XM field");
    unsigned result = 0;
    for (unsigned i = 0; i < width; ++i) result |= unsigned(data[offset + i]) << (8 * i);
    return result;
}

void put(std::span<Byte> data, unsigned offset, unsigned value, unsigned width = 4) {
    for (unsigned i = 0; i < width; ++i) data[offset + i] = value >> (8 * i);
}

// 0x48c6fa and the uncompressed branch at 0x48cd78.
void cell(Bytes& data, Byte channel, XmModule& module, std::vector<Byte>& pattern) {
    auto next = [&] { return take(data, 1)[0]; };
    Byte mask = next();
    Byte note = 0, instrument = 0, volume = 0xd0, command = 0, parameter = 0;
    if (mask & 128) {
        if (mask & 1) note = next();
        if (mask & 2) instrument = next();
        if (mask & 4) volume = next();
        if (mask & 8) command = next();
        if (mask & 16) parameter = next();
    } else {
        note = mask;
        instrument = next();
        volume = next();
        command = next();
        parameter = next();
    }
    if (command == 8) parameter >>= 1;
    if (command == 0x1c || command == 0x22) command = 8;
    if (command == 0x14) note = 97;
    if (command > 15) command = parameter = 0;
    if (!command && !parameter) {
        const Byte low = volume & 15;
        switch (volume >> 4) {
        case 6: command = 10; parameter = low; break;
        case 7: command = 10; parameter = low << 4; break;
        case 8: command = 14; parameter = low | 0xb0; break;
        case 9: command = 14; parameter = low | 0xa0; break;
        case 10: command = 4; parameter = low << 4; break;
        case 11: command = 4; parameter = low; break;
        case 12: command = 14; parameter = low | 0x80; break;
        case 15: command = 3; parameter = low << 4; break;
        }
    }
    volume -= 16;
    if (note == 97) note = 128;
    else if (note > 97) note = 0;
    Byte tag = channel;
    if (command || parameter) tag |= 128;
    if (note || instrument) tag |= 64;
    if (volume <= 64) tag |= 32;
    if (tag == channel) return;
    module.channels = std::max(module.channels, Byte(channel + 1));
    pattern.push_back(tag);
    if (tag & 128) {
        pattern.push_back(parameter);
        pattern.push_back(command);
    }
    if (tag & 64) {
        pattern.push_back(instrument);
        pattern.push_back(note);
    }
    if (tag & 32) pattern.push_back(volume);
}

// The pitch table is embedded as MOV immediates at 0x48bde0–0x48c528.
using Pitches = std::array<unsigned, 192>;
Pitches pitches(const std::filesystem::path& app) {
    std::ifstream file(find_file(app, "legion.exe"), std::ios::binary);
    file.seekg(0x8b1e0);
    std::array<Byte, 0x749> code{};
    if (!file.read(reinterpret_cast<char*>(code.data()), code.size()))
        throw std::runtime_error("Missing XM pitch table");
    Bytes p = code;
    Pitches table{};
    for (auto& value : table) {
        if (p.front() == 0x6a) take(p, 2);
        auto op = take(p, 2);
        if (op[0] != 0xc7 || (op[1] != 0x85 && op[1] != 0x45))
            throw std::runtime_error("Unexpected XM pitch instruction");
        take(p, op[1] == 0x85 ? 4 : 1);
        value = get(take(p, 4), 0, 4);
    }
    return table;
}

// 0x48c8ff. The 239-byte header scratch survives short instrument headers.
XmInstrument instrument(Bytes& file, unsigned index, const Pitches& table, std::array<Byte,239>& h) {
    auto header = take(file, get(file, 0, 4));
    if (header.size() < 29) throw std::runtime_error("Invalid XM instrument");
    std::copy_n(header.begin() + 4, std::min(h.size(), header.size() - 4), h.begin());
    XmInstrument result;
    auto& r = result.record;
    unsigned count = get(h, 23);
    put(r, 0, 0x54534e49);
    put(r, 4, 193 + 64 * count);
    r[8] = index;
    std::copy_n(h.begin(), 22, r.begin() + 9);
    if (!count) return result;
    std::copy_n(h.begin() + 29, 96, r.begin() + 37);
    for (unsigned i = 0; i < 20; ++i)
        std::copy_n(h.begin() + 125 + i * 4, 3, r.begin() + 139 + i * 3);
    r[133] = count;
    r[134] = (h[229] & 15) | (h[230] << 4);
    r[135] = ((h[221] & 15) - 1) | ((h[222] + 15) << 4);
    for (unsigned i = 0; i < 3; ++i) r[136+i] = (h[223+i] & 15) | (h[226+i] << 4);
    put(r, 199, get(h, 235) >> 2, 2);
    if (get(h, 25, 4) != 40) throw std::runtime_error("Unsupported XM sample header");
    result.samples.resize(count);
    for (auto& sample : result.samples) {
        auto src = take(file, 40);
        auto& dest = sample.header;
        std::copy_n(src.begin() + 18, 22, dest.begin() + 8);
        if (!get(src, 0, 4)) continue;
        dest[0x25] = src[12];
        const int pitch = 95 + std::int8_t(src[16]);
        if (pitch < 0 || pitch + 2 >= int(table.size())) throw std::runtime_error("XM pitch index");
        unsigned base = table[pitch];
        unsigned fine = 128 + std::int8_t(src[13]);
        put(dest, 0x34, base + (((table[pitch+2] - base) * fine) >> 8));
        dest[0x26] = 0x21 | ((src[14] & 3) << 3) | ((src[14] >> 2) & 4);
        if (dest[0x26] & 16) dest[0x26] |= 8;
        dest[0x24] = src[15] >> 2;
        auto start = get(src, 4, 4);
        put(dest, 0x28, get(src, 0, 4) >> sample.wide());
        put(dest, 0x2c, start >> sample.wide());
        put(dest, 0x30, (start + get(src, 8, 4)) >> sample.wide());
    }
    for (auto& sample : result.samples)
        sample.unpack(take(file, std::size_t(sample.length()) << sample.wide()));
    return result;
}
}

XmModule load_xm(const std::filesystem::path& app, std::string_view folder, std::string_view name) {
    auto path = find_file(find_file(app, folder), name);
    std::ifstream stream(path, std::ios::binary);
    std::vector<Byte> bytes(std::filesystem::file_size(path));
    if (!stream.read(reinterpret_cast<char*>(bytes.data()), bytes.size()))
        throw std::runtime_error("Cannot read XM file");
    Bytes file = bytes;
    auto prefix = take(file, 60);
    if (!std::equal(prefix.begin(), prefix.begin() + 17, "Extended Module: ") ||
        get(prefix, 58) != 0x104) throw std::runtime_error("Unsupported XM at 0x48c5ac");
    auto header = take(file, get(file, 0, 4));
    if (header.size() < 276 || get(header, 8) > 32) throw std::runtime_error("Invalid XM header");
    XmModule module;
    std::copy_n(prefix.begin() + 17, 20, module.title.begin());
    module.last_order = header[4] - 1;
    module.flags = (header[14] ^ 1) | 2;
    module.speed = header[16];
    module.tempo = header[18];
    std::copy_n(header.begin() + 20, 256, module.orders.begin());
    std::vector<Byte> scratch(0xc000);
    module.patterns.resize(get(header, 10));
    for (auto& pattern : module.patterns) {
        auto ph = take(file, get(file, 0, 4));
        auto rows = get(ph, 5);
        auto packed = take(file, get(ph, 7));
        if (packed.size() > scratch.size() || !rows || rows > 256)
            throw std::runtime_error("Invalid XM pattern");
        // 0x48c6cf leaves previous bytes in place on zero-length reads.
        std::copy(packed.begin(), packed.end(), scratch.begin());
        Bytes data = scratch;
        pattern.push_back(rows - 1);
        for (unsigned row = 0; row < rows; ++row) {
            for (unsigned c = 0; c < get(header, 8); ++c) cell(data, c, module, pattern);
            pattern.push_back(0);
        }
    }
    if (!module.channels) module.channels = 1;
    const auto table = pitches(app);
    std::array<Byte,239> h{};
    for (unsigned i = 0; i < get(header, 12); ++i)
        module.instruments.push_back(instrument(file, i, table, h));
    // 0x4877e3 can consult sample zero of a sample-less instrument.
    // With the probe's fresh arena the 201-byte allocation rounds up
    // to 208, then a 16-byte header precedes the following instrument.
    // The byte at +238 therefore aliases +14 of that record.
    for (std::size_t i = 0; i < module.instruments.size(); ++i) {
        auto& ins = module.instruments[i];
        if (ins.samples.empty())
            ins.empty_volume = i + 1 < module.instruments.size()
                ? module.instruments[i + 1].record[238 - 208 - 16] : 0;
    }
    return module;
}

// 0x489648 and 0x4897c1. Supply the channel span after the effect slots.
unsigned XmPlayback::start(const XmModule& module, std::span<MixerVoice> music) {
    if (!module.channels) return 3;
    if (music.size() < module.channels) throw std::runtime_error("Insufficient XM channels");
    playing = true;
    for (auto& v : music.first(module.channels)) {
        v.channel.pan = 0;
        v.channel.mask2 = 255;
    }
    return 0;
}

unsigned XmPlayback::stop(const XmModule& module, std::span<MixerVoice> music) {
    if (!module.channels) return 3;
    if (music.size() < module.channels) throw std::runtime_error("Insufficient XM channels");
    playing = false;
    for (auto& v : music.first(module.channels)) v.channel.mask2 = 0;
    return 0;
}
}
