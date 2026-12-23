#include "loading_display.hpp"
#include "battlefield.hpp"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace legion {
// 0x40f530..0x40f59d and the repeated draws between loading stages.
void LoadingDisplay::advance(std::uint32_t& count) {
    ++count;
    if (back) {
        draw_gradient(*back, 24, 376, 292, 8, {}, {}, inhibit_9e2570);
        const auto width = static_cast<std::int32_t>(292u * count) / 72;
        const auto red = 2u * (100u - count);
        const auto green = 20u + 2u * count;
        draw_gradient(*back, 24, 376, width, 8, {red, green, 0}, {red, green, 45}, inhibit_9e2570);
    }
    flip();
}

void LoadingDisplay::update_cursor() {
    // 0x450bf0 and 0x416f60 run even when there is no surface.
    if (!busy_4b95d8) {
        field_4aea4c = 1;
        busy_4b95d8 = 1;
        ++field_8564ec;
        ++field_7533c8;
        const auto point = cursor_position();
        for (unsigned i = 0; i < 2; ++i) cursor[i] = point[i] + adjustment[i];
        busy_4b95d8 = 0;
    }
}

void LoadingDisplay::copy_back() {
    if (locked && primary && back) {
        // 0x493f98..0x494045 advances only the destination for either
        // sign. The copy is contiguous, in units of four pixels.
        const auto groups = std::abs(std::int64_t(shift_4d7de4))
                          + 160 * std::abs(std::int64_t(shift_4d7de8));
        if (groups >= 76800) throw std::runtime_error("Invalid flip extent at 0x494028");
        const auto skip = static_cast<std::size_t>(groups * 4);
        std::copy_n(back->begin(), back->size() - skip, primary->begin() + skip);
        present(*primary);
        locked = false; // 0x49404b
    }
}

// 0x494060, successful RGB565 locks or no display device.
void LoadingDisplay::flip(MissionGraphics* mission) {
    update_cursor();
    if (!primary) return;
    if (locked && back && pointer_bank_4c4e70) {
        if (!mission || !renderer) throw std::runtime_error("Missing cursor descriptor at 0x4960f0");
        renderer->draw_cursor(*this, *mission);
    }
    copy_back();
    // 0x49409b..0x4940be rebinds the drawing surface via 0x496140(pixels, 0).
    back = lock_back();
    locked = true;
    if (!back) throw std::runtime_error("Unported failed back lock at 0x49409e");
}
}
