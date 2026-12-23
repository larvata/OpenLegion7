#include "mission_step.hpp"
#include "player_controls.hpp"
#include <algorithm>

namespace legion {
// 0x448e00, 896 FPO bytes. The random start is only for the first
// scanline on each pass. Subsequent rows always start at zero.
void establish_computer_base(StepContext& c) {
    auto& s = c.s;
    auto& r = s.team_rows;
    auto& rng = c.cursors.effects;
    auto& step = c.step;
    const auto team = s.field_5bcd74;
    for (;;) {
        auto& xs = step.base_x_4e0ae0;
        auto& ys = step.base_y_4e0938;
        auto& scores = step.base_scores_4e0a00;
        xs.fill(0xffff);
        ys.fill(0xffff);
        scores.fill(0);
        int x = 7 * rng.mask(15), y = 7 * rng.mask(15);
        unsigned count = 0, best = 0;
        for (int pass = 0; pass < 6 && count < xs.size();) {
            const int side = std::max(4, 15 - 2 * pass);
            unsigned nearest = 0xe09c0;
            for (int i = 1; i <= std::int16_t(r.field_66ccf2); ++i) {
                const auto dx = std::int16_t(x - r.field_716640.at(i) + 3);
                const auto dy = std::int16_t(y - r.field_716660.at(i) + 3);
                nearest = std::min(nearest, unsigned(dx * dx) + unsigned(dy * dy));
            }
            bool open = true;
            for (int i = x; i < x + side && open; ++i) {
                for (int j = y; j < y + side; ++j) {
                    if (i >= 128 || j >= 128 || s.grid_8352f0[i*128+j] != 1) {
                        open = false;
                        break;
                    }
                }
            }
            // 0x448fc8 appends only successive strict improvements.
            const auto score = nearest / 1000 + 10;
            if (open && score > best) {
                xs[count] = std::uint16_t(x);
                ys[count] = std::uint16_t(y);
                scores[count++] = best = score;
            }
            x += 2;
            if (x >= 118) {
                x = 0;
                y += 2;
                if (y >= 118) {
                    y = 4 * rng.mask(7);
                    x = 4 * rng.mask(7);
                    ++pass;
                }
            }
        }
        if (!count) continue;
        unsigned choice = count - 1;
        for (unsigned i = 0; i < count; ++i) {
            if (!rng.mask(1)) continue;
            choice = i;
            if (rng.mask(3) == 2) break;
        }
        x = xs[choice];
        y = ys[choice];
        if (x >= 122 || y >= 122) continue;
        order_building(c, 0, std::int16_t(team), std::int16_t(x), std::int16_t(y));
        if (r.field_716d70.at(team) == 0xffff) continue;
        c.display.field_8564ec = 1;
        r.field_7f7df0.at(team) = 0;
        r.field_716640.at(team) = std::uint16_t(x + 2);
        r.field_716660.at(team) = std::uint16_t(y + 1);
        return;
    }
}
}
