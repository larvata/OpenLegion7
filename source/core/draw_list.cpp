#include "draw_list.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace legion {
void DrawList::append(std::uint8_t type, std::int16_t id, std::int16_t px, std::int16_t py) {
    if (count >= 450) return;
    kind[count] = type;
    index[count] = id;
    x[count] = px;
    y[count++] = py;
}

// 0x4189e9–0x418ab7. Selecting the first maximum and swapping it
// into the last position also determines the order of coincident sprites.
DrawList::SortResult DrawList::sort(std::uint32_t edi, std::uint32_t ebx) {
    for (int i = 0; i < count; ++i) order[i] = i;
    for (int end = count - 1; end > 0; --end) {
        int best = 0;
        for (int i = 1; i <= end; ++i) {
            int a = order[i], b = order[best];
            // A Y tie loads DI with X before comparing, even when
            // the first item remains the maximum.
            ebx = std::uint32_t(y[b]); // MOVSX EBX at 0x418a3a, before the swap
            edi = y[a] == y[b] ? std::uint16_t(x[a]) : std::uint32_t(a);
            if (y[a] > y[b] || (y[a] == y[b] && x[a] > x[b])) best = i;
        }
        std::swap(order[end], order[best]);
    }
    return {edi, ebx};
}

// 0x4934c0: command 8, an image of w by h pixels at address.
void DrawQueue::image(std::uint32_t address, std::int16_t x, std::int16_t y, std::int16_t w, std::int16_t h) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(8, x);
    cmd.set32(0, address);
    cmd.set16(24, 8);
    cmd.set16(10, y);
    cmd.set16(16, w);
    cmd.set16(18, h);
}

// 0x493150: command 0x13 with two words.
void DrawQueue::command_13(std::int16_t first, std::int16_t second) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(10, second);
    cmd.set16(24, 0x13);
    cmd.set16(8, first);
}

// 0x493090 only stores the last of its four arguments.
void DrawQueue::bottom(std::int16_t y) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(24, 11);
    cmd.set16(10, y);
}

// 0x493970. Leave unused fields intact on queue reuse.
void DrawQueue::animation(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(10, y);
    cmd.set16(24, 1);
    cmd.set16(8, x);
    cmd.set16(12, frame);
    cmd.set32(0, address);
}

// 0x493470. The display dispatch at 0x4961a9 sends command 2 to
// 0x4966f5 (no drawing). The frame and its place in the queue remain.
void DrawQueue::preview(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y) {
    if (count >= commands.size()) return;
    animation(address, frame, x, y);
    commands[count - 1].set16(24, 2);
}

// 0x493700 (and 0x493770) queues command 3, a pixel inside 639 by 479.
void DrawQueue::pixel(std::int32_t x, std::int32_t y, std::uint16_t colour) {
    if (x < 0 || y < 0 || x >= 0x27f || y >= 0x1df) return;
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(8, std::uint16_t(x));
    cmd.set16(10, std::uint16_t(y));
    cmd.set16(24, 3);
    cmd.set16(14, colour);
}

// 0x4937f0 queues command 5, the map view at tile (x, y).
void DrawQueue::map(std::uint32_t bank, std::uint32_t map, std::int16_t x, std::int16_t y) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set32(4, map);
    cmd.set16(8, x);
    cmd.set16(24, 5);
    cmd.set32(0, bank);
    cmd.set16(10, y);
}

// 0x4930d0: command 13 with only the word at +10.
void DrawQueue::remap(std::int16_t table) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(24, 13);
    cmd.set16(10, table);
}

// 0x493790: the layout of 0x493970 with command type 4.
void DrawQueue::animation4(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(10, y);
    cmd.set16(24, 4);
    cmd.set16(8, x);
    cmd.set16(12, frame);
    cmd.set32(0, address);
}

// 0x4939c0: the layout of 0x493970 with command type 7.
void DrawQueue::animation7(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(10, y);
    cmd.set16(24, 7);
    cmd.set16(8, x);
    cmd.set16(12, frame);
    cmd.set32(0, address);
}

// 0x493840: command 6 with the fog bank at +0 and the light grid address at +4.
void DrawQueue::fog(std::uint32_t bank, std::uint32_t light) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set32(4, light);
    cmd.set16(24, 6);
    cmd.set32(0, bank);
}

// 0x493110: command 18 with words +8 and +10.
void DrawQueue::tint(std::int16_t a, std::int16_t b) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(10, b);
    cmd.set16(24, 18);
    cmd.set16(8, a);
}

// 0x493340: command 15 with words +8, +10, +16, +18 and +14.
void DrawQueue::glow(std::int16_t x, std::int16_t y, std::int16_t a, std::int16_t b, std::int16_t c) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(10, y);
    cmd.set16(24, 15);
    cmd.set16(8, x);
    cmd.set16(16, a);
    cmd.set16(18, b);
    cmd.set16(14, c);
}

void DrawQueue::ray(int x, int y, int end_x, int end_y, int start_level, int end_level, int color) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(16, end_x);
    cmd.set16(8, x);
    cmd.set16(10, y);
    cmd.set16(18, end_y);
    cmd.set16(20, start_level);
    cmd.set16(24, 17);
    cmd.set16(22, end_level);
    cmd.set16(14, color);
}

// 0x493240, command type 100.
void DrawQueue::shaded(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y, std::int16_t level) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(10, y);
    cmd.set16(8, x);
    cmd.set16(12, frame);
    cmd.set16(14, level);
    cmd.set32(0, address);
    cmd.set16(24, 100);
}

// 0x4932a0, command type 99.
void DrawQueue::boom(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(10, y);
    cmd.set16(24, 99);
    cmd.set16(8, x);
    cmd.set16(12, frame);
    cmd.set32(0, address);
}
// 0x493ab0: the layout of 0x493970 with command type 9.
void DrawQueue::animation9(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(10, y);
    cmd.set16(24, 9);
    cmd.set16(8, x);
    cmd.set16(12, frame);
    cmd.set32(0, address);
}

// 0x493b00: the layout of 0x493970 with command type 12.
void DrawQueue::animation12(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(10, y);
    cmd.set16(24, 12);
    cmd.set16(8, x);
    cmd.set16(12, frame);
    cmd.set32(0, address);
}

// 0x493550 queues command 10 from two corners in either order.
void DrawQueue::rectangle(std::int16_t x1, std::int16_t y1, std::int16_t x2, std::int16_t y2, std::int16_t colour) {
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    if (x2 > x1) {
        cmd.set16(8, x1);
        cmd.set16(16, std::int16_t(x2 - x1));
    } else {
        cmd.set16(8, x2);
        cmd.set16(16, std::int16_t(x1 - x2));
    }
    if (y2 > y1) {
        cmd.set16(10, y1);
        cmd.set16(18, std::int16_t(y2 - y1));
    } else {
        cmd.set16(10, y2);
        cmd.set16(18, std::int16_t(y1 - y2));
    }
    cmd.set16(24, 10);
    cmd.set16(14, colour);
}

// 0x4935e0 queues command 14 for a box inside 0x27f by 0x1df.
void DrawQueue::box(std::int16_t x, std::int16_t y, std::int16_t w, std::int16_t h, std::int16_t colour) {
    if (x < 0 || y < 0 || x + w >= 0x27f || y + h >= 0x1df) return;
    if (count >= commands.size()) return;
    auto& cmd = commands[count++];
    cmd.set16(8, x);
    cmd.set16(10, y);
    cmd.set16(24, 14);
    cmd.set16(16, w);
    cmd.set16(18, h);
    cmd.set16(14, colour);
}

FontTables FontTables::load(const std::filesystem::path& app) {
    FontTables fonts;
    std::ifstream exe(find_file(app, "legion.exe"), std::ios::binary);
    exe.seekg(0x4d7df8 - 0x402400); // pinned PE .data section
    if (!exe.read(reinterpret_cast<char*>(fonts.bytes.data()), fonts.bytes.size()))
        throw std::runtime_error("Cannot read legion.exe font tables");
    exe.seekg(0x4d9a30 - 0x402400);
    if (!exe.read(reinterpret_cast<char*>(fonts.apostrophe.data()), 2))
        throw std::runtime_error("Cannot read legion.exe apostrophe width");
    return fonts;
}

std::int16_t FontTables::word(std::uint32_t address) const {
    if (address == 0x4d9a30)
        return std::int16_t(apostrophe[0] | apostrophe[1] << 8);
    if (address < 0x4d7df8 || address > 0x4d7df8 + bytes.size() - 2)
        throw std::runtime_error("Font table read outside 0x4d7df8..0x4d85f8 at 0x4945a0");
    const auto i = address - 0x4d7df8;
    return std::int16_t(bytes[i] | bytes[i + 1] << 8);
}

void DrawQueue::digits(const FontTables& fonts, std::span<const std::uint8_t> text, std::uint32_t bank,
                       std::int16_t x, std::int16_t y) {
    std::size_t next = 0;
    auto read = [&] {
        if (next >= text.size()) throw std::runtime_error("Text read past its buffer at 0x4947d0");
        return text[next++];
    };
    auto c = read();
    do {
        const auto glyph = fonts.word(std::uint32_t(0x4d80f8 + 2 * std::int32_t(std::int8_t(c))));
        if (glyph >= 0 && count < commands.size()) {
            auto& cmd = commands[count++];
            cmd.set16(8, x);
            cmd.set16(12, glyph);
            cmd.set32(0, bank);
            cmd.set16(24, 9);
            cmd.set16(10, y);
        }
        x = std::int16_t(x + 8);
        if (glyph == 8) x = std::int16_t(x - 3);
        c = read();
    } while (c);
}

std::int16_t text_width(const FontTables& fonts, std::span<const std::uint8_t> text) {
    std::size_t next = 0;
    auto read = [&] {
        if (next >= text.size()) throw std::runtime_error("Text read past its buffer at 0x4941f0");
        return text[next++];
    };
    std::uint16_t width = 0;
    auto c = read();
    do {
        const auto glyph = fonts.word(std::uint32_t(0x4d81f8 + 2 * std::int32_t(std::int8_t(c))));
        if (c == 0x20)
            width = std::uint16_t(width + 8);
        else if (glyph != -1)
            width = std::uint16_t(width + fonts.word(std::uint32_t(0x4d83f8 + 2 * std::int32_t(glyph))));
        c = read();
    } while (c);
    return std::int16_t(width);
}

void DrawQueue::text(const FontTables& fonts, std::span<const std::uint8_t> text, std::uint32_t bank,
                     std::int16_t x, std::int16_t y) {
    bool large = false;
    if (y > 5000) {
        y = std::int16_t(y - 5000);
        large = true;
    }
    const auto colour = std::int32_t(15 - ((std::uint16_t(x) & 0x3c00) >> 10));
    auto pen = std::int16_t(std::uint16_t(x) & 0x3ff);
    bool parenthesis = false;
    std::size_t next = 0;
    auto read = [&] {
        if (next >= text.size()) throw std::runtime_error("Text read past its buffer at 0x4945a0");
        return text[next++];
    };
    std::uint8_t c = read();
    do {
        std::int32_t glyph = fonts.word(0x4d7df8 + 2u * c);
        std::int32_t index = glyph; // ECX at 0x49479c
        bool skip_advance = false;
        if (large) {
            glyph = index = fonts.word(0x4d81f8 + 2u * c);
            if (c == 0x20) {
                pen = std::int16_t(pen + 8);
                skip_advance = true;
            }
        }
        if (!skip_advance) {
            if (c == '(') {
                parenthesis = true;
                skip_advance = true;
            } else if (c == ')') {
                parenthesis = false;
                skip_advance = true;
            }
        }
        if (!skip_advance) {
            if (c >= 0xcc && c <= 0xcf) pen = std::int16_t(pen - 2);
            if (c >= 0xec && c <= 0xef) pen = std::int16_t(pen - 2);
            if (glyph >= 0 && glyph != 0xff) {
                const auto high = std::int16_t(glyph >> 8);
                index = glyph & 0xff;
                if (parenthesis) index += 0x28;
                if (pen >= 0 && pen < 0x280) {
                    if (large && colour == 15 && count < commands.size()) {
                        auto& cmd = commands[count++];
                        cmd.set16(12, std::int16_t(index));
                        cmd.set16(24, 4);
                        cmd.set16(8, std::int16_t(pen + 2));
                        cmd.set16(10, std::int16_t(y - high + 2));
                        cmd.set32(0, bank);
                    }
                    if (count < commands.size()) {
                        auto& cmd = commands[count++];
                        cmd.set16(8, pen);
                        cmd.set16(12, std::int16_t(index));
                        cmd.set16(24, colour == 15 ? 9 : 100);
                        cmd.set16(10, std::int16_t(y - high));
                        cmd.set32(0, bank);
                        if (colour != 15) cmd.set16(14, std::int16_t(colour));
                    }
                }
            }
            if (!large) pen = std::int16_t(pen + std::int8_t(fonts.bytes[0x4d7ff8 - 0x4d7df8 + c]));
            else pen = std::int16_t(pen + fonts.word(std::uint32_t(0x4d83f8 + 2 * index)));
        }
        c = read();
    } while (c);
}
}
