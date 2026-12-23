#include "player_controls.hpp"
#include "unit_update.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
namespace {
using I = std::int16_t;
using W = std::uint16_t;

// The signed unit index in the indoor panel can be the sort X of a
// visible sprite. The PE then reads owner and active at +0 and +0xc
// of unrelated storage. A click can overwrite three later words.
W adjacent_word(const StepContext& c, unsigned address, const char* site,
                std::optional<W> store = {}) {
    auto bytes = [&](auto& data, unsigned at) {
        if (store) {
            data.at(at) = std::uint8_t(*store);
            data.at(at + 1) = std::uint8_t(*store >> 8);
        }
        return W(data.at(at) | data.at(at + 1) << 8);
    };
    auto records = [&](auto& rows, unsigned at) {
        const auto size = rows[0].bytes.size();
        return bytes(rows[at / size].bytes, unsigned(at % size));
    };
    auto coordinate = [&](auto& cells, unsigned at) {
        auto& cell = cells.at(at / 4);
        const auto shift = 8 * (at & 2);
        if (store) cell = (std::uint32_t(cell) & ~(0xffffu << shift)) | (std::uint32_t(*store) << shift);
        return W(std::uint32_t(cell) >> shift);
    };
    auto& s = c.s;
    auto& p = c.step;
    auto& w = c.world;
    if (address - 0x6d7990u < p.editor.macro_land.bytes.size())
        return bytes(p.editor.macro_land.bytes, address - 0x6d7990u);
    if (address - 0x6e5c50u < w.layers.cy.size())
        return bytes(w.layers.cy, address - 0x6e5c50u);
    if (address - 0x6e75c0u < 0x2ef4 * s.rows_6e75c0.size())
        return records(s.rows_6e75c0, address - 0x6e75c0u);
    if (address - 0x70e620u < w.mission.grids.grid_70e620.size())
        return bytes(w.mission.grids.grid_70e620, address - 0x70e620u);
    if (address - 0x71b600u < 0x410 * w.slots.size())
        return records(w.slots, address - 0x71b600u);
    if (address - 0x7633a0u < 4 * w.mission.forward.size()) return coordinate(w.mission.forward, address - 0x7633a0u);
    if (address - 0x77b770u < 4 * w.mission.inverse.size()) return coordinate(w.mission.inverse, address - 0x77b770u);
    if (address - 0x78fde0u < s.field_78fde0.bytes.size())
        return bytes(s.field_78fde0.bytes, address - 0x78fde0u);
    if (address - 0x79fdf0u < s.commands.field_79fdf0.bytes.size())
        return bytes(s.commands.field_79fdf0.bytes, address - 0x79fdf0u);
    if (address - 0x805df0u < 0xe0 * w.buildings.size())
        return records(w.buildings, address - 0x805df0u);
    if (address - 0x83a4d0u < s.grid_83a4d0.size()) return bytes(s.grid_83a4d0, address - 0x83a4d0u);
    if (address - 0x8464f0u < s.grid_8464f0.size()) return bytes(s.grid_8464f0, address - 0x8464f0u);
    if (address - 0x8532e0u < w.tables.vdepend.bytes.size())
        return bytes(w.tables.vdepend.bytes, address - 0x8532e0u);
    if (address - 0x92ab60u < s.commands.field_92ab60.bytes.size())
        return bytes(s.commands.field_92ab60.bytes, address - 0x92ab60u);
    if (address - 0x9e0c10u < 32 * p.lights_9e0c10.size())
        return records(p.lights_9e0c10, address - 0x9e0c10u);
    // Sort key 2188 in G14. The owner and activity words fall in the
    // vent X table. The weapon writes at +0x92..0x96 reach the Y table.
    auto& vents = w.mission.objects;
    if (address - 0xa236b0u < 4 * vents.indoor_x.size()) return coordinate(vents.indoor_x, address - 0xa236b0u);
    if (address - 0xa23840u < 4 * vents.indoor_y.size()) return coordinate(vents.indoor_y, address - 0xa23840u);
    if (address - 0xa239f0u < s.commands.field_a239f0.bytes.size())
        return bytes(s.commands.field_a239f0.bytes, address - 0xa239f0u);
    // Each 0xe008-byte buffer has an eight-byte header followed by
    // 2,048 records. Resetting its count leaves those records intact.
    const auto command = address - 0xa580c8u;
    if (command / 0xe008 < p.display_queues.size() && command % 0xe008 < 0xe000)
        return records(p.display_queues[command / 0xe008].commands, command % 0xe008);
    if (store) throw std::runtime_error(site);
    // Index -1 at 0x4626dd reads the high byte of this word in
    // the gap after the bank pointer and before the panel positions.
    if (address == 0x67fdc8) return 0;
    // Sort key 912 reaches the last effect index. 0x80431c lies
    // between the word at 0x804312 and the counts at 0x804320.
    if (address == 0x804310) return s.field_804310;
    if (address == 0x80431c) return 0;
    if (address - 0x85ef60u < 80 * c.text.rows.size() ||
        (address >= 0x87ac90 && address < 0x901490)) {
        const auto cell = std::int32_t(address - 0x8352f0u);
        return W(terrain_byte(c, cell, site) | terrain_byte(c, cell + 1, site) << 8);
    }
    // Only the random map generator at 0x46c3c0 writes the first
    // range. The second lies between 0x492bbb's clear and 0xaa2104.
    if (address - 0x75ef50u < 0x4000 || address - 0xa82104u < 0x20000) return 0;
    // 0x41a76e writes one dword at 0x90aaf0. The counters reset at
    // 0x40f60e start at 0x92ab00. B10 reaches the space between them.
    if (address >= 0x90aaf4 && address < 0x92ab00) return 0;
    // B5 reaches the 0x40000-byte gap between the eight counters
    // at 0x994980 and the next eight reset at 0x40f5d2.
    if (address >= 0x9949a0 && address < 0x9d49a0) return 0;
    // The sent entries at 0x401b84 use 8 per turn with stride 44.
    // B10 reaches past those entries, and into the separate packet
    // buffer at 0x40c253 which is only used in multiplayer.
    if (s.field_803c40 == 1 && ((address >= 0x935b60 && address < 0x994560) ||
                                (address >= 0x9eae60 && address < 0x9eee60))) return 0;
    // 0x407f27 clears 5,000 allocation pointers. The B10 view
    // reaches unused entries 3020 and 3023 at 0xa09f10 and +0xc.
    if (p.graphics_memory && address - 0xa06fe0u < 5000 * 4) {
        const auto& memory = *p.graphics_memory;
        const auto index = (address - 0xa06fe0u) / 4;
        if (index >= memory.blocks.size()) return 0;
        const auto& block = memory.blocks[index];
        if (!block.in_arena && block.separate.empty()) return 0;
        return W(memory.mission_address(index, site) >> (8 * (address & 2)));
    }
    // 0x4404e9 builds the MMission descriptions at 0xa13600 via
    // 0x404f30 only in the multiplayer setup. G5 reads row 67.
    if (s.field_803c40 == 1 && address >= 0xa13600 && address < 0xa23500) return 0;
    // The unused driver's 65,536 colours (only writer 0x493035).
    if (!w.win_direct && address - 0xaa2930u < 0x20000) return 0;
    if (address - 0xac8b10u < 32) return w.tables.resource_ac8b10.u16(address - 0xac8b10u);
    if (address - 0xad6510u < 32) return w.tables.reloc_ad6510.u16(address - 0xad6510u);
    // After SizeOfImage the QEMU fixture keeps the rest of the
    // 128-column sort range clear of input files. Native mappings
    // beyond the executable are unknown.
    if (address >= 0xade000 && address < 0xd4fe10) return 0;
    throw std::runtime_error(site);
}

// A Shift drag can restore a screen coordinate from the old stack
// slot at 0x460f10. A dead group leader can also leave -1 in 0x78bd70.
// The PE still uses this signed index for the owner, type and active
// words. Read the adjacent map or reservation bytes when reached.
W selection_word(const StepContext& c, I index, unsigned offset, const char* site) {
    if (std::size_t(index) < c.world.units.size()) return c.world.units[index].u16(offset);
    const auto address = 0x67fe10u + std::uint32_t(index) * 0x6d0u + offset;
    const auto& map = c.world.layers.o;
    const auto at = address - 0x67bd90u;
    if (at < map.size() - 1) return W(map[at] | map[at + 1] << 8);
    const auto cell = (address - 0x9014a0u) / 2;
    if (cell < c.step.field_9014a0.size()) return c.step.field_9014a0[cell];
    return adjacent_word(c, address, site);
}

void set_weapon_word(StepContext& c, I index, unsigned offset, W value, const char* site) {
    if (std::size_t(index) < c.world.units.size())
        return c.world.units[index].set16(offset, value);
    const auto address = 0x67fe10u + std::uint32_t(index) * 0x6d0u + offset;
    const auto cell = (address - 0x9014a0u) / 2;
    if (cell < c.step.field_9014a0.size()) c.step.field_9014a0[cell] = value;
    else adjacent_word(c, address, site, value);
}

struct View {
    int left, top, x, y, width, height;
    explicit View(const StepContext& c)
        : left(I(c.s.field_7168ce) * 32), top(I(c.s.field_71693e) * 32),
          x(I(c.s.input.x) - I(c.screen.field_85e76a)), y(I(c.s.input.y) - I(c.screen.field_85e768)),
          width(I(c.screen.field_80315c) * 32), height(I(c.screen.field_7166a4) * 32) {}
    bool contains(int a, int b) const { return a >= 0 && b >= 0 && a <= width && b <= height; }
};

bool visible(const StepContext& c, int x, int y) {
    return c.world.mission.grids.grid_66da10.at((x & ~31) * 4 + (y >> 5)) & 1;
}

int find_selected(const MissionStart& s, int id, bool last = false) {
    const auto& r = s.team_rows;
    int found = -1;
    for (int i = 0; i < I(r.field_6dd208); ++i) {
        if (I(s.selection(i)) != id) continue;
        found = i;
        if (!last) break;
    }
    return found;
}

void unselect_at(MissionStart& s, int at) {
    auto& r = s.team_rows;
    s.set_selection(at, s.selection(--r.field_6dd208));
    s.set_selection(r.field_6dd208, 0xffff);
}

void select_mode(StepContext& c) {
    c.s.field_834f90 = 3;
    c.s.field_66d418 = c.s.field_6729b0 = c.step.field_83a3f4 = 0xffff;
}

// 0x4673c0. The clicked unit supplies the order word +0x62. Shift
// removes a member without adding any of its peers. Neither pass
// rejects the +0x688 flag used by the left button.
void right_release(StepContext& c, int x, int y) {
    auto& s = c.s;
    auto& m = s.input;
    auto& r = s.team_rows;
    const View v(c);
    if (!v.contains(x, y)) return;
    x += v.left;
    y += v.top;
    if (!visible(c, x, y)) return;
    auto candidate = [&](const Unit& u) {
        return u.u16(0) && u.u16(0xc) && u.u16(0x65c) && u.u16(0) == s.field_668ccc;
    };
    int hit = -1, best = 0;
    for (int i = 0; i <= I(s.field_6e5b38); ++i) {
        const auto& u = unit_row(c.world, i, "Unit outside 0x67fe10 at 0x467485");
        if (!candidate(u)) continue;
        const int left = u.i16(0x65e) + v.left, top = u.i16(0x660) + v.top;
        if (x < left || y < top || x > left + 2 * (u.i16(0x666) >> 1) || y > top + 2 * (u.i16(0x668) >> 1))
            continue;
        if (best > u.i16(0x1e)) continue;
        hit = i;
        best = u.i16(0x1e);
    }
    if (hit < 0) return;
    const auto order = c.world.units[hit].u16(0x62);
    auto& count = r.field_6dd208;
    if (!m.field_716632) {
        s.field_78bd70 = s.field_858514 = W(hit);
        count = 0;
    }
    c.screen.field_4c1dac = 1;
    s.field_66d418 = 0xffff;
    for (int i = 0; i <= I(s.field_6e5b38); ++i) {
        const auto& u = c.world.units[i];
        if (!candidate(u) || I(count) > 39) continue;
        const int at = find_selected(s, i);
        if (at < 0) {
            if (!m.field_716632 && u.u16(0x62) == order) r.field_6df160.at(count++) = W(i);
        } else if (i == hit && m.field_716632) {
            unselect_at(s, at);
            if (s.field_78bd70 == i) s.field_78bd70 = I(count) > 0 ? r.field_6df160[0] : 0xffff;
            if (!count) s.field_78bd70 = 0xffff;
            m.right = 0;
            break;
        }
    }
    select_mode(c);
    if (!c.step.field_8564e0) {
        s.field_83a400 = 3;
        c.step.field_4c1db8 = 1;
        s.field_6682e0.fill(0);
    }
    m.previous_right_8056c0 = 0;
}

int extent(int a, int b) {
    const auto d = I(a - b);
    return d < 0 ? I(-d) : d;
}

// 0x460948. The first corner is stored in map pixels, so scrolling
// moves the displayed rectangle without changing its anchor.
void draw_drag(StepContext& c, const View& v) {
    auto& p = c.step;
    if (p.field_4c1dd4 == -1 || p.field_4c1dd8 == -1) return;
    I x = I(p.field_4c1dd4 - v.left), y = I(p.field_4c1dd8 - v.top);
    I x2 = I(v.x), y2 = I(v.y);
    const auto dx = extent(x2, x), dy = extent(y2, y);
    if (dx < 4 && dy < 4) return;
    if (x > x2) std::swap(x, x2);
    if (y > y2) std::swap(y, y2);
    c.queue.rectangle(x, y, x2, y2, -1);
    const auto left = I(c.s.field_7168ce + (x >> 5)), top = I(c.s.field_71693e + (y >> 5));
    const auto w = I((dx >> 5) + 2), h = I((dy >> 5) + 2);
    c.world.mark_rectangle(left, top, w, 1);
    c.world.mark_rectangle(left, top, 1, h);
    c.world.mark_rectangle(I(c.s.field_7168ce + (x2 >> 5)), top, 1, h);
    c.world.mark_rectangle(left, I(c.s.field_71693e + (y2 >> 5)), w, 1);
}

// 0x460bb0. This scan accepts inactive rows and converts team 99 before
// checking the selection limit. The click scan below does neither.
void release_drag(StepContext& c, const View& v, I x, I y, I x2, I y2, MissionStep::DragStack::Slot& backup) {
    auto& s = c.s;
    auto& r = s.team_rows;
    auto& p = c.step;
    if (x > x2) std::swap(x, x2);
    if (y > y2) std::swap(y, y2);
    const auto ox = I(c.screen.field_85e76a) - v.left, oy = I(c.screen.field_85e768) - v.top;
    const int left = I(x + ox) + v.left, top = I(y + oy) + v.top;
    const int right = I(x2 + ox) + v.left, bottom = I(y2 + oy) + v.top;
    auto& count = r.field_6dd208;
    if (!s.input.field_716632) {
        backup = s.field_78bd70 | (std::uint32_t(count) << 16); // ESP +0x10, +0x12
        s.field_78bd70 = 0xffff;
        count = 0;
    }
    for (int i = 0; i <= I(s.field_6e5b38); ++i) {
        auto& u = unit_row(c.world, i, "Unit outside 0x67fe10 at 0x460c44");
        if ((u.u16(0) != s.field_668ccc && u.u16(0) != 99) || (u.u32(0x688) & 0x800)) continue;
        const int hw = I(u.u16(0x666) - 4) >> 1, hh = I(u.u16(0x668) - 4) >> 1;
        const int a = u.u16(0x65c) ? I(u.i16(0x65e) + hw + v.left) : u.i16(0x1a);
        const int b = u.u16(0x65c) ? I(u.i16(0x660) + hh + v.top) : u.i16(0x1e);
        if (!visible(c, a, b) || right < a - hw || bottom < b - hh || left > a + hw || top > b + hh) continue;
        if (u.u16(0) == 99) u.set16(0, s.field_668ccc);
        if (!count && s.field_78bd70 != 0xffff &&
            selection_word(c, I(s.field_78bd70), 0, "Unit outside 0x67fe10 at 0x460df7") == s.field_668ccc) {
            s.field_8042fc = 1;
            select_mode(c);
            r.field_6df160[count++] = s.field_78bd70;
        }
        if (I(count) > 39 || find_selected(s, i) >= 0) continue;
        s.field_8042fc = 1;
        r.field_6df160.at(count++) = W(i);
        if (s.field_78bd70 != 0xffff) continue;
        c.screen.field_4c1dac = 1;
        select_mode(c);
        s.field_78bd70 = W(i);
        if (!p.field_8564e0) p.field_4c1db8 = 1;
        s.field_6682e0.fill(0);
    }
    if (s.field_78bd70 == 0xffff) {
        if (!backup) throw std::runtime_error("Unwritten selection backup at 0x460f10");
        s.field_78bd70 = W(*backup);
        count = W(*backup >> 16);
    } else {
        c.screen.field_4c1dac = 1;
        s.field_716674 = 0xffff;
    }
    s.field_858514 = s.field_78bd70;
    if (count == 1 && r.field_6df160[0] != 0xffff) s.field_78bd70 = r.field_6df160[0];
}

} // namespace

CrtArg unit_name(const StepContext& c, unsigned type, unsigned side) {
    const auto& rule = c.world.tables.units.at(type);
    const auto address = rule.u32(0x30 + 4 * side);
    if (!address) return CrtArg::null_pointer();
    if (address < 0x85ef60 || (address - 0x85ef60) % 80)
        throw std::runtime_error("Name pointer outside GameText at 0x46167f");
    return CrtArg(text_row(c.text, (address - 0x85ef60) / 80));
}

namespace {
// 0x461191 and 0x46162f format into the same 0x4e1658 buffer.
void selected_status(StepContext& c, CrtArg name, bool enemy, int unit_type = -1) {
    auto& data = c.step.scratch_4e1658.bytes;
    c.step.field_4c1db8 = 1;
    if (enemy) {
        const CrtArg args[]{CrtArg(text_row(c.text, 156)), CrtArg(text_row(c.text, 157)), name};
        crt_sprintf(data, "%s %s %s.", args);
    } else {
        const CrtArg args[]{CrtArg(text_row(c.text, 156)), name};
        crt_sprintf(data, "%s %s.", args);
        if (unit_type == 19) play_sample(c, 51);
        if (unit_type >= 0) play_sample(c, 11);
    }
    post_status(c.s, data, 80);
    c.s.field_83a400 = 3;
}

enum class HitTest { select, hover, order };

int building_hit(StepContext& c, int x, int y, HitTest test = HitTest::select) {
    for (int i = 0; i <= I(c.s.field_83a402); ++i) {
        if (unsigned(i) >= c.world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x461040");
        const auto& b = c.world.buildings[i];
        if (!b.u32(0) || !b.u32(8) || b.u32(4) == 1) continue;
        const int dx = x - b.i32(0x18) * 32, dy = y - b.i32(0x1c) * 32;
        if (dx < 0 || dy < 0 || dx >= b.i32(0x20) * 32 || dy >= b.i32(0x24) * 32) continue;
        if (test != HitTest::select && !(c.s.grid_8464f0.at((x >> 5)*128 + (y >> 5)) & 15)) continue;
        if (test == HitTest::hover) return i;
        const auto& rule = c.world.tables.buildings.at(b.u32(4));
        if (rule.i16(56 + 200 * b.u32(0x10) + 20 * (dy >> 5) + 2 * (dx >> 5)) != -1) return i;
    }
    return -1;
}

void select_building(StepContext& c, int i) {
    auto& s = c.s;
    const auto& b = c.world.buildings[i];
    s.field_858514 = s.field_66d418 = W(i);
    s.field_78bd70 = s.field_6729b0 = s.field_716674 = 0xffff;
    s.field_834f90 = c.screen.field_4c1dac = 1;
    c.step.field_83a3f4 = c.world.tables.buildings.at(b.u32(4)).u16(0x2c) ? 0xffff : 0;
    if (!c.step.field_8564e0) selected_status(c, building_name(c.text, b.u32(4)), b.i32(0) != I(s.field_668ccc));
    s.field_6682e0.fill(0);
}

// 0x461238. Screen-space hit boxes use the raw mouse position here,
// after the terrain and building tests have subtracted the view origin.
int unit_hit(StepContext& c, const View& v) {
    const int x = I(c.s.input.x + v.left), y = I(c.s.input.y + v.top);
    int best = 0, hit = -1;
    for (int i = 0; i <= I(c.s.field_6e5b38); ++i) {
        const auto& u = unit_row(c.world, i, "Unit outside 0x67fe10 at 0x46128d");
        if (!u.u16(0) || !u.u16(0xc) || (u.u32(0x688) & 0x800)) continue;
        const int w = u.i16(0x666), h = u.i16(0x668);
        int left = u.i16(0x1a), top = u.i16(0x1e);
        int right = left + (w >> 1), bottom = top + (h >> 1);
        if (u.u16(0x65c)) {
            left = u.i16(0x65e) + u.i16(0x662) / 8 + v.left;
            top = u.i16(0x660) + u.i16(0x664) / 8 + v.top;
            right = left + w;
            bottom = top + h;
            if (u.u16(2) == 20) {
                left += 32;
                right -= 32;
            }
        }
        if (x < left || y < top || x > right || y > bottom || best > u.i16(0x1e)) continue;
        hit = i;
        best = u.i16(0x1e);
    }
    return hit;
}

void select_unit(StepContext& c, int hit) {
    auto& s = c.s;
    auto& r = s.team_rows;
    auto& count = r.field_6dd208;
    const auto& u = c.world.units[hit];
    const bool enemy = u.u16(0) != s.field_668ccc;
    if (s.input.field_716632) {
        if (!count && s.field_78bd70 != 0xffff &&
            selection_word(c, I(s.field_78bd70), 0, "Unit outside 0x67fe10 at 0x46141d") == s.field_668ccc)
            r.field_6df160[count++] = s.field_78bd70;
        s.input.field_716632 = 0;
        if (I(count) <= 39 && !enemy) {
            const int at = find_selected(s, hit, true);
            if (at < 0) {
                r.field_6df160.at(count++) = W(hit);
            } else {
                unselect_at(s, at);
                if (!count && s.field_78bd70 != 0xffff) {
                    c.screen.field_4c1dac = 1;
                    s.field_78bd70 = s.field_858514 = r.field_6df160[0];
                    return;
                }
            }
        }
    } else {
        count = 0;
        if (!enemy) r.field_6df160[count++] = W(hit);
    }
    c.screen.field_4c1dac = 1;
    select_mode(c);
    s.field_858514 = s.field_78bd70 = W(hit);
    if (enemy) {
        for (int i = 0; i <= I(s.field_6e5b38); ++i) {
            const auto& a = unit_row(c.world, i, "Unit outside 0x67fe10 at 0x4615d0");
            if (a.u16(0) == s.field_668ccc && a.u16(0xc) && (a.u32(0x688) & 0x2000) && !a.u16(0x26))
                order_vehicle(c, I(i), 21, u.i16(0), 0, 0, 0);
        }
    }
    if (c.step.field_8564e0) return;
    s.field_6682e0.fill(0);
    selected_status(c, unit_name(c, u.u16(2), u.u16(4)), enemy, u.u16(2));
}

void left_button(StepContext& c, MissionStep::DragStack::Slot& backup) {
    auto& s = c.s;
    auto& p = c.step;
    const View v(c);
    const I x = I(v.x), y = I(v.y);
    if (s.input.left && s.input.previous_left) return draw_drag(c, v);
    if (!v.contains(x, y)) return;
    const I mx = I(x + v.left), my = I(y + v.top);
    if (s.input.left) {
        p.field_4c1dd4 = mx;
        p.field_4c1dd8 = my;
        return;
    }
    if (p.field_4c1dd4 != -1) {
        const I a = I(p.field_4c1dd4), b = I(p.field_4c1dd8);
        p.field_4c1dd4 = -1;
        if (extent(mx, a) >= 4 || extent(my, b) >= 4) return release_drag(c, v, a, b, mx, my, backup);
    }
    if (!visible(c, mx, my)) return;
    const int building = building_hit(c, mx, my);
    if (building != -1) select_building(c, building);
    const int unit = unit_hit(c, v);
    if (unit != -1) select_unit(c, unit);
    if (!s.field_834f90) p.field_6dd230 = 7;
}

} // namespace

// 0x460680. Group recall increments the output count on a -1 source
// slot without writing to that destination.
void normal_controls(StepContext& c, MissionStep::DragStack::Slot& backup) {
    auto& s = c.s;
    auto& m = s.input;
    auto& r = s.team_rows;
    auto& p = c.step;
    const int group = int(m.field_67fdbc) - 2;
    if (group >= 0 && group < 10 && std::int16_t(r.field_67fde0[std::size_t(group)]) > 0) {
        m.field_67fdbc = s.field_858514 = s.field_78bd70 = 0xffff;
        std::uint16_t count = 0;
        for (int i = 0; i < std::int16_t(r.field_67fde0[std::size_t(group)]); ++i) {
            const auto id = r.field_66cdd0.at(std::size_t(40 * group + i));
            if (id != 0xffff) {
                const auto& u = unit_row(c.world, id, "Unit outside 0x67fe10 at 0x46076f");
                if ((u.u32(0x688) & 0x800) || u.u16(0) != s.field_668ccc || !u.i16(0xc) || !u.i16(0)) continue;
                r.field_6df160.at(count) = id;
                if (s.field_78bd70 == 0xffff) {
                    c.screen.field_4c1dac = 1;
                    s.field_834f90 = 3;
                    p.field_83a3f4 = 0xffff;
                    s.field_78bd70 = s.field_858514 = id;
                    s.field_6682e0.fill(0);
                }
            }
            ++count;
        }
        r.field_6dd208 = count;
        if (!p.field_8564e0) post_status(s, text_row(c.text, 155), 120);
        return;
    }
    if (!m.right && m.previous_right_8056c0) {
        p.field_4c1dd4 = p.field_4c1dd8 = -1;
        const View v(c);
        return right_release(c, v.x, v.y);
    }
    if (m.left || m.previous_left) return left_button(c, backup);
    p.field_4c1dd4 = p.field_4c1dd8 = -1;
}

namespace {
// 0x464ee0 and 0x463c3b both use a half-open box, even when the
// unit has no visible sprite. Only the hover scan filters cloaked units.
int order_target(StepContext& c, const View& v, int x, int y, bool hover) {
    auto& s = c.s;
    for (int i = 0; i <= I(s.field_6e5b38); ++i) {
        const auto& u = unit_row(c.world, i, "Unit outside 0x67fe10 at 0x464fc0");
        if (!u.u16(0) || !u.u16(0xc)) continue;
        if (hover) {
            if (u.u16(0) != s.field_668ccc && u.u16(0x652) && !s.reset.counters_40f5f6[2].at(s.field_668ccc) &&
                u.i16(0x654) > 20) continue;
            if (!v.contains((u.i32(0x18) >> 21) * 32 - v.left, (u.i32(0x1c) >> 21) * 32 - v.top)) continue;
        } else if (i == s.field_858514 || i == s.field_78bd70) continue;
        const auto left = u.i16(0x65e) + u.i16(0x662) / 8 + v.left;
        const auto top = u.i16(0x660) + u.i16(0x664) / 8 + v.top;
        const auto margin = u.u16(2) == 20 ? 32 : 0;
        if (x >= I(left + margin) && x < I(left + u.i16(0x666) - margin) &&
            y >= I(top) && y < I(top + u.i16(0x668))) return i;
    }
    return -1;
}

// 0x464f39 includes the far edge. 0x463b04 excludes it.
bool radar_target(StepContext& c, I& x, I& y, bool hover) {
    if (!c.screen.field_71a2d8) return false;
    const int a = x - I(c.screen.field_66cdc8), b = y - I(c.screen.field_66d194);
    const int limit = hover ? 128 : 127;
    if (a < 0 || b < 0 || a > limit || b > limit) return false;
    const auto value = c.world.mission.forward.at(128 * a + b);
    const int bias = hover ? 16 : 0;
    x = I((value >> 16) * 32 + bias);
    y = I(value * 32 + bias);
    return true;
}

// 0x41f17a and 0x45f455 use the same availability check.
bool indoor_available(const StepContext& c, const char* owner, const char* active) {
    const auto follow = I(c.s.field_78bd70);
    return follow != -1 && selection_word(c, follow, 0, owner) == c.s.field_668ccc &&
           selection_word(c, follow, 0xc, active);
}
} // namespace

bool has_indoor_weapons(const StepContext& c) {
    return indoor_available(c, "Unit outside 0x67fe10 at 0x41f195", "Unit outside 0x67fe10 at 0x41f1a2");
}

W order_cursor(StepContext& c) {
    auto& s = c.s;
    const View v(c);
    I x = I(s.input.x), y = I(s.input.y);
    if (!radar_target(c, x, y, true)) {
        x = I(v.left + v.x);
        y = I(v.top + v.y);
    }
    auto unit = order_target(c, v, x, y, true);
    auto building = unit < 0 ? building_hit(c, x, y, HitTest::hover) : -1;
    if (s.field_78bd70 == 0xffff && s.field_858514 != 0xffff &&
        s.field_858514 < c.world.buildings.size() && c.world.buildings[s.field_858514].i32(4) == 10) {
        building = -1;
        if (unit >= 0 && c.world.units[unit].u16(0) == s.field_668ccc) unit = -1;
    }
    int result = 2;
    if (unit >= 0) {
        const auto& u = c.world.units[unit];
        result = 4;
        if (u.u16(0) == s.field_668ccc) {
            const auto kind = selection_word(c, I(s.field_78bd70), 2, "Unit outside 0x67fe10 at 0x4652c7");
            result = kind == 17 && u.u16(2) != 17 ? 20 : -1;
        } else if (u.u16(0x652) && u.i16(0x654) >= 120) {
            result = -1;
        }
        if (s.team_rows.field_6dd208 ? find_selected(s, unit) >= 0 : s.field_78bd70 == unit) result = 3;
    } else if (building >= 0) {
        result = c.world.buildings[building].i32(0) == I(s.field_668ccc) ? -1 : 4;
    }
    return visible(c, x, y) ? W(result) : 2;
}

namespace {
void order_labels(StepContext& c, int order) {
    auto& s = c.s;
    auto& p = c.step;
    auto& m = s.input;
    auto& q = c.queue;
    const int x = I(p.field_4e0d5c), y = I(p.field_4e1578);
    if (!p.field_8564e0) {
        s.field_77b762 = s.field_8042fc = 0;
        if (order == 1) q.animation(p.bank_7ffed4, 0, x - 24, y - 22);
        if (order == 2) q.animation(p.bank_8532d0, 0, x - 38, y - 22);
        if (order == 7) q.animation(p.bank_671a10, 0, x - 20, y - 24);
    }
    const auto& screen = c.screen;
    int left = I(x + 18), top = I(y - 16);
    if (left + 78 >= I(screen.field_762f60)) left = I(x - 96);
    if (top + 40 >= I(screen.field_85e774)) top = I(y - 58);
    left = std::max(left, 2);
    top = std::max(top, 2);
    const int dx = I(left - screen.field_66cdc8), dy = I(top - screen.field_66d194);
    if (dx >= 0 && dy >= 0 && dx < 128 && dy < 128 && screen.field_71a2d8)
        left = I(screen.field_66cdc8 + 134);
    p.field_4e1080 = W(left);
    p.field_4e0c10 = W(top);
    auto& choice = p.field_4e12d4;
    if (!p.field_8564e0) {
        // 0x494990 is a RET. 0x493670 is 0x4935e0 with a negated colour.
        q.box(left - 1, top - 1, 78, 38, -137);
        c.world.mark_rectangle(I(s.field_7168ce + (left >> 5) - 1), I(s.field_71693e + (top >> 5) - 1), 4, 6);
        const int row = order == 7 ? 178 : 174;
        for (int i = 0; i < 4; ++i)
            q.text(p.fonts, text_row(c.text, row + i), p.bank_6683e0, left, I(top - 3 + i * 10));
        q.box(left, I(top + I(choice) * 10), 76, 6, -7);
        if (p.field_4c1fc0 < 30000) p.field_4c1fc0 = 30000;
    }
    if (left <= I(m.x) && I(m.x) <= left + 78) {
        const int i = (I(m.y) - top) / 10;
        if (i >= 0 && i <= 3) choice = W(i);
        if (m.field_716632) s.field_859580 = W(i);
    }
    if (I(choice) < 0) choice = 3;
    if (I(choice) > 3) choice = 0;
}

// 0x463fef. Each accepted row gets both VehicleOrders and the state
// change. Move orders reserve successive offsets for all but the leader.
void send_orders(StepContext& c, int order, int building, int unit, I x, I y) {
    auto& s = c.s;
    auto& r = s.team_rows;
    auto& w = c.world;
    auto issue = [&](W id, I a, I b) {
        if (id == 0xffff) return;
        const auto& u = unit_row(w, id, "Unit outside 0x67fe10 at 0x464017");
        if (u.u32(0x688) & 0x800) return;
        order_vehicle(c, I(id), I(order), I(building), I(unit), a, b);
        set_unit_state(c, I(id), I(c.step.field_4e164c));
    };
    if (!r.field_6dd208) return issue(s.field_858514, x, y);
    if (x != -1 && y != -1 && s.grid_8352f0.at((x >> 5) * 128 + (y >> 5)) != 1) {
        // ESI still holds the building loop's exit index at 0x46409f.
        const I index = I(std::max(0, I(s.field_83a402) + 1));
        const auto pos = find_good_dest(s, w, index, x, y);
        x = I(pos << 5);
        y = I((pos >> 16) << 5);
    }
    if (order != 1 || x == -1) {
        for (int i = 0; i < I(r.field_6dd208); ++i) issue(s.selection(i), x, y);
        return;
    }
    issue(r.field_6df160[0], x, y);
    int start = 0;
    for (int i = 1; i < I(r.field_6dd208); ++i) {
        const auto id = s.selection(i);
        if (id == 0xffff) continue;
        if (start >= 40) {
            issue(id, x, y);
            continue;
        }
        for (int k = start; k < 40; ++k) {
            const int dx = w.tables.destination_x.i16(2*k), dy = w.tables.destination_y.i16(2*k);
            const int cell = ((x >> 5) + dx) * 128 + (y >> 5) + dy;
            // 0x464221 probes offsets even beyond column zero or 127.
            if (terrain_byte(c, cell, "Unknown formation cell at 0x464221") != 1) continue;
            issue(id, I(x + dx*32), I(y + dy*32));
            start = k + 1;
            break;
        }
    }
}

// 0x463550. Press saves the screen point, hold changes the state menu,
// release targets the original point even if the mouse has since moved.
void issue_order(StepContext& c, int order) {
    auto& s = c.s;
    auto& p = c.step;
    auto& m = s.input;
    auto& r = s.team_rows;
    auto& w = c.world;
    auto& choice = p.field_4e12d4;
    p.field_6dd230 = 11;
    if (!p.field_8564e0) {
        const auto& lead = unit_row(w, I(s.field_858514), "Unit outside 0x67fe10 at 0x4635a6");
        s.field_77b762 = order == 2 ? 3 : 2;
        if (order == 7)
            s.field_77b762 = lead.u16(2) == 42 && !lead.u32(0x2c) && !lead.u32(0x30) && !lead.u16(0x62) ? 5 : 4;
        if (order == 8) {
            s.field_77b762 = 9;
            choice = 0;
        }
        if (order == 2 && lead.u16(2) == 42) {
            order = 1;
            s.field_77b762 = 2;
        }
    }
    if (m.left) {
        if (!m.previous_left) {
            p.field_4e0d5c = m.x;
            p.field_4e1578 = m.y;
            choice = s.field_859580;
            if (!p.field_8564e0) {
                p.field_4c1fc0 = 30000;
                s.field_8042fc = 1;
            }
        } else if (order != 8) order_labels(c, order);
        return;
    }
    if (!m.previous_left) return;
    s.field_8042fc = 1;
    p.field_4e1080 = p.field_4e0d5c;
    p.field_4e0c10 = p.field_4e1578;
    if (choice == 3) {
        p.field_83a3f4 = 0xffff;
        if (!p.field_8564e0) s.field_77b762 = 0;
        return;
    }
    const View v(c);
    I x = I(p.field_4e0d5c), y = I(p.field_4e1578);
    if (!radar_target(c, x, y, false)) {
        x = I(x - c.screen.field_85e76a);
        y = I(y - c.screen.field_85e768);
        if (!v.contains(x, y)) return;
        x = I(x + v.left);
        y = I(y + v.top);
    }
    if (x < 0 || y < 0 || x >= 4096 || y >= 4096) return;
    const int unit = order_target(c, v, x, y, false);
    const int building = unit < 0 ? building_hit(c, x, y, HitTest::order) : -1;
    if (unit < 0 && building < 0) {
        x = I((x & ~31) + 16);
        y = I((y & ~31) + 16);
    } else {
        if (unit >= 0) w.units[unit].set16(0x66c, 90);
        if (building >= 0) w.buildings[building].set32(0xc0, 90);
        x = y = -1;
    }
    if (choice <= 2 && order != 8) {
        constexpr int states[]{1, 3, 2};
        p.field_4e164c = W((order == 7 ? 0 : order == 1 ? 3 : 6) + states[choice]);
    }
    send_orders(c, order, building, unit, x, y);
    if (!p.field_8564e0) {
        if (c.cursors.effects.mask(3) == 3) {
            const int roll = c.cursors.effects.mask(3);
            if (r.field_6df160[0] != 0xffff &&
                unit_row(w, r.field_6df160[0], "Unit outside 0x67fe10 at 0x464395").u16(2) == 19) play_sample(c, 51);
            const int n = I(r.field_6dd208);
            play_sample(c, !roll ? 11 : roll == 3 ? 36 : n <= 1 ? 35 : n > 4 ? 34 : 11);
        }
        s.field_77b762 = 0;
        s.field_8042fc = 1;
        s.field_7733b0 = s.field_83a400 = 3;
    }
    p.field_83a3f4 = 0xffff;
}

// 0x462af9. The bars and buttons are drawn before the mouse test.
// The button positions are local to this call. An unavailable entry
// keeps the 999 sentinel regardless of the user's level.
struct Abilities {
    std::array<int, 8> top{};

    void draw(StepContext& c, const Unit& lead) {
        const int height = c.settings.field_5474a4 == 1 ? 12 : 9;
        const auto& data = c.world.tables.abilities;
        const auto bank = c.step.bank_6683e0;
        Record<256> bars;
        const int n = lead.i16(0x676) / 2;
        if (n >= int(bars.bytes.size())) throw std::runtime_error("Ability label outside stack at 0x462b15");
        std::fill_n(bars.bytes.begin(), std::max(n, 0), '-');
        c.queue.box(518, 70, 84, height, -1);
        c.queue.text(c.step.fonts, bars.bytes, bank, 520, 71);
        const auto x = I(c.s.field_7168ce + 16);
        c.world.mark_rectangle(x, I(c.s.field_71693e + 2), 4, 2);
        for (int i = 0, y = 80; i < 8; ++i, y += height + 1) {
            if (lead.i16(0xae) < data.i16(160 + 2*i)) continue;
            if (data.i16(176 + 2*i) <= lead.i16(0x676)) {
                top[i] = y;
                c.queue.box(518, y, 114, height, -1);
                c.queue.text(c.step.fonts, std::span(data.bytes).subspan(20*i), bank, 520, y + 1);
            }
            c.world.mark_rectangle(x, I(c.s.field_71693e + (y >> 5)), 4, 2);
        }
    }

    void pick(StepContext& c, Unit& lead) const {
        auto& s = c.s;
        auto& m = s.input;
        const int x = I(m.x), y = I(m.y);
        for (int i = 0; i < 8; ++i) {
            if (!top[i] || x < 518 || x > 632 || y < top[i] || y > top[i] + 10) continue;
            c.step.field_83a3f4 = 0xffff;
            if (m.left || !m.previous_left) return;
            lead.set16(0x676, lead.u16(0x676) - c.world.tables.abilities.u16(176 + 2*i));
            if (i >= 2) return;
            for (int j = 0; j <= I(s.field_6e5b38); ++j) {
                auto& u = unit_row(c.world, j, "Unit outside 0x67fe10 at 0x4630e3");
                if (!u.u16(0) || !u.u16(0xc) || !u.u16(0x65c) || (u.u16(0) == s.field_668ccc) != (i == 1)) continue;
                u.set16(0xa0, i ? 0xffff : s.field_858514);
                u.set16(0xa2, 0xffff);
                u.set16(0xa4, i ? 0xffff : s.field_858514);
                u.set16(0xa6, 0xffff);
                apply_damage(c, -1, j, i ? std::uint32_t(-u.i16(0x14) * 16384) : 0x20000);
            }
            return;
        }
        c.step.field_83a3f4 = order_cursor(c);
    }
};

// 0x462e1f. Unlike 0x460680 this recall skips -1 entries entirely.
void group_key(StepContext& c, int group) {
    auto& s = c.s;
    auto& r = s.team_rows;
    auto& count = r.field_6dd208;
    auto& stored = r.field_67fde0[group];
    auto friendly = [&](int id) {
        if (id == 0xffff) return false;
        const auto& u = unit_row(c.world, id, "Unit outside 0x67fe10 at 0x462e82");
        return u.u16(0) == s.field_668ccc && u.u16(0xc);
    };
    s.input.field_67fdbc = 0xffff;
    if (s.input.field_803154 && I(count) > 0) {
        stored = 0;
        for (int i = 0; i < I(count); ++i) {
            const auto id = s.selection(i);
            if (friendly(id)) r.field_66cdd0.at(group * 40 + stored++) = id;
        }
        if (!c.step.field_8564e0) post_status(s, text_row(c.text, 172), 120);
    } else if (I(stored) > 0) {
        count = 0;
        s.field_858514 = s.field_78bd70 = 0xffff;
        for (int i = 0; i < I(stored); ++i) {
            const auto id = r.field_66cdd0.at(group * 40 + i);
            if (!friendly(id)) continue;
            r.field_6df160.at(count++) = id;
            if (s.field_78bd70 == 0xffff) s.field_78bd70 = s.field_858514 = id;
        }
        if (!c.step.field_8564e0) post_status(s, text_row(c.text, 173), 120);
    }
}

// 0x4626b0. The unit kind is read before the hidden/dead member
// fallback. The health divisions at 0x462ac0 and 0x462cd5 have no
// consumer except the divide fault. 0x4c1da8 is a read-only zero.
void selected_controls(StepContext& c) {
    auto& s = c.s;
    auto& p = c.step;
    auto& r = s.team_rows;
    auto& m = s.input;
    auto& action = p.field_83a3f4;
    auto selected = [&]() -> Unit& {
        return unit_row(c.world, I(s.field_858514), "Unit outside 0x67fe10 at 0x4626b0");
    };
    auto clear_cursor = [&] {
        if (!p.field_8564e0) s.field_77b762 = 0;
    };
    auto cancel = [&] {
        s.field_858514 = s.field_78bd70 = action = 0xffff;
        s.field_834f90 = 0;
        clear_cursor();
    };
    s.field_66d418 = 0xffff;
    auto primary = [&](unsigned offset, const char* site) {
        return selection_word(c, I(s.field_858514), offset, site);
    };
    const int kind = primary(2, "Unit outside 0x67fe10 at 0x4626d6");
    if (primary(0x688, "Unit outside 0x67fe10 at 0x4626dd") & 0x800) {
        if (I(r.field_6dd208) <= 0) return cancel();
        s.field_858514 = s.field_78bd70 = r.field_6df160[0];
    }
    if (!primary(0, "Unit outside 0x67fe10 at 0x462774") ||
        !primary(0xc, "Unit outside 0x67fe10 at 0x46277e")) {
        if (I(r.field_6dd208) <= 0) return cancel();
        s.field_78bd70 = 0xffff;
        s.field_858514 = r.field_6df160[0];
    }
    auto check_health = [](const Unit& u, const char* site) {
        if (u.u16(0x65c) && !u.u16(0x14)) throw std::runtime_error(site);
    };
    Abilities abilities;
    if (!r.field_6dd208) {
        const auto& u = selected();
        check_health(u, "Unit health divide fault at 0x462ac0");
        if (!p.field_8564e0 && u.u16(0x65c) && u.u16(0x674)) abilities.draw(c, u);
    } else {
        for (int i = 0; i < I(r.field_6dd208); ++i) {
            const int id = s.selection(i);
            if (id != 0xffff) check_health(unit_row(c.world, id, "Unit outside 0x67fe10 at 0x462c86"),
                                           "Unit health divide fault at 0x462cd5");
        }
    }
    // The first slot can itself be -1 even with a positive group
    // count. 0x462d0b rereads the owner through that index.
    if (primary(0, "Unit outside 0x67fe10 at 0x462d0b") != s.field_668ccc) {
        clear_cursor();
        return normal_controls(c, p.drag.unit);
    }
    p.field_6dd230 = 9;
    if (!kind) {
        p.field_6dd230 = 10;
        clear_cursor();
        return normal_controls(c, p.drag.unit);
    }
    const int group = I(m.field_67fdbc) - 2;
    if (group >= 0 && group < 10) group_key(c, group);
    if (s.field_8042fc) {
        if (I(r.field_6dd208) > 0) action = order_cursor(c);
        else if (!r.field_6dd208) {
            auto& lead = selected();
            if (lead.u16(0x674)) abilities.pick(c, lead);
            else action = order_cursor(c);
        }
    }
    if ((group < 0 || group >= 10) && m.field_803154 && action != 3) action = 4;
    if (m.field_67fdbc == 0x2f && (s.field_78bd70 != 0xffff || r.field_6df160[0] != 0xffff)) {
        // 0x463241 tests the first surviving group member, but the
        // dword reads at 0x46327b and 0x463284 still use 0x78bd70.
        auto coordinate = [&](unsigned offset, const char* site) {
            const auto id = I(s.field_78bd70);
            const auto low = selection_word(c, id, offset, site);
            const auto high = selection_word(c, id, offset + 2, site);
            return std::int32_t(low | (std::uint32_t(high) << 16)) >> 21;
        };
        auto center = [](int cell, int size) { return W(std::min(128 - size, std::max(0, cell - size / 2))); };
        const auto x = coordinate(0x18, "Unit outside 0x67fe10 at 0x46327b");
        const auto y = coordinate(0x1c, "Unit outside 0x67fe10 at 0x463284");
        s.field_859528 = s.field_7168ce = center(x, I(c.screen.field_80315c));
        s.field_85952a = s.field_71693e = center(y, I(c.screen.field_7166a4));
        if (!p.field_8564e0) c.world.flag_6df3d4 = 1;
    }
    if (m.field_67fdbc == 0x1f || m.field_67fdbc == 0x22) {
        order_vehicle(c, I(s.field_858514), 7, -1, -1, -1, -1);
        set_unit_state(c, I(s.field_858514), m.field_67fdbc == 0x1f ? 1 : 2);
    }
    if (action == 0xffff || p.field_6682d6) {
        clear_cursor();
        return normal_controls(c, p.drag.unit);
    }
    if (m.previous_right_8056c0 && !m.right) {
        action = 0xffff;
        s.field_834f90 = 0;
        clear_cursor();
        const View v(c);
        return right_release(c, v.x, v.y);
    }
    switch (action) { // jump tables 0x46351c and 0x463530
    case 2: return issue_order(c, 1);
    case 3: return issue_order(c, 7);
    case 4: return issue_order(c, 2);
    case 20: return issue_order(c, 8);
    default:
        clear_cursor();
        action = 0xffff;
        m.previous_left = m.left = 0;
        return normal_controls(c, p.drag.unit);
    }
}

// 0x4656bf. The original CRT lowercases in place before comparing
// the first eight bytes. Even an empty submission sets 0x716d64.
void submit_message(StepContext& c) {
    auto& s = c.s;
    auto& p = c.step;
    s.field_834fb0 = 0;
    s.input.field_67fdbc = 0xffff;
    s.input.keys_71b3e0[0x1c] = 0;
    auto& line = p.message_4e0d88.bytes;
    const auto n = crt_strlen(line);
    for (std::size_t i = 0; i < n; ++i)
        if (line[i] >= 'A' && line[i] <= 'Z') line[i] += 32; // 0x49da30
    constexpr std::uint8_t reveal[]{'v', 's', 'c', 'a', 'n', 'd', 'l', 'e'};
    if (std::equal(std::begin(reveal), std::end(reveal), line.begin())) {
        auto& grid = c.world.mission.grids;
        grid.grid_66da10.fill(1);
        grid.grid_672d80.fill(255);
        c.world.flag_6df3d4 = s.field_83a3f2 = 1;
        return;
    }
    s.field_716d64 = 1;
    std::copy_n(line.begin(), n+1, p.sent_834a20.bytes.begin());
    if (!n) return;
    auto& order = p.command_773410;
    order.bytes.fill(0);
    p.field_9e2d80 = 38;
    std::copy_n(line.begin(), n, order.bytes.begin());
    order.bytes[29] = std::uint8_t(s.field_668ccc);
    push_command(s.commands, order, 101, "Command ring outside 0x671a20 at 0x4657c8");
}

// 0x4655e9. Each accepted key is removed from the scan array. The
// repeat clock waits 40 ticks, then allows one key every four ticks.
void edit_message(StepContext& c) {
    auto& s = c.s;
    auto& m = s.input;
    auto& p = c.step;
    auto& code = m.field_70e354;
    s.field_716d64 = 0;
    if (code != p.field_4e1468) {
        p.field_4e1468 = code;
        p.field_4e1654 = p.field_4e0d3c = 0;
    } else {
        p.field_4e0d3c += s.field_6df0f8;
        if (I(p.field_4e0d3c) < 40) code = 0xffff;
        else {
            p.field_4e0d3c = 60;
            p.field_4e1654 += s.field_6df0f8;
            if (I(p.field_4e1654) < 4) code = 0xffff;
            else p.field_4e1654 -= 4;
        }
    }
    if (code < 256) m.keys_71b3e0[code] = 0;
    auto& recipient = p.field_859524;
    if (recipient == s.field_668ccc || I(recipient) > I(s.field_803c40)) recipient = 99;
    if (code == 1) {
        s.field_834fb0 = 0;
        return;
    }
    if (code == 0x1c) return submit_message(c);
    auto& length = p.field_4e0f58;
    auto& line = p.message_4e0d88.bytes;
    if (code == 14) {
        line.at(length) = 0;
        if (length) --length;
    } else if (length < 22) {
        if (code > 0 && code <= 53) line.at(length++) = c.world.tables.scan.bytes[code];
        if (code == 57) line.at(length++) = ' ';
    }
    line.at(length) = '-';
    line.at(length+1) = 0;
    const int bottom = I(c.screen.field_7166a4)*32;
    if (recipient == 99) {
        c.queue.text(p.fonts, text_row(c.text, 187), p.bank_6683e0, 8, I(bottom-61));
    } else {
        const CrtArg args[]{CrtArg(s.team_rows.names.at(recipient).bytes)};
        crt_sprintf(p.scratch_4e1030.bytes, format_row(c.text, 188), args);
        c.queue.text(p.fonts, p.scratch_4e1030.bytes, p.bank_6683e0, 8, I(bottom-61));
    }
    c.queue.text(p.fonts, line, p.bank_6683e0, 8, I(bottom-51));
    m.field_67fdbc = 0xffff;
    line[length] = 0;
}

// 0x465540, opening the player message editor.
void check_chat(StepContext& c) {
    auto& s = c.s;
    auto& p = c.step;
    if (s.field_834fb0) return edit_message(c);
    p.field_4e0f58 = p.field_4e0d3c = p.field_4e1654 = 0;
    if (s.input.field_67fdbc != 0x1c) return;
    s.field_834fb0 = 1;
    s.input.field_67fdbc = 0xffff;
    p.field_859524 = 99;
    s.input.keys_71b3e0[0x1c] = 0;
    if (s.field_66d418 == 0xffff) return;
    if (s.field_66d418 >= c.world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x4655b5");
    const auto& b = c.world.buildings[s.field_66d418];
    if (!b.i32(4) && b.i32(0) != std::int16_t(s.field_668ccc) && b.i32(0)) p.field_859524 = b.u16(0);
}

// 0x45f455. The three indoor icons replace the current weapon, range
// and delay for the lead unit and then every nonempty group member.
void indoor_icons(StepContext& c, int& left, int top, int x, int y) {
    auto& s = c.s;
    if (!indoor_available(c, "Unit outside 0x67fe10 at 0x45f470", "Unit outside 0x67fe10 at 0x45f47d")) return;
    constexpr int weapon[]{18, 15, 35}, range[]{350, 500, 420}, delay[]{40, 70, 80};
    for (int i = 0; i < 3; ++i, left += 52) {
        if (x < left || y < top || x >= left + 52 || y >= top + 52) continue;
        c.step.field_6682d6 = 1;
        post_status(s, text_row(c.text, 150 + i), 3);
        if (s.input.left || !s.input.previous_left) continue;
        play_sample(c, 27);
        s.input.previous_left = 0;
        auto change = [&](I id, const char* site) {
            set_weapon_word(c, id, 0x94, weapon[i], site);
            set_weapon_word(c, id, 0x92, range[i], site);
            set_weapon_word(c, id, 0x96, delay[i], site);
        };
        change(I(s.field_78bd70), "Unit outside 0x67fe10 at 0x45f562");
        auto& r = s.team_rows;
        for (int j = 0; j < I(r.field_6dd208); ++j)
            if (s.selection(j) != 0xffff)
                change(I(s.selection(j)), "Unit outside 0x67fe10 at 0x45f5b3");
    }
}
} // namespace

// 0x45f3a0. Only an available panel with a live owner consumes width.
void update_local_player(StepContext& c) {
    auto& s = c.s;
    auto& p = c.step;
    if (!p.field_8564e0 && std::int16_t(p.field_4c1db8) > 0) {
        p.field_4c1db8 = std::uint16_t(p.field_4c1db8 + s.field_6df0f8);
        if (std::int16_t(p.field_4c1db8) > 35) p.field_4c1db8 = 0;
    }
    if (p.field_4c1db4 == 1)
        c.world.mark_rectangle(std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e + 4),
                               std::int16_t(c.screen.field_80315c), 9);
    if (!p.field_8564e0) s.field_668ccc = s.field_75ba10;
    p.field_6682d6 = p.field_4c1db0 = 0;
    const int x = std::int16_t(s.input.x), y = std::int16_t(s.input.y);
    int left = std::int16_t(c.screen.field_7733b2), top = std::int16_t(c.screen.field_7733ae);
    if (c.world.mission.terrain == 3)
        indoor_icons(c, left, top, x, y);
    production_panel(c, left, top);
    if (s.field_803c40) {
        if (!p.field_8564e0) check_chat(c);
        p.field_6dd230 = 0;
    }
    switch (s.field_834f90) {
    case 0: return normal_controls(c, p.drag.player);
    case 1:
        if (s.field_803c40 && s.field_716674 != 0xffff) return normal_controls(c, p.drag.player);
        return building_controls(c);
    case 2:
        if (s.field_803c40) return deploy_building(c);
        break;
    case 3: return selected_controls(c);
    }
    s.field_834f90 = 0;
}

} // namespace legion
