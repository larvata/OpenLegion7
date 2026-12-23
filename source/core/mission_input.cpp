#include "objects.hpp"
#include "panels.hpp"
#include "mission_step.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
void MissionInput::batch(unsigned count, const Poll& poll) {
    do {
        for (unsigned i = 0; i < count; ++i) poll();
    } while (field_507364 == 1);
}

namespace {
std::uint16_t axis(MissionInput& m, std::int16_t& raw, const std::int16_t& origin, int limit,
                   const MissionInput::Poll& poll) {
    if (m.field_5474a8 == 1) {
        m.batch(1, poll);
        m.batch(1, poll);
        return raw;
    }
    m.batch(6, poll);
    if (!m.field_aa2244) return std::clamp(raw - origin, 0, limit);
    raw = std::clamp<int>(raw, 0, limit);
    return raw;
}
}

std::uint16_t MissionInput::read_x(const Poll& poll) { return axis(*this, raw_x, origin_x, 639, poll); }
std::uint16_t MissionInput::read_y(const Poll& poll) { return axis(*this, raw_y, origin_y, 479, poll); }
std::uint16_t MissionInput::read_left(const Poll& poll) {
    batch(6, poll);
    return raw_left;
}
std::uint16_t MissionInput::read_right(const Poll& poll) {
    batch(1, poll);
    batch(1, poll);
    batch(6, poll);
    return raw_right;
}

// 0x4169fe..0x416c0e
void MissionStart::initialize_input(std::uint32_t mode, MissionGraphics& graphics,
                                    LoadingDisplay& display, const std::function<void(unsigned)>& sleep_ms,
                                    const std::function<void()>& poll, StepContext* context) {
    if (static_cast<std::int16_t>(field_803c40) <= 1 && mode != 1) {
        field_668ccc = field_75ba10 = 1;
    } else {
        if (field_4aee00 == 1) {
            if (!context) throw std::logic_error("Missing startup context at 0x416a40");
            run_computer_players(*context);
        }
        field_4af6c4 = 0xffffffff;
    }
    if (!field_803c40) field_668ccc = 999;
    if (field_90a280 == 1) {
        field_4d8574 = 0;
        for (int i = 0; i < 2; ++i) {
            if (!i && display.back) display.back->fill(0);
            sleep_ms(16);
            display.update_cursor();
            if (i && display.back) display.back->fill(0);
            display.flip();
        }
    }

    auto& m = input;
    for (unsigned i = 0; i < 256; ++i) {
        m.previous_left = m.left;
        m.previous_x = m.x;
        m.previous_y = m.y;
        m.x = m.read_x(poll);
        m.y = m.read_y(poll);
        m.left = m.read_left(poll);
        m.right = m.read_right(poll);
        m.pressed = m.left && !m.previous_left;
        m.field_716632 = m.modifier_shift();
        m.field_803154 = m.modifier_control();
        m.field_67fdbc = 0xffff;
        unsigned column = 0;
        for (auto value : {graphics.screen.field_71a2d8, m.x, m.y, m.pressed, m.left, m.right,
                           field_7168ce, field_71693e, m.field_716632, m.field_803154,
                           m.field_67fdbc, std::uint16_t{1}})
            m.history[column++][i] = value;
    }
}
}
