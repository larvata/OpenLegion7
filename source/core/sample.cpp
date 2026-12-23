#include "sample.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>
#include <span>
#include <stdexcept>

namespace legion {
namespace {
using Bytes = std::span<const std::uint8_t>;

std::uint32_t get(Bytes data, std::size_t offset, unsigned width = 4) {
    if (offset > data.size() || width > data.size() - offset)
        throw std::runtime_error("Truncated sample header");
    std::uint32_t value = 0;
    for (unsigned i = 0; i < width; ++i)
        value |= std::uint32_t(data[offset + i]) << (8 * i);
    return value;
}

void put(Sample& sample, unsigned offset, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) sample.header[offset + i] = value >> (8 * i);
}

bool tag(Bytes data, std::size_t offset, std::string_view text) {
    return offset <= data.size() && text.size() <= data.size() - offset &&
           std::equal(text.begin(), text.end(), data.begin() + offset);
}

}

// 0x489fda. Nonstreaming mono effects and instrument samples.
void Sample::unpack(Bytes data) {
    auto& h = header;
    if (h[0x26] & 0x40) throw std::runtime_error("Stereo sample at 0x48a0b1 not ported");
    const unsigned stride = wide() ? 2 : 1;
    h[0x25] = std::min<unsigned>(h[0x25], 64);
    const auto count = length();
    const auto end = std::min(count, get(h, 0x30));
    put(*this, 0x30, end);
    if (end == get(h, 0x2c)) h[0x26] &= ~0x18;
    if (!count) return;

    if (count > data.size() / stride) throw std::runtime_error("Truncated effect samples");
    const auto size = std::size_t(count) * stride;
    pcm.assign(data.begin(), data.begin() + size);
    if (h[0x26] & 1) {
        if (wide() && !(h[0x26] & 32))
            throw std::runtime_error("Byte delta pairs at 0x48a172 not ported");
        unsigned sum = 0;
        for (std::size_t i = 0; i < size; i += stride) {
            sum += get(pcm, i, stride);
            pcm[i] = sum;
            if (wide()) pcm[i + 1] = sum >> 8;
        }
    }
    if (h[0x26] & 2) {
        for (std::size_t i = stride - 1; i < size; i += stride) pcm[i] ^= 128;
    }
    if (h[0x26] & 3) {
        h[0x26] &= ~3;
        h[0x27] |= 128;
    }
    const auto start = loop_start();
    const bool pingpong = h[0x26] & 16;
    if ((h[0x26] & 8) && start >= end) throw std::runtime_error("Invalid sample loop");
    const unsigned padding = 31 + (pingpong ? end - start : 0);
    pcm.resize(size + std::size_t(padding) * stride);
    if (h[0x26] & 8) {
        put(*this, 0x28, end);
        bool reverse = false;
        for (unsigned written = 0; written < padding;) {
            reverse ^= pingpong;
            const unsigned n = std::min(end - start, padding - written);
            for (unsigned i = 0; i < n; ++i) {
                // 0x48a210 starts at end itself, including the first padding unit.
                const unsigned from = reverse ? end - i : start + i;
                for (unsigned b = 0; b < stride; ++b)
                    pcm[(end + written + i) * stride + b] = pcm[from * stride + b];
            }
            written += n;
        }
    }
    put(*this, 0, 0x504d4153); // SAMP
    put(*this, 4, 56);
}

namespace {
// 0x48fd07. The data chunk is consumed in place. Continue scanning after it.
std::optional<Sample> wave(Bytes file) {
    const auto end = std::size_t((get(file, 4) + 1u) & ~1u) + 8;
    Bytes format;
    std::optional<Sample> result;
    for (std::size_t pos = 12; pos + 8 < end;) {
        const auto n = get(file, pos + 4);
        if (n > file.size() - pos - 8) throw std::runtime_error("Truncated WAVE chunk");
        const auto chunk = file.subspan(pos + 8, n);
        if (tag(file, pos, "fmt ")) {
            format = chunk;
        } else if (tag(file, pos, "data")) {
            const auto channels = get(format, 2, 2);
            const auto align = get(format, 12, 2);
            const auto bits = get(format, 14, 2);
            if (!align || (bits != 8 && bits != 16)) throw std::runtime_error("Unsupported WAVE format");
            auto& sample = result.emplace();
            sample.header[0x24] = 32;
            sample.header[0x25] = 64;
            sample.header[0x26] = ((channels & 2) << 5) | ((bits >> 2) & 6);
            put(sample, 0x28, n / align * channels);
            put(sample, 0x34, get(format, 4));
            sample.unpack(chunk);
        } else if (tag(file, pos, "smpl")) {
            throw std::runtime_error("WAVE loop chunk at 0x48fe3b not ported");
        }
        pos += 8 + std::size_t(n) + (n & 1);
    }
    return result;
}

std::optional<Sample> decode(Bytes file) {
    if (tag(file, 0, "ASFF")) throw std::runtime_error("Unported ASFF loader at 0x48acb4");
    if (tag(file, 0, ".snd")) throw std::runtime_error("Unported .snd loader at 0x48ad72");
    if (tag(file, 8, "WAVE")) return wave(file);
    if (!tag(file, 76, "SCRS") || file[0] != 1 || (file[31] & 2)) return std::nullopt;
    // 0x48ee98 leaves pan at zero and always requests unsigned conversion.
    Sample sample;
    sample.header[0x25] = file[28];
    sample.header[0x26] = (file[31] & 4) | ((file[31] & 1) << 3) | 2;
    put(sample, 0x28, get(file, 16));
    put(sample, 0x2c, get(file, 20));
    put(sample, 0x30, get(file, 24));
    put(sample, 0x34, get(file, 32));
    sample.unpack(file.subspan(80));
    return sample;
}
}

std::uint32_t Sample::length() const { return get(header, 0x28); }
std::uint32_t Sample::loop_start() const { return get(header, 0x2c); }
std::uint32_t Sample::rate() const { return get(header, 0x34); }

unsigned SampleBank::load(const std::filesystem::path& app, std::string_view filename) {
    auto path = find_file(find_file(app, "sfx"), filename);
    std::ifstream input(path, std::ios::binary);
    std::vector<std::uint8_t> bytes(std::filesystem::file_size(path));
    if (!input.read(reinterpret_cast<char*>(bytes.data()), bytes.size()))
        throw std::runtime_error("Cannot read " + path.string());
    samples.push_back(decode(bytes));
    return static_cast<unsigned>(samples.size() - 1);
}
}
