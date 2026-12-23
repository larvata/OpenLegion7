#include "screen_capture.hpp"
#include "crt_format.hpp"
#include "files.hpp"
#include "mission_step.hpp"
#include <algorithm>
#include <fstream>

namespace legion {
namespace {
using Byte = std::uint8_t;

std::filesystem::path output_path(const MissionStep& step, std::string_view format, bool raw) {
    if (!step.app) throw std::runtime_error("Missing capture directory at 0x41befb");
    std::array<Byte, 32> name{};
    const CrtArg args[]{std::uint32_t(std::int16_t(step.capture.number))};
    const auto size = crt_sprintf(name, format, args);
    const std::string leaf(name.begin(), name.begin() + size);
    const auto dir = raw ? find_file(*step.app, "data") : *step.app;
    return lookup_file(dir, leaf).value_or(dir / leaf);
}

void write(std::ostream& file, std::span<const Byte> data) {
    file.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
}

// 0x497250 -> 0x49a9f0. The first row begins at +0x96000, not +0x95b00.
void bitmap(std::ostream& out, const StepContext& c) {
    write(out, c.world.tables.bitmap_header.bytes);
    if (!c.display.back) throw std::runtime_error("No surface at 0x49aa40");
    std::array<Byte, 640*3> row;
    for (int y = 480; y > 0; --y) {
        const auto* pixels = y == 480 ? c.step.capture.following.data() : c.display.back->data() + y*640;
        for (int x = 0; x < 640; ++x) {
            const auto p = pixels[x];
            row[x*3] = Byte((p & 31) << 3);
            row[x*3+1] = Byte(((p >> 5) & 63) << 2);
            row[x*3+2] = Byte((p >> 11) << 3);
        }
        write(out, row);
    }
}

// 0x470a30, 0x470bd0, 0x470c70, 0x470cf0. The clear and end codes
// occupy slots in both the prefix table and the open-addressed hash.
struct Dictionary {
    static constexpr unsigned empty = 0xffff;
    std::array<unsigned, 0x26f5> hash;
    std::array<unsigned, 4096> parent;
    std::array<Byte, 4096> tail;
    unsigned count{};

    unsigned slot(unsigned prefix, Byte value, bool lookup) const {
        unsigned i = ((unsigned(value) << 8) ^ prefix) % 0x26f5;
        while (hash[i] != empty) {
            if (lookup && parent[hash[i]] == prefix && tail[hash[i]] == value) break;
            i = (i + 0x7f7) % 0x26f5;
        }
        return i;
    }
    unsigned find(unsigned prefix, Byte value) const {
        return prefix == empty ? value : hash[slot(prefix, value, true)];
    }
    unsigned add(unsigned prefix, Byte value) {
        if (count >= 4096) return empty;
        hash[slot(prefix, value, false)] = count;
        parent[count] = prefix;
        tail[count] = value;
        return count++;
    }
    void reset() {
        hash.fill(empty);
        count = 0;
        for (unsigned i = 0; i < 258; ++i) add(empty, Byte(i));
    }
};

// 0x4708e0, least significant bit first, in blocks of up to 255 bytes.
struct Codes {
    std::ostream& out;
    std::array<Byte, 255> block{};
    unsigned bits{};

    void flush() {
        const auto size = (bits + 7) / 8;
        if (size) {
            out.put(char(size));
            write(out, std::span(block).first(size));
        }
        bits = 0;
    }
    void put(unsigned value, unsigned width) {
        for (unsigned i = 0; i < width; ++i) {
            if (bits == 255*8) flush();
            if (!(bits & 7)) block[bits/8] = 0;
            block[bits/8] |= Byte(((value >> i) & 1) << (bits & 7));
            ++bits;
        }
    }
};

Byte indexed_pixel() {
    return 0; // 0x494a20: xor al, al / ret, also called through 0x416f70
}

// 0x46ff80, 0x4702a0, 0x470300 with the 640 x 480, 256-colour arguments
// from 0x41bf70. The palette scale is 255/255 at eight bits per component.
void gif(std::ostream& out, std::span<const Byte> palette) {
    if (palette.size() < 768) throw std::runtime_error("Missing palette at 0x41bf7f");
    const Byte header[] = {'G','I','F','8','7','a', 0x80,2, 0xe0,1, 0xf7,0,0};
    const Byte descriptor[] = {0x2c, 0,0, 0,0, 0x80,2, 0xe0,1, 0,8};
    write(out, header);
    write(out, palette.first(768));
    write(out, descriptor);
    Dictionary dictionary;
    dictionary.reset();
    Codes codes{out};
    unsigned width = 9, prefix = Dictionary::empty;
    codes.put(256, width);
    for (int i = 0; i < 640*480; ++i) {
        const auto value = indexed_pixel();
        const auto found = dictionary.find(prefix, value);
        if (found != Dictionary::empty) {
            prefix = found;
            continue;
        }
        codes.put(prefix, width);
        if (dictionary.add(prefix, value) >= (1u << width)) {
            if (width < 12) ++width;
            else {
                codes.put(256, width);
                dictionary.reset();
                width = 9;
            }
        }
        prefix = value;
    }
    if (prefix != Dictionary::empty) codes.put(prefix, width);
    codes.put(257, width);
    codes.flush();
    // 0x470e00 writes nine more bytes after ';' from the preceding
    // 0x470300 call's stack: return PC 0x41bfcd, x, y, width, height.
    const Byte end[] = {0, 0x3b, 0xcd,0xbf, 0,0, 0,0, 0x80,2, 0xe0};
    write(out, end);
}

void raw16(std::ostream& out, std::uint32_t eax) {
    // 0x4948a0 is a bare RET. At 0x41c054 EAX holds fopen's stream
    // or the previous one-byte fwrite result. Samples 2 and 3 keep only
    // AL. The last call at 0x41c0f5 has x+1 in EAX.
    std::array<Byte, 320*3> row;
    for (int y = 0; y < 480; y += 2) {
        for (unsigned x = 0; x < 640; x += 2) {
            for (unsigned channel = 0; channel < 3; ++channel) {
                const unsigned shift = 16 - 8*channel;
                const auto sum = Byte(eax >> shift) + 2*Byte(Byte(eax) >> shift) + Byte((x+1) >> shift);
                row[x/2*3 + channel] = Byte(sum / 4);
            }
            eax = 1;
        }
        write(out, row);
    }
}

void raw8(std::ostream& out, std::span<const Byte> palette) {
    if (palette.size() < 3) throw std::runtime_error("Missing palette at 0x41c1d1");
    std::array<Byte, 640*3> row;
    for (int y = 0; y < 480; ++y) {
        for (int x = 0; x < 640; ++x)
            std::copy_n(palette.data() + 3*indexed_pixel(), 3, row.data() + 3*x);
        write(out, row);
    }
}
}

void ScreenCapture::keys(StepContext& c) {
    auto& input = c.s.input;
    auto& g = input.keys_71b3e0[0x22];
    if (!input.field_716632) return;
    const bool high = c.settings.field_50748c == 1;
    if (g) {
        const auto path = output_path(c.step, high ? "PIC%03d.BMP" : "PIC%03d.GIF", false);
        ++number;
        std::ofstream file(path, std::ios::binary);
        if (high) {
            if (file) bitmap(file, c);
        } else {
            if (!file) throw std::runtime_error("Missing GIF stream at 0x4702ba");
            gif(file, c.step.palette_66cd44);
        }
        g = 0;
    }
    if (input.field_803154 && input.keys_71b3e0[0x1f]) {
        const auto path = output_path(c.step, "PIC%03d.RAW", true);
        if (high) ++number;
        std::ofstream file(path, std::ios::binary);
        if (!high) ++number;
        if (!file) throw std::runtime_error("Missing RAW stream at 0x41c207");
        if (high) raw16(file, stream);
        else raw8(file, c.step.palette_66cd44);
    }
}
}
