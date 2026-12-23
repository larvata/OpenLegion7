#include "player_controls.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
namespace {
using I = std::int16_t;
using W = std::uint16_t;

// 0x460114. The two wall types measure from the corner instead of the
// centre. The subtractions, shift and absolute values operate on words.
bool in_team_area(const MissionStart& s, W type, int x, int y, int width, int height) {
    if (type == 0 || type == 1 || type == 3) return true;
    const auto team = s.field_668ccc;
    const bool wall = type == 6 || type == 14;
    auto inside = [wall](I low, I high, int tile, int size) {
        const int half = I(high - low) >> 1;
        const I delta = I(tile - low - half + (wall ? 0 : size / 2));
        return (delta < 0 ? I(-delta) : delta) <= half + (wall ? 10 : 5);
    };
    return inside(I(s.field_773440.at(team)), I(s.field_77b460.at(team)), x, width) &&
           inside(I(s.field_77b470.at(team)), I(s.field_77b480.at(team)), y, height);
}

// 0x46004e. These are the preview tests. 0x421d40 can still refuse
// the position on release, including four extra terrain indices.
bool open_tile(StepContext& c, W type, int cell) {
    const auto& tiles = c.world.layers.t;
    if (c.s.grid_8352f0.at(cell) != 1) return false;
    const int tile = tiles.at(2*cell) | (tiles.at(2*cell+1) << 8);
    if (tile == 6 || tile == 7 || tile == 8 || (tile >= 0xe46 && tile < 0x102f)) return false;
    if (tile >= 0x1072 && (tile < 0x1088 || tile > 0x109c)) return false;
    return type != 3 || !(c.s.grid_8464f0.at(cell) & 15);
}

// 0x4604b1. The status reset also runs when placement fails.
void release_site(StepContext& c, int x, int y, int column) {
    auto& s = c.s;
    auto& p = c.step;
    const W type = s.field_6729b0;
    const bool repeat = type == 6 || type == 14;
    const auto placed = order_building(c, I(type), I(s.field_668ccc), I(x), I(y));
    s.field_4b5b40 = 15; // 0x41fb00
    s.field_773408 = s.field_79fde4 = 0;
    if (s.field_834f90 == 2 && !repeat) {
        if (!p.field_8564e0) s.field_83a400 = 3;
        s.field_834f90 = 0;
    }
    if (placed != -1) {
        if (!p.field_8564e0) {
            play_sample(c, 28 + (column & 1));
            auto& message = p.scratch_4e1750.bytes;
            constexpr char prefix[] = "Constructing "; // 0x4c1fd8
            std::copy_n(prefix, sizeof prefix - 1, message.begin());
            const auto name = building_name(c.text, type).text;
            const auto n = std::min<std::size_t>(40, crt_strlen(name)); // strncat, 0x49d900
            std::copy_n(name.begin(), n, message.begin() + sizeof prefix - 1);
            message[sizeof prefix - 1 + n] = 0;
            post_status(s, message, c.world.tables.buildings.at(type).i16(16));
        }
        if (!repeat) s.field_6729b0 = 0xffff;
    }
    s.input.previous_left = 0;
}
} // namespace

// 0x45fcb0. Shared by mode 2 and the headquarters construction strip.
void deploy_building(StepContext& c) {
    auto& s = c.s;
    auto& p = c.step;
    auto& m = s.input;
    auto& screen = c.screen;
    const auto& grid = c.world.mission.grids;
    const CrtArg args[]{CrtArg(text_row(c.text, 153))};
    crt_sprintf(p.scratch_4e1750.bytes, "%s", args);
    const W type = s.field_6729b0;
    const auto& rule = c.world.tables.buildings.at(type);
    const int side = I(s.team_rows.field_6df140.at(s.field_668ccc));
    const int width = rule.i16(2*side);
    int height = rule.i16(4 + 2*side);
    auto tile = [&](int i, int j) {
        const int off = 56 + 200*side + 20*j + 2*i;
        if (off < 0 || unsigned(off + 2) > rule.bytes.size())
            throw std::runtime_error("Building footprint outside 0x4bb7f0 at 0x45fd33");
        return rule.i16(off);
    };
    if (tile(0, height) == 6) ++height;
    if (p.field_4c1dcc != 0xffff) {
        if (!p.field_8564e0) c.world.mark_rectangle(I(p.field_4c1dcc), I(p.field_4c1dd0), width, height);
        p.field_4c1dcc = 0xffff;
    }
    const int rx = I(m.x) - I(screen.field_66cdc8), ry = I(m.y) - I(screen.field_66d194);
    if (screen.field_71a2d8 && rx >= 0 && ry >= 0 && rx <= 128 && ry <= 128) return;
    const int left = (I(m.x - screen.field_85e76a) >> 5) - width/2;
    const int top = (I(m.y - screen.field_85e768) >> 5) - height/2;
    if (left >= 0 && left + width <= I(screen.field_80315c) && top >= 0 && top + height <= I(screen.field_7166a4)) {
        const int x = I(s.field_7168ce) + left, y = I(s.field_71693e) + top;
        auto draw = [&](bool tiles, int frame) {
            for (int i = 0; i < width; ++i) for (int j = 0; j < height; ++j) {
                const auto index = tile(i, j);
                if (index == -1) continue;
                const I a = I(screen.field_85e76a + (left + i)*32);
                const I b = I(screen.field_85e768 + (top + j)*32);
                if (tiles) c.queue.preview(std::uint32_t(c.tiles.bank), index, a, b);
                else c.queue.animation(p.bank_77b450, I(frame), a, b);
            }
        };
        if (I(c.settings.field_5474a0) > 1 && !p.field_8564e0) draw(true, 0);
        p.field_4c1dcc = W(x);
        p.field_4c1dd0 = W(y);
        bool valid = true;
        for (int i = 0; i < width; ++i)
            for (int j = 0; j < height; ++j)
                if (tile(i, j) != -1 && !open_tile(c, type, (x+i)*128 + y+j)) valid = false;
        if (!in_team_area(s, type, x, y, width, height)) valid = false;
        bool seen = false;
        for (int j = 0; j < height; ++j) for (int i = 0; i < width; ++i) {
            if (tile(i, j) != -1 && grid.coordinate_types.at((x+i)*128 + y+j)) valid = false;
            // 0x46034a adds 129 times the column, even over an empty tile.
            if (grid.grid_66da10.at((x+i)*128 + y+i) & 1) seen = true;
        }
        valid &= seen;
        if (!p.field_8564e0) draw(false, valid);
        if (!m.left && m.previous_left && valid) release_site(c, x, y, left);
    }
    switch (s.field_6729b0) {
    case 0: p.field_6dd230 = 1; break;
    case 1: p.field_6dd230 = 4; break;
    case 3: p.field_6dd230 = 3; break;
    case 6: p.field_6dd230 = 5; break;
    default: p.field_6dd230 = 6; break;
    }
}

} // namespace legion
