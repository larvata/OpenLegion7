#pragma once
#include "record.hpp"
#include <filesystem>
#include <span>

namespace legion {
// The .data block 0x4d7df8..0x4d85f8 that 0x4945a0 reads: small glyphs
// (words at 0x4d7df8), small advances (signed bytes at 0x4d7ff8), large
// glyphs (words at 0x4d81f8) and large advances (words at 0x4d83f8).
struct FontTables {
    std::array<std::uint8_t, 0x800> bytes{};
    // 0x4941f0 measures an apostrophe using the entire encoded glyph
    // 0x0b1c. The advance falls beyond the table at 0x4d9a30.
    std::array<std::uint8_t, 2> apostrophe{};
    static FontTables load(const std::filesystem::path& app);
    std::int16_t word(std::uint32_t address) const;
};

// 0x4941f0: the width of large-font text. The first byte is measured
// before the terminator test and indexes the glyph table as a signed byte.
std::int16_t text_width(const FontTables& fonts, std::span<const std::uint8_t> text);

// The list permutations at 0x6729c0 are separate from the 28-byte
// commands queued for display at 0xa580c8.
struct DrawList {
    std::array<std::int16_t, 450> index{}, x{}, y{}, order{};
    std::array<std::uint8_t, 450> kind{};
    // Overlay entries (kind 2) from DrawBits 0x4303f0: screen position
    // 0x805a60/0x8056d0, size 0x753860/0x7554d0, frame 0x804340 and bank
    // 0x70dc30.
    std::array<std::int16_t, 450> bit_x{}, bit_y{}, bit_w{}, bit_h{}, bit_frame{};
    std::array<std::uint32_t, 450> bit_bank{};
    std::int16_t count{};
    void append(std::uint8_t type, std::int16_t id, std::int16_t px, std::int16_t py);
    // A list with fewer than two entries leaves both registers intact.
    struct SortResult { std::uint32_t edi, ebx; };
    SortResult sort(std::uint32_t edi = 0, std::uint32_t ebx = 0);
};

struct DrawQueue {
    std::array<Record<28>, 2048> commands{};
    unsigned count{};
    void bottom(std::int16_t y);
    void command_13(std::int16_t first, std::int16_t second); // 0x493150
    void image(std::uint32_t address, std::int16_t x, std::int16_t y, std::int16_t w, std::int16_t h); // 0x4934c0
    void preview(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y);
    void animation(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y);
    void map(std::uint32_t bank, std::uint32_t map, std::int16_t x, std::int16_t y);
    void pixel(std::int32_t x, std::int32_t y, std::uint16_t colour);
    void remap(std::int16_t table);                                                       // 0x4930d0
    void animation4(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y); // 0x493790
    void animation7(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y); // 0x4939c0
    void fog(std::uint32_t bank, std::uint32_t light);                                    // 0x493840
    void tint(std::int16_t a, std::int16_t b);                                            // 0x493110
    void glow(std::int16_t x, std::int16_t y, std::int16_t a, std::int16_t b, std::int16_t c); // 0x493340
    void ray(int x, int y, int end_x, int end_y, int start_level, int end_level, int color); // 0x493400
    void boom(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y);  // 0x4932a0
    // 0x493240: command type 100, a shaded frame with the level at +0xe.
    void shaded(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y, std::int16_t level);
    void animation9(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y);  // 0x493ab0
    void animation12(std::uint32_t address, std::int16_t frame, std::int16_t x, std::int16_t y); // 0x493b00
    void rectangle(std::int16_t x1, std::int16_t y1, std::int16_t x2, std::int16_t y2, std::int16_t colour); // 0x493550
    void box(std::int16_t x, std::int16_t y, std::int16_t w, std::int16_t h, std::int16_t colour);          // 0x4935e0
    // 0x4945a0. `text` must hold the bytes the loop reads, which for an
    // empty string includes the byte after its terminator.
    void text(const FontTables& fonts, std::span<const std::uint8_t> text, std::uint32_t bank,
              std::int16_t x, std::int16_t y);
    // 0x4947d0: one type-9 glyph per byte from the 0x4d80f8 table (signed
    // index, first byte read before the terminator test), 8 pixels apart,
    // 5 after glyph 8.
    void digits(const FontTables& fonts, std::span<const std::uint8_t> text, std::uint32_t bank,
                std::int16_t x, std::int16_t y);
};
}
