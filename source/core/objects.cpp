#include "objects.hpp"
#include "mission_loop.hpp"
#include "mission_step.hpp"
#include "fixed.hpp"
#include "music_playback.hpp"
#include <algorithm>
#include <cstdlib>
#include <optional>
#include <stdexcept>

namespace legion {
// 0x6df160 and the status line at 0x6df1b0 are adjacent in the PE.
std::uint16_t MissionStart::selection(unsigned i) const {
    if (i < 40) return team_rows.field_6df160[i];
    if (i < 290) return field_6df1b0.u16(2 * (i - 40));
    throw std::runtime_error("Selection read beyond 0x6df1b0 at 0x460f15");
}

void MissionStart::set_selection(unsigned i, std::uint16_t id) {
    if (i < 40) team_rows.field_6df160[i] = id;
    else if (i < 290) field_6df1b0.set16(2 * (i - 40), id);
    else throw std::runtime_error("Selection write beyond 0x6df1b0 at 0x460f15");
}

void ObjectWorld::reset_after_briefing(MissionReset& state, TableRandom& cursors,
                                      std::uint16_t flag_4aebe0, LoadingDisplay* display) {
    state.field_4aede8 = 1;
    state.field_a06fd0 = flag_4aebe0 != 0; // 0x407ec0(1)
    state.field_71667c = 0;
    state.field_9d6b6c = 1;
    if (display) display->advance(state.progress_90a278);
    state.field_4af8f8 = 5000;
    state.field_4af8fc = 0;
    for (unsigned i = 0; i < 8; ++i) {
        for (auto& row : state.counters_40f5c0) row[i] = 0;
        field_9d5a20[i] = 0;
        for (auto& row : state.counters_40f5f6) row[i] = 0;
    }
    state.field_9e2514 = 0;
    state.field_4af814 = 0;
    state.field_9094ac = -1;
    state.field_90a264 = 0;
    mode_83e4d0 = 0;
    if (units.size() < 180) throw std::runtime_error("Short unit table at 0x40f69e");
    for (unsigned i = 0; i < 180; ++i) {
        state.field_9d6880[i] = -1;
        state.field_9d6010[i] = -1;
        units[i].set32(8, 0);
    }
    state.field_8042d0.bytes.fill(0);
    for (unsigned i = 14; i < 20; ++i)
        state.field_8042d0.bytes[i] = static_cast<std::uint8_t>(cursors.effects.mask(3) - 4);
    state.field_87a3a0.bytes.fill(0);
}

// 0x429de0. Only type 27 can use the last 15 slots. Unwritten fields
// retain their previous values even after a release and reallocation.
std::int16_t ObjectWorld::create(std::int16_t type, std::int16_t owner,
                                 std::int16_t x, std::int16_t y,
                                 std::int16_t building, std::int16_t unit) {
    int limit = type == 27 ? 220 : 205;
    for (int i = 0; i < limit; ++i) {
        auto& slot = slots[i];
        if (slot.i32(0)) continue;
        if (i > last) last = i;
        const auto& row = tables.effects.at(type);
        slot.set32(0, owner);
        slot.set32(4, type);
        slot.set32(0x94, building);
        slot.set32(0x90, unit);
        slot.set32(0x10, std::uint32_t(x) << 16);
        slot.set32(0x14, std::uint32_t(y) << 16);
        slot.set32(0xb0, x);
        slot.set32(0xb4, y);
        for (unsigned j = 0; j < 4; ++j) slot.set32(0x28 + 4 * j, row.i16(2 * j));
        for (auto offset : {0x38, 0x40, 0x44, 0x20, 0x24, 0x58, 0x5c, 0x60})
            slot.set32(offset, 0);
        for (unsigned j = 0; j < 3; ++j) slot.set32(0x98 + 4 * j, row.u32(16 + 4 * j));
        slot.set32(0x80, 0);
        slot.set32(0x84, 0);
        slot.set32(0x88, row.i16(8));
        slot.set32(0x8c, 0);
        slot.set32(0xac, 0);
        return i;
    }
    return -1;
}

// 0x45baf8. The grid is little-endian, with y varying fastest.
void ObjectWorld::change_tiles(const Object& object) {
    const auto& m = mission.objects;
    for (int i = 0; i < std::int16_t(m.count); ++i) {
        int x = m.x.at(i), y = m.y.at(i);
        if (std::abs(x - (object.i32(0x10) >> 21)) > 10 || std::abs(y - (object.i32(0x14) >> 21)) > 10) continue;
        for (int col = 0; col < m.width[i]; ++col) {
            for (int row = 0; row < m.height[i]; ++row) {
                int pos = 2 * ((x + col) * 128 + y + row);
                int tile = m.tile[i] + col + 20 * row;
                if ((layers.t.at(pos) | layers.t.at(pos + 1) << 8) != tile) continue;
                tile += 330;
                layers.t[pos] = std::uint8_t(tile);
                layers.t[pos + 1] = std::uint8_t(tile >> 8);
            }
        }
    }
}

// 0x41e900 clamps the origin before clipping the extent.
void ObjectWorld::mark_cells(const Object& object) {
    auto extent = [](int pixels) { return std::int32_t(std::uint32_t(pixels) + 16) >> 5; };
    int x = (object.i32(0x10) >> 21) - 1;
    int y = (((object.i32(0x14) >> 16) - (object.i32(0x5c) >> 13)) >> 5) - 1;
    int w = std::int16_t(extent(object.i32(0x28)) + 2);
    int h = std::int16_t(extent(object.i32(0x2c)) + (object.i32(0x5c) >> 18) + 2);
    mark_rectangle(x, y, w, h);
}

// 0x41e900 ReDrawArea.
void ObjectWorld::mark_rectangle(std::int16_t px, std::int16_t py, std::int16_t w, std::int16_t h) {
    static constexpr char name[] = "ReDrawArea().";
    if (calls) calls->enter({reinterpret_cast<const std::uint8_t*>(name), sizeof name});
    int x = std::clamp<int>(px, 0, 127);
    int y = std::clamp<int>(py, 0, 127);
    for (int a = x; a < std::min(128, x + std::max<int>(w, 1)); ++a) {
        for (int b = y; b < std::min(128, y + std::max<int>(h, 1)); ++b) {
            mission.grids.grid_668cf0[a * 128 + b] = 2;
            mission.grids.grid_70e620[a * 128 + b] = 3;
        }
    }
    if (calls) calls->leave();
}

// 0x4215d0 decrements the high index once, even across a gap.
void ObjectWorld::release(std::int16_t index) {
    auto& slot = slots.at(index);
    mark_cells(slot);
    slot.set32(0, 0);
    if (last == index) --last;
}

namespace {
// 0x429cd0 returns a word. The differences are full signed integers.
int distance_to(const Object& object, std::int16_t x, std::int16_t y) {
    int dx = std::abs(x - (object.i32(0x10) >> 16));
    int dy = std::abs(y - (object.i32(0x14) >> 16));
    return std::int16_t(std::max(dx, dy) + std::min(dx, dy) / 4);
}

std::int32_t scaled(int amount) {
    return std::int32_t(std::uint32_t(amount) << 16);
}
}

// 0x42c40a. Return whether the three smoke slots were requested.
// 0x42c51e tests the attacker only on this path.
bool ObjectWorld::reduce_health(Unit& u, std::int32_t amount) {
    bool smoke = false;
    if ((u.bytes[0x689] & 4) && amount > 0) amount >>= 1;
    auto maximum = scaled(u.i16(0x14));
    auto hp = std::min(std::int32_t(u.u32(0x10) - amount), maximum);
    u.set32(0x10, hp);
    if (tables.units.at(u.i16(2)).i16(28) && !u.i16(0x6cc)) {
        // 0x42c491–0x42c51c. The lower threshold is the raw dword
        // 0x600, well below one fixed-point hit point.
        if (hp <= 0x600 || (hp <= maximum / 6 && (field_6df3b0 & 15) == 5)) {
            smoke = true;
            u.set16(0x6cc, 1);
            if (hp <= 0x600) hp = 0x600;
            u.set32(0x10, hp);
            for (int i = 0; i < 3; ++i) {
                int type = 5 + (random.draw() & 3);
                create(type > 7 ? 5 : type, 1, u.i32(0x18) >> 16, u.i32(0x1c) >> 16);
            }
        }
    }
    return smoke;
}

// 0x45b7b8–0x45ba84. Phase seven visits the same indices as phase zero
// except for index zero. The unit pass does not filter by owner.
void ObjectWorld::targets(const Object& object, int phase, StepContext* frame) {
    auto owner = object.i32(0);
    auto strength = tables.effects.at(object.i32(4)).i32(12);
    auto amount_at = [&](std::int16_t x, std::int16_t y, bool building) -> std::optional<std::int32_t> {
        int distance = distance_to(object, x, y);
        bool reduced = field_9d5a20.at(owner) > 0;
        if (reduced) distance *= 2;
        if (distance > 500) return {};
        auto divisor = std::int32_t(std::uint32_t(distance / 64 / 2 + 1) << 15);
        auto base = strength;
        if (building) {
            if (reduced) base /= 2;
            base = std::min(base, scaled(tables.buildings[0].i16(8) - 20));
            base = std::max(base, scaled(tables.buildings[2].i16(8) + 10));
        } else {
            base = std::max(base, scaled(tables.units[33].i16(10) + 50));
            if (reduced) base /= 2;
        }
        auto amount = fixed_divide(base, divisor);
        return reduced ? std::min(amount, scaled(building ? 160 : 58)) : amount;
    };
    // Both inclusive high indices are signed words. In particular,
    // -1 skips even an occupied record zero. The isolated callback
    // harness supplies spans ending at the last live record.
    const int last_building = frame ? std::int16_t(frame->s.field_83a402) : int(buildings.size()) - 1;
    for (int i = phase; i <= last_building; i += 7) {
        if (std::size_t(i) >= buildings.size()) throw std::runtime_error("Invalid building at 0x45b7b8");
        auto& b = buildings[i];
        if (!b.i32(0) || !b.i32(8) || (object.i32(0x5c) == 1 && b.i32(0) != owner)) continue;
        auto x = std::int16_t(b.u32(0x18) * 32 + b.u32(0x20) * 16);
        auto y = std::int16_t(b.u32(0x1c) * 32 + b.u32(0x24) * 16);
        auto amount = amount_at(x, y, true);
        if (!amount) continue;
        b.set32(0x80, -1);
        b.set32(0x7c, -1);
        if (*amount <= 0) continue;
        create(4, 1, x, y);
        damage(frame, i, -1, *amount);
    }
    const int last_unit = frame ? std::int16_t(frame->s.field_6e5b38) : int(units.size()) - 1;
    for (int i = phase; i <= last_unit; i += 7) {
        if (std::size_t(i) >= units.size()) throw std::runtime_error("Invalid unit at 0x45b959");
        auto& u = units[i];
        if (!u.i16(0) || !u.i16(0x0c)) continue;
        auto x = std::int16_t(u.i32(0x18) >> 16);
        auto y = std::int16_t(u.i32(0x1c) >> 16);
        auto amount = amount_at(x, y, false);
        if (!amount) continue;
        u.set16(0xa6, -1);
        u.set16(0xa4, -1);
        if (*amount <= 0) continue;
        create(4, 1, x, y);
        damage(frame, -1, i, *amount);
    }
}

// 0x45b5a0–0x45bc6a. The frame at +0x30 advances during drawing.
void ObjectWorld::update_type29(int index, std::int16_t delta, StepContext* frame) {
    auto& object = slots.at(index);
    object.set32(0x90, -1);
    object.set32(0x94, -1);
    auto remaining = object.i32(0x88);
    if (remaining == -1) {
        object.set32(0x5c, 1);
        remaining = 1;
    }
    if (remaining > 0) {
        object.set32(0x8c, 999);
        object.set32(0x30, 0);
        if (remaining == tables.effects[29].i16(8)) audio.request_order(34);
        remaining = std::int32_t(std::uint32_t(remaining) - delta);
    }
    object.set32(0x88, std::max(remaining, 0));
    if (remaining > 0) {
        auto elapsed = std::int32_t(object.u32(0x38) + delta);
        object.set32(0x38, elapsed);
        if (elapsed <= (remaining >> 4) + 25) return;
        object.set32(0x38, 0);
        audio.countdown_sound(index, camera_x, camera_y, object.i32(0x10) >> 21, object.i32(0x14) >> 21);
        return;
    }
    int phase = object.i32(0x8c);
    if (phase == 999) {
        if (object.i32(0x30) > 50) object.set32(0x8c, 0);
        return;
    }
    if (phase < 0) throw std::runtime_error("Negative target index at 0x45b79a");
    if (phase == 1) create(11, 1, object.i32(0x10) >> 16, object.i32(0x14) >> 16);
    if (phase <= 7) {
        targets(object, phase, frame);
        object.set32(0x8c, phase + 1);
        if (!flag_9d6304) {
            if (phase + 1 == 4) change_tiles(object);
            flag_6df3d4 = flag_9d6304 = 1;
        }
    }
    if (object.i32(0x30) >= 71) {
        flag_6df3d4 = 1;
        release(index);
        audio.request_order(28);
        flag_9d6304 = 0;
    }
}
}
