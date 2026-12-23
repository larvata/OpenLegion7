#include "ws1.hpp"
#include "files.hpp"
#include <algorithm>
#include <stdexcept>
#include <string>

namespace legion {
// 0x478d30 / 0x478e50 and 0x407cd0, RGB565.
static std::vector<std::uint32_t> make_colors(bool dim) {
    std::vector<std::uint32_t> result;
    result.reserve(65536);
    auto clamp = [](double value) { return unsigned(std::clamp(value, 0., 255.)); };
    for (int u = -128; u < 128; u += 8)
        for (int v = -128; v < 128; v += 8)
            for (int i = 0; i < 64; ++i) {
                int y = 4 * (dim ? (i >> 1) + (i >> 2) : i);
                auto r = clamp(y + 1.402 * u);
                auto g = clamp(y - 0.71414 * u - 0.34414 * v);
                auto b = clamp(y + 1.772 * v);
                result.push_back(((r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)) * 65537u);
            }
    return result;
}

const std::vector<std::uint32_t>& Ws1::colors() const {
    static const auto full = make_colors(false);
    static const auto dim = make_colors(true);
    return width == 160 ? dim : full;
}

// 0x406620 with parameters from 0x40e678, 0x40e989 and 0x47561a.
Ws1::Ws1(const std::filesystem::path& app, std::string_view stem, Mode mode)
    : width(mode == Mode::menu ? 160 : 320), height(width * 3 / 4),
      capacity(mode == Mode::menu ? 200000 : 400000),
      chunk(mode == Mode::cinematic ? 35000 : capacity / 10),
      stream(find_file(find_file(app, "anim"), std::string(stem) + ".ws1"), std::ios::binary),
      ring(capacity), luma(width * (height + 16)), u(width / 2 * (height / 2 + 16), 15), v(u),
      decoded_u(width * height / 4), decoded_v(decoded_u) {
    auto word = [&] {
        unsigned value = 0;
        for (int i = 0; i < 4; ++i) value = value * 256 + stream.get();
        return value;
    };
    if (word() != 0x56575331 || word() != width || word() != height)
        throw std::runtime_error("Unexpected VWS1 geometry");
    frames = word();
    const auto horizontal = word() / 2;
    const auto diagonal = word() / 2;
    if (!stream || !frames || horizontal > 5 || diagonal > 8)
        throw std::runtime_error("Unsupported WS1 header");
    for (int i = 0; i < 256; ++i) {
        table[i] = (i - 127) * int(horizontal);
        table[i + 256] = (i - 127) * int(diagonal);
        table[i + 512] = std::clamp(i - 127, 0, 63);
    }
    write = capacity - chunk;
    stream.read(reinterpret_cast<char*>(ring.data()), write);
}

unsigned Ws1::byte() {
    auto value = ring[read];
    read = (read + 1) % capacity;
    return value;
}

// 0x407460. A zero tag retains the previous frame's block.
void Ws1::block(Bytes& plane, unsigned offset, unsigned pitch) {
    const unsigned n = byte();
    if (!n) return;
    std::array<unsigned, 16> palette{};
    if (n <= 16)
        for (unsigned i = 0; i < n; ++i) palette[i] = byte();
    unsigned bits = 0;
    while ((1u << bits) < n) ++bits;
    for (unsigned y = 0; y < 8; ++y, offset += pitch) {
        unsigned row = 0;
        if (n <= 16)
            for (unsigned i = 0; i < bits; ++i) row = row * 256 + byte();
        for (unsigned x = 0; x < 8; ++x) {
            plane[offset + x] = n > 16 ? byte() : palette[row & ((1u << bits) - 1)];
            row >>= bits;
        }
    }
}

std::array<int, 4> Ws1::indices(const Bytes& plane, unsigned pitch, unsigned height,
                                unsigned offset) const {
    const int a = 639 + plane[offset];
    const int b = table[plane[offset + pitch / 2]];
    offset += height / 2 * pitch;
    const int c = table[plane[offset]];
    const int d = table[256 + plane[offset + pitch / 2]];
    return {a+b+c+d, a-b+c-d, a+b-c-d, a-b-c+d};
}

// 0x407a50 writes only up to the first invalid coefficient.
bool Ws1::chroma(const Bytes& plane, Bytes& output) {
    const auto pitch = width / 2;
    for (unsigned y = 0; y < height / 4; ++y)
        for (unsigned x = 0; x < width / 4; ++x) {
            auto values = indices(plane, pitch, height / 2, y * pitch + x);
            for (unsigned j = 0; j < 4; ++j) {
                if (unsigned(values[j]) >= table.size()) return false;
                output[(2 * y + j / 2) * pitch + 2 * x + j % 2] = table[values[j]];
            }
        }
    return true;
}

bool Ws1::decode(bool skipping) {
    const unsigned pitch = width / 2;
    if (current < frames) {
        // 0x407160. The write cursor advances by a whole chunk even on short reads.
        if ((write + capacity - read) % capacity < capacity - 2 * chunk) {
            const auto first = std::min(chunk, capacity - write);
            stream.read(reinterpret_cast<char*>(ring.data() + write), first);
            if (first < chunk) stream.read(reinterpret_cast<char*>(ring.data()), chunk - first);
            write = (write + chunk) % capacity;
        }
        for (unsigned y = 0; y < height; y += 8)
            for (unsigned x = 0; x < width; x += 8) block(luma, y * width + x, width);
        for (unsigned y = 0; y < height / 2; y += 8)
            for (unsigned x = 0; x < pitch; x += 8) {
                block(u, y * pitch + x, pitch);
                block(v, y * pitch + x, pitch);
            }
        // 0x4070a0 runs both transforms and ignores the error flag.
        const bool first_ok = chroma(u, decoded_u);
        const bool second_ok = (first_ok || skipping) && chroma(v, decoded_v);
        if (!skipping && !second_ok) {
            current = frames;
            return false;
        }
        ++current;
    }
    return true;
}

bool Ws1::skip() {
    decode(true);
    return current < frames;
}

bool Ws1::next(Frame& frame, unsigned left, unsigned top) {
    if (left > 640 - width * 2 || top > 480 - height * 2)
        throw std::runtime_error("WS1 frame outside surface");
    const unsigned pitch = width / 2;
    if (!decode(false)) return false;
    const auto& lut = colors();
    for (unsigned py = 0; py < height / 2; ++py)
        for (unsigned px = 0; px < pitch; ++px) {
            auto ys = indices(luma, width, height, py * width + px);
            auto offset = py * pitch + px;
            unsigned base = ((decoded_u[offset] >> 1 & 31) * 32 + (decoded_v[offset] >> 1 & 31)) * 64;
            for (unsigned k = 0; k < 4; ++k) {
                unsigned pos = left + (top + py * 4 + k / 2 * 2) * 640 + px * 4 + k % 2 * 2;
                frame[pos] = frame[pos + 1] = lut.at(base + table.at(ys[k]));
                frame[pos + 640] = frame[pos + 641] = 0;
            }
        }
    return current < frames;
}
}
