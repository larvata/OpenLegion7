#pragma once
#include "sprite.hpp"
#include <functional>

namespace legion {
struct MissionGraphics;
// The post-briefing path has already hidden the software cursor at 0x40e83c.
struct LoadingDisplay {
    using Point = std::array<std::uint32_t, 2>;
    Point cursor{}, adjustment{}; // 0x8746f0, 0x4b95fc
    std::uint32_t field_8564ec{}, field_7533c8{}, busy_4b95d8{};
    std::uint32_t pointer_bank_4c4e70{}, pointer_frame_4c4e74{}; // mouse pointer sprite
    std::uint16_t field_4aea4c{}, inhibit_9e2570{};
    std::int32_t shift_4d7de4{}, shift_4d7de8{};
    Frame* back{};
    Frame* primary{};
    bool locked{true}; // 0x4d7dc0 equals the back surface
    std::function<Point()> cursor_position;
    std::function<void(const Frame&)> present;
    std::function<Frame*()> lock_back;
    Battlefield* renderer{}; // 0x4d8a24, shared selection scratch words

    void advance(std::uint32_t& count);
    void update_cursor();
    void copy_back(); // 0x493f98..0x49404b
    void flip(MissionGraphics* mission = nullptr);
};

class LoadingProgress {
public:
    LoadingProgress() = default;
    LoadingProgress(LoadingDisplay* target, std::uint32_t& counter)
        : display(target), count(&counter) {}
    void operator()() const {
        if (display) display->advance(*count);
    }

private:
    LoadingDisplay* display{};
    std::uint32_t* count{};
};
}
