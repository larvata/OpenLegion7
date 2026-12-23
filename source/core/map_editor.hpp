#pragma once
#include "record.hpp"

namespace legion {
struct StepContext;

// 0x4368a0. Shift+Escape suspends simulation and exposes the built-in
// tile and weapon offset editors. These globals survive between frames.
struct MapEditor {
    std::int16_t tile{}, alternate{};                    // 0x4b65e8, 0x4b65ec
    std::int16_t scroll_x{}, scroll_y{};                 // 0x4b65f8, 0x4b65fc
    std::int16_t width{-1}, height{-1};                  // inclusive deltas
    std::int16_t x0{-1}, y0{-1}, x1{-1}, y1{-1};         // 0x4b6608..0x4b6614
    std::int16_t building{}, variant{1}, placed{}, macro{};
    std::int16_t help{}, weapons{}, unit{}, barrel{}, side{};
    std::uint32_t ore{};                                 // 0x66cdac
    Record<40*40*2> tiles, terrain;                      // 0x4dc680, 0x4df400
    Record<800> placed_type, placed_x, placed_y;          // 0x4dd360, 0x4e0588, 0x4dc178
    Record<0x57e4> macro_tiles, macro_land;              // 0x6ce130, 0x6d7990
    Record<100> macro_width, macro_height;                // 0x6dd1a0, 0x6d7920
    // A wide vehicle in column 0 or 127 can also write the bytes
    // between these tables. The first dword holds the fire2 pointer.
    Record<12> field_6d3914, field_6d7984;
    Record<128> label;                                   // 0x4dee78
    void update(StepContext&);

private:
    void draw_weapon(StepContext&);
    void choose_file(StepContext&);
    void blocks(StepContext&, int x, int y, int px, int py);
    void paste(StepContext&, int x, int y);
    void edit_buildings(StepContext&, int x, int y);
    void edit_macros(StepContext&);
    void scatter(StepContext&);
    void generate_ore(StepContext&);
    void files(StepContext&);
};
}
