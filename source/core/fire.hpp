#pragma once
#include "random.hpp"
#include <cstdint>
#include <span>

namespace legion {
// 0x40cf20(buffer, width, height): the flame texture, called by the step
// at 0x417aeb with 0x852510, 32 and 32. Draws from the effects cursor.
void animate_fire(std::span<std::uint8_t> buffer, std::int32_t width, std::int32_t height,
                  TableCursor& effects);
}
