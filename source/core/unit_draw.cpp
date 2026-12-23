#include "mission_step.hpp"
#include <cstdio>
#include <stdexcept>

namespace legion {
namespace {
// Relative world coordinates wrap as signed words before clipping.
// Only a visible unit receives the pixel origin and a new hit rectangle.
struct UnitView {
    StepContext& context;
    std::int16_t id;
    Unit& u;
    std::int16_t x, y;

    UnitView(StepContext& c, std::int16_t slot)
        : context(c), id(slot), u(c.world.units[std::size_t(slot)]),
          x(std::int16_t((u.i32(0x18) >> 16) - c.s.field_7168ce * 32)),
          y(std::int16_t((u.i32(0x1c) >> 16) - c.s.field_71693e * 32)) {}

    bool in_view(int left, int top, int extra_x, int extra_y) const {
        const auto& screen = context.screen;
        return x >= left && y >= top && x < (std::int16_t(screen.field_80315c) + extra_x) * 32 &&
               y < (std::int16_t(screen.field_7166a4) + extra_y) * 32;
    }

    bool visible(int left, int top, int extra_x, int extra_y) {
        if (!in_view(left, top, extra_x, extra_y)) return false;
        const auto& screen = context.screen;
        x = std::int16_t(x + screen.field_85e76a);
        y = std::int16_t(y + screen.field_85e768);
        return true;
    }

    void bounds(int px, int py, int w, int h) {
        u.set16(0x65c, 1);
        u.set16(0x65e, std::uint16_t(px));
        u.set16(0x660, std::uint16_t(py));
        u.set16(0x662, std::uint16_t(w));
        u.set16(0x664, std::uint16_t(h));
    }

    void center(unsigned type, int lift = 0) {
        const auto& row = context.world.tables.units.at(type);
        const int w = row.i16(6), h = row.i16(8);
        bounds(x - w / 2, y - h / 2 - lift, w, h);
    }

    void sprite(std::size_t bank, int frame, int px, int py) {
        draw_unit_sprite(context, id, std::uint32_t(bank), std::int16_t(frame), std::int16_t(px), std::int16_t(py));
    }

    void fixed_bounds(unsigned type, int dx, int dy) {
        const auto& rule = context.world.tables.units.at(type);
        bounds(x - dx, y - dy, rule.i16(6), rule.i16(8));
    }

    // 0x428140. On the second side the origin of the bitmap is ten
    // pixels to the right of the corresponding selection rectangle.
    void mobile_base() {
        if (!visible(-50, -35, 0, 0)) return;
        const auto& banks = context.panels;
        const bool second = u.i16(4) != 0;
        const int py = second ? 34 : 30;
        fixed_bounds(42, second ? 50 : 48, py);
        sprite(second ? banks.mobbaseb : banks.mobbase,
               ((u.i32(0x34) >> 17) + (second ? 11 : 8)) & 31, x - (second ? 40 : 48), y - py);
    }

    // 0x427b30 with the two forwarding entries at 0x427e30 and 0x427e50.
    void infantry() {
        const bool second = u.i16(4) == 1;
        x = std::int16_t(x - (second ? 20 : 16));
        y = std::int16_t(y - (second ? 16 : 12));
        if (!visible(-50, -32, 3, 3)) return;
        const auto& rule = context.world.tables.units[13];
        y = std::int16_t(y - rule.i16(8) / 2);
        bounds(x, y, rule.i16(6), rule.i16(8));
        const auto& banks = context.panels;
        const auto bank = second ? banks.ctroop : banks.ltroop;
        const int pose = u.i16(0x656);
        const int angle = u.i16(0x52);
        if (pose >= 900) {
            if (pose <= 914)
                sprite(bank, 192 + 15 * (((angle + 4) >> 3) & 7) + pose - 900,
                       x - (second ? 2 : 4), y - (second ? 0 : 8));
            return;
        }
        if (u.u16(0x680))
            context.queue.animation(std::uint32_t(banks.banner1), 0, std::int16_t(x - 6), std::int16_t(y - 20));
        const int facing = (angle + 2) >> 2;
        if (pose == -1 || pose == 99)
            sprite(bank, 312 + 2 * ((facing + 8) & 15) + (pose == -1 && (u.u16(0x670) & 1)), x - 4, y);
        else
            sprite(bank, 12 * ((facing + 6) & 15) + pose, x, y);
    }

    void turret(std::size_t bank, int facing, int dx, int dy, int type) {
        const auto& offsets = context.s.offsets;
        const auto at = std::size_t(type * 64 + (u.i16(0x36) & ~1));
        if (at >= offsets.tox.bytes.size() - 1) throw std::runtime_error("Direction outside 0x9e5000 at 0x427526");
        sprite(bank, facing, x + offsets.tox.i16(at) - dx, y + offsets.toy.i16(at) - dy);
    }

    // 0x427400, 0x427560, 0x4276d0, 0x4282b0, 0x428530 and 0x428690
    // share a two-sprite path. Each uses its own clip and signed offsets.
    void tank(unsigned type, std::size_t base, std::size_t top, int left, int above,
              int extra_x, int extra_y, int dx, int dy, int tx, int ty) {
        if (!visible(left, above, extra_x, extra_y)) return;
        fixed_bounds(type, dx, dy);
        if (type == 6 && u.u16(0x680))
            context.queue.animation(std::uint32_t(context.panels.banner1), 0,
                                    std::int16_t(x - 16), std::int16_t(y - 38));
        sprite(base, ((u.i32(0x34) >> 17) + (type == 9 || type == 3 ? 27 : 11)) & 31, x - dx, y - dy);
        turret(top, ((u.i32(0x50) >> 17) + 11) & 31, tx, ty, u.i16(2));
    }

    void artillery() {
        if (!visible(-60, -65, 3, 3)) return;
        fixed_bounds(7, 30, 33);
        sprite(context.panels.bart, ((u.i32(0x50) >> 17) + 11) & 31, x - 30, y - 33);
    }

    // 0x426f30. The carrier can draw a power-up at its nose. The extra
    // palette argument to 0x4938d0 is ignored, and 0x4949c0 is a RET.
    void transport(bool power_up = true) {
        if (!visible(0, 0, 0, 0)) return;
        const auto& banks = context.panels;
        const bool truck = u.i16(2) == 1;
        const auto lift = truck ? 0 : std::int16_t((u.i32(0x38) >> 13) + 1);
        const auto facing = ((u.i32(0x34) >> 17) + (truck ? 8 : 12)) & 31;
        center(u.u16(2), lift);
        if (truck) {
            sprite(banks.truck, facing, x - 42, y - 28);
            return;
        }
        if (power_up && (u.i16(0x62) == 13 || u.i16(0x62) == 14))
            sprite(banks.powa, (-facing) & 15, x - 12, y - lift - 4);
        if (std::int16_t(context.settings.field_5474a0) > 1)
            context.queue.animation(std::uint32_t(banks.carrier), std::int16_t(facing),
                                    std::int16_t(x - 25), std::int16_t(y - 16));
        sprite(banks.carrier, facing, x - 25, y - lift - 16);
    }

    // The mortar (0x428800) remembers a completed firing sequence in a
    // separate dword per slot. Neither an offscreen draw nor order 3's
    // stationary pose necessarily clears it.
    int mortar_frame(int direction, int pose, int flash) {
        auto& fired = context.step.field_4dea60.at(std::size_t(id));
        const int first = 240 + 15 * direction;
        if (pose == -1) {
            if (fired && flash < 5) return first + 5;
            if (flash < 14) return first + flash;
            fired = 1;
            return first + 14;
        }
        if (pose == 99 && u.i16(0x62) == 3 && fired) return first + 5;
        fired = 0;
        if (pose == 99) return first;
        if (pose < 900) return 12 * direction + pose;
        return 96 + 18 * direction + pose - 900;
    }

    // 0x428800, 0x428a60 and 0x4291e0. The priest offsets the hit
    // rectangle as well as the bitmap, after clipping.
    void special(unsigned type) {
        if (!visible(-90, -61, 3, 3)) return;
        const bool second = u.i16(4) == 1;
        const auto& banks = context.panels;
        const int dir = (((u.i16(0x52) + 4) >> 3) + 3) & 7;
        const int pose = u.i16(0x656), flash = u.i16(0x670);
        const bool priest = type == 17;
        if (priest) {
            x = std::int16_t(x - 6);
            y = std::int16_t(y + 16);
        }
        center(type);
        const auto px = u.i16(0x65e), py = u.i16(0x660);
        if (type == 16) {
            sprite(second ? banks.mortar1 : banks.mortar2, mortar_frame(dir, pose, flash), px, py);
            return;
        }
        int frame;
        if (pose == -1 || pose == 99)
            frame = (priest ? 224 : 216) + 4 * dir + (pose == -1 && (flash & 1));
        else if (pose < 900) frame = 12 * dir + pose;
        else frame = 96 + (priest ? 16 : 15) * dir + pose - 900;
        const auto bank = priest ? (second ? banks.priest1 : banks.priest2)
                                 : (second ? banks.comrun : banks.badcom);
        sprite(bank, frame, px, py);
    }

    // 0x428c70 looks up the owner's side again instead of using unit+4.
    void slave() {
        if (!visible(-50, -32, 3, 3)) return;
        const auto team = u.u16(0);
        const auto variant = team == 99 ? context.s.field_6df1b0.u16(0x56)
                                        : context.s.team_rows.field_6df140.at(team);
        const auto& banks = context.panels;
        if (variant == 0) {
            x = std::int16_t(x + 8);
            center(19);
        } else bounds(x - 34, y - 30, 68, 49);
        const int angle = u.i16(0x52), pose = u.i16(0x656);
        int frame;
        if (pose == -1 || pose == 99)
            frame = variant ? 176 + (((angle >> 2) + 7) & 15) : 200 + (((angle >> 1) + 12) & 31);
        else if (pose < 900) {
            const int dir = (((angle + 4) >> 3) + 3) & 7;
            frame = (variant ? 12 * dir : 72 + 16 * dir) + pose;
        } else if (pose <= 914) {
            const int dir = ((angle >> 4) + 1) & 3;
            frame = (variant ? 96 + 20 * dir : 18 * dir) + pose - 900;
        } else return;
        sprite(variant == 1 ? banks.slaven1 : banks.slaven2, frame,
               u.i16(0x65e) - (variant ? 16 : 32), u.i16(0x660) - (variant ? 8 : 10));
    }

    int stride_frame(int stride) const {
        const int dir = (((u.i16(0x36) + 4) >> 3) + 3) & 7;
        return dir * stride + u.i16(0x656);
    }

    // 0x429870, 0x4299af. The armed spider omits the viewport origin
    // on both sprites and its selection box.
    void spider(bool armed) {
        if (armed) {
            if (!in_view(-64, -48, 3, 3)) return;
        } else if (!visible(-104, -66, 3, 3)) return;
        const auto& banks = context.panels;
        fixed_bounds(37, 52, 33);
        sprite(banks.spider, stride_frame(12), x - 52, y - 33);
        if (armed)
            turret(banks.spidtop, (((u.i16(0x52) + 2) >> 2) + 6) & 15, 16, 13, u.i16(2));
    }

    // 0x427870, 0x427e70, 0x429700 and 0x429980. The top of each
    // walker bobs according to a signed word indexed by the leg pose.
    void walker(unsigned type) {
        const auto& banks = context.panels;
        if (type == 38 && u.i16(4) == 1) return spider(true);
        const int angle = u.i32(0x50) >> 17;
        if (type != 36 && u.i16(4) == 1) {
            x = std::int16_t(x + 10);
            y = std::int16_t(y + 24);
            if (!visible(-64, -48, 3, 3)) return;
            const bool heavy = type == 34;
            const int height = heavy ? 98 : 81;
            fixed_bounds(type, 38, height);
            sprite(banks.blegs, stride_frame(12), x - 38, y - 74);
            sprite(heavy ? banks.bchead : banks.bhead, (angle + (heavy ? 13 : 11)) & 31,
                   x - 40, y - height);
            return;
        }
        y = std::int16_t(y + 3);
        if (!visible(-38, -38, 3, 3)) return;
        fixed_bounds(33, 32, 62);
        sprite(banks.mech1leg, stride_frame(20), x - 32, y - 38);
        auto height = [&](int base) {
            const auto& tables = context.world.tables;
            const int addr = base + 2 * u.i16(0x656);
            if (addr >= 0x4b5ee8 && addr < 0x4b6528) return tables.field_4b5ee8.i16(addr - 0x4b5ee8);
            if (addr < 0x4b5e1e || addr >= 0x4b661e)
                throw std::runtime_error("Pose outside mech height table at 0x427afb");
            return tables.mech_heights.i16(addr - 0x4b5e1e);
        };
        const int head = (angle + 11) & 31;
        if (type == 33) sprite(banks.mech1top, (angle + 12) & 31, x - 36, y + height(0x4b5e20) - 52);
        if (type == 34) sprite(banks.mech1ct, head, x - 31, y + height(0x4b5e58) - 72);
        if (type == 36) sprite(banks.mmhead, head, x - 24, y + height(0x4b5e80) - 54);
        if (type == 38) sprite(banks.rockmech, head + (u.i16(0x98) > 30 ? 32 : 0),
                               x - 25, y + height(0x4b5ea8) - 56);
    }

    // 0x428f70. Idle (−1), stationary (99), walking and firing frames.
    // Above 914 the hit rectangle is updated but no sprite is queued.
    void troops() {
        if (!visible(-176, -131, 6, 5)) return;
        center(20);
        const int pose = u.i16(0x656);
        const auto angle = u.i32(0x50) >> 16;
        const auto octant = (((angle + 4) >> 3) - 3) & 7;
        int frame;
        if (pose == -1 || pose == 99) {
            frame = 120 + 2 * ((((angle + 1) >> 1) - 8) & 31);
            if (pose == -1 && u.i16(0x670)) ++frame;
        } else if (pose < 900) {
            frame = 184 + 12 * octant + pose;
        } else if (pose <= 914) {
            frame = 15 * octant + pose - 900;
        } else {
            return;
        }
        const auto& banks = context.tiles.troops;
        const auto px = u.i16(0x65e), py = u.i16(0x660);
        context.queue.animation4(std::uint32_t(banks[2]), std::int16_t(frame), px, py);
        sprite(banks[u.i16(4) == 1], frame, px, py);
    }
};

// 0x4271a0: the tank's hull and turret. Side 1 uses 0x762f58/0x66cdb4 with
// the offsets of row 7 of tox/toy (0x9e51c0/0x9e3dc0); side 0 uses
// 0x75ed44/0x66cda8, the type 2 size words and the unit type's row.
void draw_tank(StepContext& context, std::int16_t id) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (id < 0 || std::size_t(id) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x4271b5");
    auto& u = world.units[std::size_t(id)];
    auto x = std::int16_t((u.i32(0x18) >> 16) - std::int16_t(std::int16_t(s.field_7168ce) << 5));
    auto y = std::int16_t((u.i32(0x1c) >> 16) - std::int16_t(std::int16_t(s.field_71693e) << 5));
    const bool side1 = u.i16(4) == 1;
    const int margin = side1 ? -0x20 : -0x26;
    const auto width = std::int32_t(std::int16_t(screen.field_80315c)), height = std::int32_t(std::int16_t(screen.field_7166a4));
    if (x < margin || y < margin || (width + 1) * 32 <= x || (height + 1) * 32 <= y) return;
    x = std::int16_t(x + std::int16_t(screen.field_85e76a));
    y = std::int16_t(y + std::int16_t(screen.field_85e768));
    auto facing = [](std::int32_t value) { return std::int16_t((std::int16_t(std::int16_t(value >> 16) >> 1) + 0xb) & 0x1f); };
    const auto& rule = world.tables.units.at(2);
    u.set16(0x65c, 1);
    u.set16(0x65e, std::uint16_t(x - 0x24));
    const auto hull_y = std::int16_t(y - (side1 ? 0x18 : 0x17));
    u.set16(0x660, std::uint16_t(hull_y));
    u.set16(0x662, side1 ? 0x48 : rule.u16(6));
    u.set16(0x664, side1 ? 0x31 : rule.u16(8));
    draw_unit_sprite(context, id, side1 ? step.bank_762f58 : step.bank_75ed44, facing(u.i32(0x34)),
                     std::int16_t(x - 0x24), hull_y);
    const auto turret = facing(u.i32(0x50));
    auto at = std::size_t(std::uint32_t(std::int32_t(u.u32(0x34) & 0xfffeffffu) >> 16));
    if (side1) at += 0x1c0;
    else at += std::size_t(std::int32_t(u.i16(2)) * 64);
    const auto& offsets = s.offsets;
    if (at + 2 > offsets.tox.bytes.size()) throw std::runtime_error("Direction outside 0x9e5000 at 0x4272bb");
    x = std::int16_t(x + offsets.tox.i16(unsigned(at)));
    y = std::int16_t(y + offsets.toy.i16(unsigned(at)));
    y = std::int16_t(y - (side1 ? 0x18 : 0x14));
    x = std::int16_t(x - (side1 ? 0x24 : 0x26));
    draw_unit_sprite(context, id, side1 ? step.bank_66cdb4 : step.bank_66cda8, turret, x, y);
}

} // namespace

void draw_unit(StepContext& context, std::int16_t id) {
    if (id < 0 || std::size_t(id) >= context.world.units.size())
        throw std::runtime_error("Unit outside 0x67fe10 at 0x4313fa");
    UnitView view(context, id);
    const auto& banks = context.panels;
    switch (const auto callback = view.u.u32(0xcc)) {
    case 0x426f20: case 0x4287f0: break;
    case 0x4295a0: case 0x4295c0: case 0x4295e0: case 0x426f30: view.transport(); break;
    case 0x4282b0: view.tank(3, banks.gmtank, banks.mtop, -96, -48, 3, 2, 32, 21, 32, 21); break;
    case 0x427400: view.tank(4, banks.mbtank_804330, banks.mttank, -96, -48, 3, 2, 40, 26, 46, 25); break;
    case 0x4276d0: view.tank(6, banks.mbtank, banks.attank, -50, -38, 3, 3, 40, 26, 37, 35); break;
    case 0x428430: view.artillery(); break;
    case 0x428530: view.tank(8, banks.hbtank, banks.httank, -50, -38, 3, 3, 46, 29, 50, 25); break;
    case 0x427560: view.tank(9, banks.ghtank, banks.htop, -108, -74, 4, 3, 44, 29, 44, 29); break;
    case 0x428690: view.tank(10, banks.ntank, banks.ntanktop, -80, -58, 3, 3, 44, 28, 44, 28); break;
    case 0x428c50:
    case 0x427b30: case 0x427e30: case 0x427e50: view.infantry(); break;
    case 0x428140: view.mobile_base(); break;
    case 0x428410: case 0x4271a0: draw_tank(context, id); break;
    case 0x428800: view.special(16); break;
    case 0x428a60: view.special(17); break;
    case 0x4291e0: view.special(21); break;
    case 0x428c70: view.slave(); break;
    case 0x4293d0: view.transport(false); break;
    case 0x427870: case 0x4296e0: view.walker(33); break;
    case 0x427e70: view.walker(34); break;
    case 0x429700: view.walker(36); break;
    case 0x429870: view.spider(false); break;
    case 0x429980: view.walker(38); break;
    case 0x428f70: view.troops(); break;
    default: {
        char message[64];
        std::snprintf(message, sizeof message, "Unported unit draw callback 0x%06x at 0x4313fa", unsigned(callback));
        throw std::runtime_error(message);
    }
    }
}
}
