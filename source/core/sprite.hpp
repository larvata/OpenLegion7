#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <vector>
#include <string_view>

namespace legion {
constexpr std::uint16_t pack_rgb565(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    return static_cast<std::uint16_t>(((r >> 1) << 11) + (g << 5) + (b >> 1));
}

using Frame = std::array<std::uint16_t, 640 * 480>;
// 0x494850 forwards to 0x497290. RGB565 surface at 0x4d8a24.
void draw_gradient(Frame& surface, int x, int y, int width, int height,
                   std::array<std::uint32_t, 3> left, std::array<std::uint32_t, 3> right,
                   std::uint16_t field_9e2570 = 0);
using Palette = std::array<std::uint16_t, 512>;
struct SpriteBank {
    std::vector<std::uint8_t> bytes;
    Palette palette{};
    void draw(Frame& screen, std::int16_t sprite, std::int16_t x, std::int16_t y) const;
    void draw(Frame& screen, std::int16_t sprite, std::int16_t x, std::int16_t y,
              const Palette& colors) const;
};

using GraphicHistory = std::array<std::uint8_t, 4096>;
std::vector<std::uint8_t> read_graphic(const std::filesystem::path& path,
                                       GraphicHistory* history = nullptr,
                                       std::array<std::uint8_t, 4>* signature = nullptr);
SpriteBank load_bank(const std::filesystem::path& app, std::string_view stem);
struct FontTables;
// 0x494230, both passes on a surface with a non-null palette.
int draw_large_text(Frame&, const SpriteBank&, const FontTables&, std::string_view,
                    const Palette&, int x, int y, int offset);
void draw_corners(Frame&, int height, int x, int y, int width, int h, std::uint16_t color);
struct Battlefield;
void draw_selection(Frame&, int height, int x, int y, int width, int h, std::uint16_t color,
                    Battlefield* descriptor);
SpriteBank load_logo(const std::filesystem::path& app);
void draw_logo(Frame& screen, const SpriteBank& bank);
}
