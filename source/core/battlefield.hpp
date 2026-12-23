#pragma once
#include "objects.hpp"
#include "panels.hpp"

namespace legion {
// 0x496140 consumes a completed display queue one submission after it
// was built. The camera, clip height, particle clock and fog range persist.
struct Battlefield {
    std::int32_t height{480};
    std::int32_t minimum{}, maximum{16}; // 0x4d8a28, 0x4d8a2c
    std::int32_t camera_x{}, camera_y{}; // 0x55098c, 0x550990
    std::uint32_t count{}, clock{}, updated{10000}; // 0x4d8a30..38
    struct Particle {
        float x{}, y{}, dx{}, dy{};
        std::int32_t life{}, age{};
    };
    std::array<Particle, 512> smoke{}; // 0x54c688, stride 32
    void emit(ObjectWorld&, int x, int y, int number);
    float wind{}, velocity{}; // 0x549684, 0x550988
    // Fog, shaded sprite spans and lights share these buffers. Both
    // the one-pixel span and the last light pair can reuse old words.
    std::array<std::uint16_t, 1024> span_level{}, span_color{}; // +0xa5c, +0x125c
    // The ordinary flip passes zero at 0x493f88. The cursor still saves
    // all covered pixels in the descriptor's +0x1a5c area before drawing.
    std::array<std::uint16_t, 4096> saved{};
    std::int32_t cursor_x{}, cursor_y{};
    std::uint32_t cursor_frame{}, cursor_bank{};

    void draw_cursor(LoadingDisplay&, MissionGraphics&);
    void submit(LoadingDisplay&, const DrawQueue&, MissionGraphics&, const MissionStart&,
                ObjectWorld&, const SetupOptions&);
};
}
