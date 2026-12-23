#include "unit_update.hpp"
#include "music_playback.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
namespace {
Building& structure(StepContext& c, int id) {
    if (unsigned(id) >= c.world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x42025e");
    return c.world.buildings[id];
}

void dim(ObjectWorld& world, int cell) {
    auto& light = world.mission.grids.grid_672d80;
    auto value = light.at(2 * cell) + 256 * light.at(2 * cell + 1);
    if (!value) return;
    --value;
    light[2 * cell] = std::uint8_t(value);
    light[2 * cell + 1] = std::uint8_t(value >> 8);
}

// 0x4207a0. Wall neighbours are inspected above, below, left, right.
// Rows of ten replacements at [EBP-0xd8] use the original wall bank.
struct Rubble {
    StepContext& c;
    ObjectWorld& world;
    MissionStart& s;
    int x, y, width, height, kind, side, pick;
    static constexpr int tiles[]{ // 0x4b5b50
        0x3ae,0x3b0,0x3c4,0x3b2,0x3ae,0xbe3,0xbf8,0x3c4,0x3ae,0xbf4,0x3c4,0x3b2,0x3ae,0xbbc,0x3c4,0x3b0
    };
    int tile(int cell) const {
        const auto& t = world.layers.t;
        return std::int16_t(t.at(2*cell) | (t.at(2*cell + 1) << 8));
    }
    void write(int cell, int value) {
        auto& t = world.layers.t;
        t.at(2*cell) = std::uint8_t(value);
        t.at(2*cell + 1) = std::uint8_t(value >> 8);
    }
    void clear(int cell, int value) {
        s.grid_8352f0.at(cell) = 1;
        s.grid_8464f0.at(cell) = 0;
        write(cell, value);
    }
    void unmark(int cell) {
        const auto packed = world.mission.inverse.at(cell);
        s.grid_78bdd0.at(std::int16_t(packed >> 16) * 128 + (packed & 4095)) = 0;
    }
    void wall() {
        const int cell = x * 128 + y;
        const int before = tile(cell);
        int result = tiles[pick];
        if (before >= 0x1073 && before <= 0x1087) result = before + 0x15;
        if (before >= 0x10bc && before <= 0x10d0) result = before - 0x34;
        clear(cell, result);
        dim(world, cell);
        unmark(cell);
        static constexpr int adjacent[][10]{
            {0xd43,0xd45,0xd48,0xd49,0xd4b,0xd4d,0,0,0,0xd57},
            {0,0xd46,0,0xd4a,0xd4c,0x966,0xd50,0,0xd54,0},
            {0xd44,0xd46,0,0,0,0,0xd4f,0xd52,0,0xd56},
            {0,0,0xd47,0,0xd4c,0,0,0xd51,0xd53,0xd55}
        };
        for (int i = 0; i < 4; ++i) {
            const int a = x + (i == 3) - (i == 2), b = y + (i == 1) - (i == 0);
            if (unsigned(a) >= 128 || unsigned(b) >= 128) continue;
            const int at = a * 128 + b;
            int t = tile(at), bank = 0x330, shape = -1;
            if (t >= 0x109d && t <= 0x10bb) {
                t -= 0xc2d;
                bank = 0x379;
            }
            if (t >= 0x1073 && t <= 0x1087) t -= 0x330;
            if (t >= 0x10bc && t <= 0x10d0) {
                t -= 0x379;
                bank = 0x379;
            }
            if (t >= 0xd43 && t <= 0xd57) shape = std::min(9, (t - 0xd43) / 2);
            else {
                constexpr int forms[]{0x470,0x471,0x472,0x47a,0x47b,0x47c,0x484,0x485,0x486,0x48e};
                for (int j = 0; j < 10; ++j) if (t == forms[j]) shape = j;
            }
            if (shape >= 0 && adjacent[i][shape]) write(at, bank + adjacent[i][shape]);
        }
    }
    // 0x420df9. The wreck slot number participates in the tile choice.
    void wreck() {
        if (width < 2 || height < 2) return;
        unsigned n = 0;
        while (n < s.field_9098b0.size() && s.field_9098b0[n] != 9999) ++n;
        if (n == s.field_9098b0.size()) return;
        const int size = width >= 4 ? 4 : 2;
        const int a = x + (width - size) / 2, b = y + (height - size/2) / 2;
        s.field_9098b0[n] = a;
        s.field_909ef0[n] = b;
        s.field_909bd0[n] = size;
        s.field_909590[n] = size / 2;
        const bool odd = (y + n) & 1;
        const int start = size == 4 ? (odd ? 0xbbf : 0xbb8) : (odd ? 0xbbd : 0xbe0);
        for (int j = 0; j < size/2; ++j)
            for (int i = 0; i < size; ++i) write((a+i)*128 + b+j, start + i + 20*j);
    }

    void run() {
        if (kind == 6) wall();
        else {
            const auto& rule = world.tables.buildings.at(kind);
            const auto part = [&](int i, int j) { return rule.i16(56 + 200*side + 20*j + 2*i); };
            for (int j = 0; j < height; ++j) {
                for (int i = 0; i < width; ++i) {
                    const int at = (x+i)*128 + y+j;
                    dim(world, at);
                    if (part(i, j) != -1) {
                        clear(at, tiles[pick]);
                        pick = world.random.draw() & 15;
                        if (world.mission.terrain == 3) write(at, 0xb7 + (pick & 1));
                    }
                    if (kind != 14) unmark(at);
                }
                redraw_radar(s, world, c.loop, c.palette);
            }
            if (world.mission.terrain == 3) return;
            // An extra row of apron tiles can be present below the building.
            if (part(0, height) == 6) {
                for (int i = 0; i < width; ++i) {
                    const int t = part(i, height);
                    if (t < 6 || t > 8) continue;
                    const int at = (x+i)*128 + y+height;
                    const int ground = tile(at);
                    if (ground >= 6 && ground <= 8) {
                        dim(world, at);
                        clear(at, tiles[pick]);
                        unmark(at);
                    }
                    pick = world.random.draw() & 15;
                }
            }
            wreck();
        }
        world.mark_rectangle(x - 1, y - 1, width + 1, height + 1);
    }
};
}

void clear_building_tiles(StepContext& c, std::int16_t id) {
    const auto& b = structure(c, id);
    Rubble{c, c.world, c.s, b.i16(24), b.i16(28), b.i16(32), b.i16(36), b.i16(4),
           b.i32(16), int(c.world.random.draw() & 15)}.run();
}

// 0x420240. The message and building count precede unlinking the AI
// node. A second light decrement is performed even on mask holes.
void remove_building(StepContext& c, std::int16_t id) {
    auto& s = c.s;
    auto& b = structure(c, id);
    auto& r = s.team_rows;
    const int team = b.i32(0), kind = b.i32(4);
    const int at = 80 * team + kind;
    if (team) --r.field_834a80.at(at);
    c.screen.field_4c1dac = 1;
    auto& current = r.field_852b20.at(at);
    if (std::int16_t(current) == id) {
        current = 0xffff;
        for (int i = 0; i <= std::int16_t(s.field_83a402); ++i) {
            const auto& other = structure(c, i);
            if (i != id && other.i32(0) && other.i32(8) && other.i32(0) == team && other.i32(4) == kind) {
                current = i;
                break;
            }
        }
    }
    if (std::int16_t(r.field_716d70.at(team)) == id) {
        r.field_716d70[team] = 0xffff;
        loss_report(c, team, true);
        auto& alerts = c.step.alerts;
        const int code = std::int16_t(s.field_75ba10) == team ? 0 : 2;
        if (alerts.field_8464ec != code) {
            alerts.field_7733f8 = 0;
            alerts.field_8464ec = code;
        }
    }
    if (kind != 1 && kind != 3 && kind != 6) {
        auto& count = r.field_85e7d0.at(team);
        if (std::int16_t(--count) <= 0 && team > 0 && team <= 6) {
            count = 0;
            if (c.world.mission.terrain != 3) loss_report(c, team, false);
        }
    }
    if (kind == 10) --r.field_77b490.at(team);
    unlink_member(c, team, id, -1);
    const auto& rule = c.world.tables.buildings.at(kind);
    for (int y = 0; y < b.i32(36); ++y)
        for (int x = 0; x < b.i32(32); ++x) {
            const auto cell = (b.i32(24) + x) * 128 + b.i32(28) + y;
            dim(c.world, cell);
            if (rule.i16(56 + 200*b.i32(16) + 20*y + 2*x) != -1) {
                s.grid_8352f0.at(cell) = 1;
                s.grid_8464f0.at(cell) = 0;
            }
        }
    b.bytes.fill(0);
    s.field_83a402 = 798;
    b.set32(12, std::int16_t(s.field_803c48) + 10);
}

// 0x42ccc0. Send command 11 or perform destruction. Only the first
// allocation tests the saved kind. Later instructions reload the
// cleared building at 0x42cf5f, 0x42cfc4 and 0x42d05d.
void destroy_building(StepContext& c, std::int16_t id) {
    auto& w = c.world;
    auto& s = c.s;
    auto& b = structure(c, id);
    if (w.mode_83e4d0 == 1 && !b.i32(4)) {
        b.set32(0x54, b.u32(0x58) << 16);
        return;
    }
    if (s.reset.field_71667c == 1) {
        if (b.i32(0) > std::int16_t(s.field_803c40) ? s.field_4aee00 != 1 : b.i32(0) != std::int16_t(s.field_668ccc))
            return;
        if (b.i32(8) != 1) return;
        auto& order = c.step.command_773410;
        order.bytes.fill(0);
        order.set16(0, id);
        order.set16(2, 0xffff);
        c.step.field_9e2d80 = 0x26;
        push_command(s.commands, order, 11, "Command ring outside 0x671a20 at 0x42cd8a");
        return;
    }
    clear_building_tiles(c, id);
    const auto kind = b.i32(4);
    const int x = b.i32(24)*32 + b.i32(32)*16, y = b.i32(28)*32 + b.i32(36)*16;
    remove_building(c, id);
    int effect = -1;
    if (kind != 6) {
        effect = w.create(11, 1, x - 16, y);
        if (effect != -1) {
            w.slots[effect].set32(0x38, (y + effect) & 3);
            w.slots[effect].set32(0x30, (x + effect) & 3);
        }
    }
    if (b.i32(4) != 6) {
        effect = w.create(32, 1, x - 8, y);
        if (effect != -1) {
            w.slots[effect].set32(0x40, 150 - (y & 7));
            w.slots[effect].set32(0x38, (x + effect) & 3);
            w.slots[effect].set32(0x30, (y + effect) & 3);
        }
    }
    const int sound = b.i32(4) ? 4 : 61;
    const int a = x >> 5, d = y >> 5;
    const int left = std::int16_t(s.field_7168ce), top = std::int16_t(s.field_71693e);
    w.audio.positional_effect(sound, left, top, a, d);
    w.audio.channel_sources.at(MissionEffects::channel(sound)) = effect;
    w.audio.positional_effect(sound, left, top, a, d);
    if (b.i32(4) != 6) {
        auto& alerts = c.step.alerts;
        auto& level = b.i32(0) == std::int16_t(s.field_668ccc) ? alerts.field_773400 : alerts.field_719fb0.at(b.i32(0));
        level = std::int32_t(std::uint32_t(level) + 95);
    }
    if (a < left-1 || d < top-1 || a > left+w.width+1 || d > top+w.height+1) return;
    const int mode = std::int16_t(c.settings.field_5474a0);
    auto& random = c.cursors.effects;
    if (b.i32(4) != 6) {
        for (int base : {5, 8}) {
            int count = mode + int(random.mask(1)) + 1;
            if (mode == 3) count *= 2;
            for (int i = 0; i < count; ++i) {
                const int px = x + int(random.mask(63)) - 32;
                const int py = y + int(random.mask(63)) - 32;
                const int k = random.mask(3);
                w.create(base + (k == 3 ? 0 : k), 1, px, py);
            }
        }
    }
    const int repeats = mode == 3 && b.i32(4) == 6 ? 6 : mode;
    for (int i = 0; i < repeats; ++i) burst(c, x, y);
}
}
