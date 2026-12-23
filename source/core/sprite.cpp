#include "sprite.hpp"
#include "draw_list.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

#include <string>

std::vector<std::uint8_t> legion::read_graphic(
    const std::filesystem::path& path, GraphicHistory* history,
    std::array<std::uint8_t, 4>* signature) {
    std::vector<std::uint8_t> data(std::filesystem::file_size(path));
    std::ifstream stream(path, std::ios::binary);
    if (data.size() < 4 || !stream.read(reinterpret_cast<char*>(data.data()), data.size()))
        throw std::runtime_error("Cannot read " + path.string());
    if (signature) std::copy_n(data.begin(), 4, signature->begin());
    if (data[0] != 'V' || data[1] != 'C' || data[2] != 'L' || data[3] != 'Z')
        return data;
    if (data.size() < 8) throw std::runtime_error("Short VCLZ header at 0x408253");
    const auto size = data[4] | data[5] << 8 | data[6] << 16 | std::uint32_t(data[7]) << 24;
    if (!size || size > 0x7fffffff) throw std::runtime_error("Invalid VCLZ size at 0x40829d");

    // 0x475120 leaves the last 18 bytes of the previous dictionary intact.
    GraphicHistory fresh{};
    auto& ring = history ? *history : fresh;
    unsigned cursor = 0xfee;
    std::fill_n(ring.begin(), cursor, 0x20);
    std::vector<std::uint8_t> output;
    auto emit = [&](std::uint8_t value) {
        if (output.size() >= size) throw std::runtime_error("VCLZ output exceeds allocation");
        output.push_back(value);
        ring[cursor] = value;
        cursor = (cursor + 1) & 0xfff;
    };
    unsigned flags = 0;
    for (std::size_t pos = 8; pos < data.size();) {
        flags >>= 1;
        if (!(flags & 0x100)) flags = 0xff00 | data[pos++];
        if (pos == data.size()) break;
        if (flags & 1) {
            emit(data[pos++]);
        } else {
            const auto low = data[pos++];
            if (pos == data.size()) break;
            const auto high = data[pos++];
            const unsigned start = low | (high & 0xf0) << 4;
            for (unsigned i = 0; i < (high & 15u) + 3; ++i)
                emit(ring[(start + i) & 0xfff]);
        }
    }
    if (output.size() != size) throw std::runtime_error("Short VCLZ output at 0x47529a");
    return output;
}

legion::SpriteBank legion::load_logo(const std::filesystem::path& app) {
    return load_bank(app, "logo");
}

legion::SpriteBank legion::load_bank(const std::filesystem::path& app, std::string_view stem) {
    const auto gfx = find_file(app, "gfx");
    SpriteBank bank;
    bank.bytes = read_graphic(find_file(gfx, std::string(stem) + ".bim"));
    const auto col = read_graphic(find_file(gfx, std::string(stem) + ".col"));
    if (col.size() != 768) throw std::runtime_error("Invalid COL length for " + std::string(stem));
    // 0x47543d expands RGB triples to RGB0. 0x497fa0 packs the first
    // 256 words for the configured surface and clears the shadow bank.
    for (unsigned i = 0; i < 256; ++i) {
        const auto r = col[i * 3], g = col[i * 3 + 1], b = col[i * 3 + 2];
        bank.palette[i] = pack_rgb565(r, g, b);
    }
    return bank;
}

void legion::SpriteBank::draw(Frame& screen, std::int16_t sprite, std::int16_t x,
                              std::int16_t y) const {
    draw(screen, sprite, x, y, palette);
}

void legion::SpriteBank::draw(Frame& screen, std::int16_t sprite, std::int16_t x,
                              std::int16_t y, const Palette& colors) const {
    // 0x494170 selects the zero-filled second palette for x >= 5000.
    const bool shadow = x >= 5000;
    const int left = shadow ? x - 5000 : x;
    auto word = [&](std::size_t pos) -> std::uint32_t {
        if (pos >= bytes.size() || bytes.size() - pos < 2)
            throw std::runtime_error("Truncated BIM descriptor");
        return bytes[pos] | (bytes[pos + 1] << 8);
    };
    if (sprite < 0) throw std::runtime_error("Negative BIM index");
    const auto entry = static_cast<std::size_t>(sprite) * 4;
    const std::size_t base = word(entry) | (word(entry + 2) << 16);
    std::size_t pixels = base + word(base);
    const auto height = word(base + 2);
    std::size_t descriptor = base + 4;
    // 0x499e40 uses separate streams. Clipping never shortens the source advance.
    for (unsigned row = 0; row < height; ++row) {
        const int sy = y + static_cast<int>(row);
        const auto runs = word(descriptor);
        descriptor += 2;
        for (unsigned run = 0; run < runs; ++run) {
            const int start = left + static_cast<int>(word(descriptor));
            const int length = static_cast<int>(word(descriptor + 2));
            descriptor += 4;
            if (pixels > bytes.size() || bytes.size() - pixels < static_cast<unsigned>(length))
                throw std::runtime_error("Truncated BIM pixels");
            if (sy >= 0 && sy < 480 && start <= 638) {
                const int end = std::min(640, start + length);
                for (int sx = std::max(0, start); sx < end; ++sx) {
                    const auto index = bytes[pixels + (sx - start)];
                    screen[sy * 640 + sx] = colors[(shadow ? 256 : 0) + index];
                }
            }
            pixels += length;
        }
    }
}

void legion::draw_logo(Frame& screen, const SpriteBank& bank) {
    bank.draw(screen, 0, 0, 6); // 0x476d2e
}

// 0x497290, active 640 x 480 RGB565 surface. The shift at 0x49740f
// uses red's bit count for all three components, including green.
void legion::draw_gradient(Frame& surface, int x, int y, int width, int height,
                           std::array<std::uint32_t, 3> left,
                           std::array<std::uint32_t, 3> right, std::uint16_t field_9e2570) {
    if (height <= 0) return;
    const auto divisor = static_cast<std::int32_t>(std::uint32_t(width) << 16);
    if (!divisor) throw std::runtime_error("Zero gradient divisor at 0x49739f");
    if (width < 0) return;
    if (x < 0 || y < 0 || x > 640 - width || y > 480 - height)
        throw std::runtime_error("Gradient outside frame at 0x497473");
    const bool shade = left[0] + left[1] + left[2] + right[0] + right[1] + right[2] != 0;
    for (int row = 0; row < height; ++row) {
        std::array<std::uint32_t, 3> color, step;
        for (unsigned i = 0; i < 3; ++i) {
            color[i] = left[i] << 16;
            const auto delta = static_cast<std::int32_t>((right[i] << 16) - color[i]);
            step[i] = static_cast<std::uint32_t>(std::int64_t(delta) * 65536 / divisor);
        }
        if (field_9e2570 == 1) return; // 0x497469, after the three divisions
        auto pixel = surface.begin() + (y + row) * 640 + x;
        for (int column = 0; column < width; ++column) {
            auto component = [&](unsigned i) {
                return static_cast<std::uint32_t>(static_cast<std::int32_t>(color[i]) >> 16) >> 3;
            };
            *pixel++ = static_cast<std::uint16_t>((component(0) << 11) |
                                                 (component(1) << 5) | component(2));
            for (unsigned i = 0; i < 3; ++i) color[i] += step[i];
        }
        if (shade) {
            ++left[0];
            left[1] += 2;
        }
    }
}


int legion::draw_large_text(Frame& surface, const SpriteBank& font, const FontTables& fonts,
                            std::string_view text, const Palette& colors, int x, int y, int offset) {
    std::int16_t pen = 0;
    for (const int shift : {0, offset}) {
        pen = static_cast<std::int16_t>(x + 4);
        for (unsigned char c : text) {
            if (c == ' ') {
                pen = static_cast<std::int16_t>(pen + 8);
                continue;
            }
            const auto code = fonts.word(0x4d81f8 + 2u * c);
            if (code < 0 || code == 255) continue;
            const auto index = static_cast<std::int16_t>(code & 255);
            const auto width = fonts.word(0x4d83f8 + 2u * index);
            if (pen + width - shift < 640 && y + 4 - shift + 20 < 480) {
                const auto px = static_cast<std::int16_t>(pen - shift + (shift == 0 ? 5000 : 0));
                const auto py = static_cast<std::int16_t>(y + 4 - (code >> 8) - shift);
                font.draw(surface, index, px, py, colors);
            }
            pen = static_cast<std::int16_t>(pen + width);
        }
    }
    return pen - 4;
}
