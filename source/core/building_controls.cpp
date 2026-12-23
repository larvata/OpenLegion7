#include "player_controls.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace legion {
namespace {
using I = std::int16_t;
using W = std::uint16_t;

Building& structure(StepContext& c, int id) {
    if (unsigned(id) >= c.world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x46178d");
    return c.world.buildings[id];
}

// Only the first four bytes of 0x773410 change here. The tail is
// copied into the command ring along with them.
void control_command(StepContext& c, int type, W id, W value) {
    auto& order = c.step.command_773410;
    order.set16(0, id);
    order.set16(2, value);
    push_command(c.s.commands, order, type, "Command outside 0x671a20 at 0x444c00");
}

bool on_button(int x, int y, int left, int top) {
    return left <= x && x < left + 52 && top <= y && y < top + 52;
}

void slide(std::int32_t& position, I speed) {
    position = std::min(50, std::int32_t(std::uint32_t(position) + 4*speed));
}

void close_strip(StepContext& c) {
    auto& s = c.s;
    c.step.field_83a3f4 = 0xffff;
    if (!c.step.field_8564e0) {
        s.field_83a400 = 3;
        c.screen.field_4c1dac = 1;
    }
    s.field_858514 = s.field_66d418 = 0xffff;
    s.field_6682e0.fill(0);
}

// 0x465940. The headquarters shows eight enabled types and a page
// button. 0x465b56 can overwrite the forward button in the same slot.
void headquarters(StepContext& c, MissionStep::DragStack::Slot& backup) {
    auto& s = c.s;
    auto& m = s.input;
    auto& p = c.step;
    auto& r = s.team_rows;
    const auto& b = structure(c, s.field_858514);
    auto& screen = c.screen;
    const auto team = s.field_668ccc;
    if (!b.u32(0) || !b.u32(8)) {
        close_strip(c);
        p.field_4c1fd0 = 0;
        return;
    }
    p.field_4e1180.fill(0);
    p.field_4e1230.fill(999);
    p.field_4e0f88.fill(999);
    s.field_6682e0.fill(0);
    if (b.i32(0x68)) {
        p.field_4c1fd0 = 0;
        return;
    }
    auto available = [&](int i) { return r.field_754fb0.at(80*team + i) != 0; };
    const bool own = b.i32(0) == I(team);
    int total = 0;
    if (own) for (int i = 1; i <= 22; ++i) total += available(i);
    if (total < 8) {
        p.field_4c1fc8 = 1;
        p.field_4c1fcc = 22;
    }
    int next = -1;
    if (own) {
        I x = I(screen.field_7733b2);
        const I y = I(screen.field_7733ae + 58 - W(p.field_4c1fd0));
        c.queue.bottom(477);
        int n = 0;
        auto button = [&](int id) {
            s.field_6682e0[n] = 1;
            p.field_4e1180[n] = W(id);
            p.field_4e1230[n] = W(x);
            p.field_4e0f88[n] = W(y);
        };
        for (int i = I(p.field_4c1fc8); i <= I(p.field_4c1fcc); ++i) {
            if (!available(i)) continue;
            if (n >= 8) {
                if (next == -1) next = i;
                continue;
            }
            button(i);
            if (!p.field_8564e0) {
                const auto frame = c.world.tables.buildings.at(i).i16(52 + 2*r.field_6df140.at(team));
                c.queue.animation(p.bank_6ce120, frame, x, y);
            }
            x = I(x + 52);
            ++n;
        }
        if (next != -1) {
            c.queue.animation(p.bank_6ce120, 15, x, y);
            button(500);
        }
        if (I(p.field_4c1fc8) > 1) {
            c.queue.animation(p.bank_6ce120, 16, x, y);
            button(600);
        }
        slide(p.field_4c1fd0, I(s.field_6df0f8));
        c.queue.bottom(480);
    } else p.field_4c1fd0 = 0;
    if (m.right) {
        p.field_83a3f4 = s.field_6729b0 = s.field_858514 = s.field_66d418 = 0xffff;
        screen.field_4c1dac = 2;
        screen.field_8464e0 = 0xfffe;
        s.field_6682e0.fill(0);
        p.field_4c1fd0 = 0;
        return;
    }
    int hit = -1;
    for (unsigned i = 0; i < p.field_4e1230.size() && p.field_4e1230[i] != 999; ++i) {
        if (!on_button(I(m.x), I(m.y), I(p.field_4e1230[i]), I(p.field_4e0f88[i]))) continue;
        p.field_6682d6 = 1;
        hit = p.field_4e1180[i];
        break;
    }
    if (hit >= 0) {
        if (hit && hit < 500 && !p.field_8564e0) {
            const CrtArg args[]{building_name(c.text, hit), c.world.tables.buildings.at(hit).u32(12)};
            crt_sprintf(p.scratch_4e0d10.bytes, "%s: %dcr.", args);
            post_status(s, p.scratch_4e0d10.bytes, 3);
        }
        if (m.previous_left && !m.left) {
            if (I(r.field_85e7d0.at(team)) > 133) {
                if (!p.field_8564e0) {
                    post_status(s, text_row(c.text, 281), 150);
                    play_sample(c, 49);
                }
            } else {
                m.previous_left = 0;
                if (hit >= 500) {
                    p.field_4c1fc8 = hit == 600 ? 1 : W(next);
                    p.field_4c1fcc = 22;
                    screen.field_4c1dac = 3;
                    if (!p.field_8564e0) p.field_4c1fd0 = 0;
                } else {
                    p.field_4c1db0 = 1;
                    if (hit) s.field_6729b0 = W(hit);
                }
                if (hit && !p.field_8564e0) {
                    play_sample(c, 27);
                    s.field_7733b0 = 3;
                }
            }
        }
    } else if (I(s.field_6729b0) >= 0) {
        const auto id = s.field_858514;
        s.field_77b762 = 0;
        deploy_building(c);
        p.field_83a3f4 = 0;
        s.field_858514 = id;
        s.field_834f90 = screen.field_4c1dac = 1;
    }
    if (s.field_6729b0 == 0xffff) normal_controls(c, backup);
}

bool upgrade(int type) { return type >= 27 && type <= 32; }

int level(const TeamRows& r, W team, int type) {
    switch (type) {
    case 27: return I(r.field_70db60.at(team));
    case 28: return I(r.field_6dd2a0.at(team));
    case 29: return I(r.field_719f90.at(team));
    case 30: return I(r.field_6dd180.at(team));
    case 31: return I(r.field_8046d0.at(team));
    case 32: return I(r.field_66d8f0.at(team));
    default: return 0;
    }
}

// 0x466700 and 0x4668fd. The multiplier precedes the discount. At
// level five the hover path has already removed the choice.
int price(StepContext& c, int type, int rank) {
    if (unsigned(rank) > 7) throw std::runtime_error("Upgrade outside 0x4b97c8 at 0x466712");
    const auto cost = std::int32_t(c.world.tables.units.at(type).u32(12) << rank);
    return std::int32_t(c.s.team_rows.field_7533e0.at(c.s.field_668ccc)) > 0 ? cost / 2 : cost;
}

// 0x466802. Only a completely idle set of factories starts production.
// Two or more such factories halve the time. The second command is the
// rally point, using the screen coordinate without the map origin.
void order_production(StepContext& c, Building& b, bool quantities) {
    auto& s = c.s;
    auto& r = s.team_rows;
    auto& p = c.step;
    const auto team = s.field_668ccc;
    p.field_4c1db0 = 1;
    p.field_4e0eb0 = 1;
    if ((b.u32(0xdc) >> 16) == 1) {
        for (int i = 0; i < 20; ++i) {
            if (I(p.field_4e10e0[i]) < 0) continue;
            p.field_4e0d08 = i;
            if ((unsigned(i) & 3) == (c.world.field_6df3b0 & 3)) break;
        }
    }
    if (quantities && p.field_4e0d44 >= 42 && p.field_4e0d44 <= 50) {
        p.field_4e146c = std::int32_t(std::uint32_t(p.field_4e146c) - 4) / 10;
        if (unsigned(p.field_4e146c) <= 3) p.field_4e0eb0 = 1 << p.field_4e146c;
    }
    const I type = I(p.field_4e10e0.at(p.field_4e0d08));
    s.field_8464ee = W(type);
    b.set32(0x38, std::uint32_t(type));
    auto report = [&](int row) {
        if (!p.field_8564e0) {
            post_status(s, text_row(c.text, row), 150);
            play_sample(c, 49);
        }
    };
    if (!p.field_8564e0) {
        play_sample(c, 27);
        s.field_7733b0 = 3;
    }
    const int cost = price(c, type, level(r, team, type));
    if (!s.field_834f88) throw std::runtime_error("Division by zero at 0x4669eb");
    if (I(r.field_804700.at(team)) > 180 / I(s.field_834f88)) report(282);
    if (std::int32_t(r.field_834a00.at(team)) < cost) return report(189);
    const bool rally = I(s.input.y) < I(c.screen.field_7166a4)*32;
    const int x = rally ? I(s.field_7168ce) + (I(s.input.x) >> 5) : -1;
    const int y = rally ? I(s.field_71693e) + (I(s.input.y) >> 5) : -1;
    int total = 0, idle = 0;
    for (int i = 0; i <= I(s.field_83a402); ++i) {
        const auto& other = structure(c, i);
        if (!other.i32(0) || !other.i32(8) || other.i32(0) != I(team) || other.i32(4) != b.i32(4)) continue;
        ++total;
        if (!other.i32(0x68)) ++idle;
    }
    if (idle && idle == total) {
        const int time = std::max(5, c.world.tables.units.at(type).i16(16) / std::min(2, idle));
        building_orders(c, I(s.field_858514), 2, I(time), type, I(p.field_4e0eb0));
        if (x != -1) building_orders(c, I(s.field_858514), 999, 999, I(x), I(y));
    }
    p.field_83a3f4 = 0xffff;
    if (!p.field_8564e0) {
        s.field_83a400 = 3;
        c.screen.field_4c1dac = 1;
        s.field_6682e0.fill(0);
        p.field_4c1fd4 = 0;
    }
}

// 0x465f30. The factory and the upgrade building use the same list,
// with a different bank and a quantity strip only on the unit icons.
void factory(StepContext& c) {
    auto& s = c.s;
    auto& r = s.team_rows;
    auto& m = s.input;
    auto& p = c.step;
    const auto team = s.field_668ccc;
    auto& b = structure(c, s.field_858514);
    auto reset_hit = [&] {
        p.field_4e0d08 = p.field_4e146c = -1;
        p.field_4e0eb0 = 1;
    };
    auto close = [&] {
        reset_hit();
        p.field_4c1fd4 = 0;
    };
    if (!b.u32(0) || !b.u32(8)) {
        close_strip(c);
        return close();
    }
    s.field_8464ee = b.u16(0x38);
    const int kind = b.i32(4);
    s.field_6682e0.fill(0);
    p.tail_668308.fill(0);
    p.field_4e0eb8.fill(999);
    p.field_4e10e0.fill(0xffff);
    if (b.i32(0x68) || r.field_852b20.at(80*team + kind) != s.field_858514) return close();
    bool quantities = false;
    auto& label = p.scratch_4e0f60.bytes;
    if (b.i32(0) == I(team)) {
        I x = I(c.screen.field_7733b2);
        const I y = I(c.screen.field_7733ae + 58 - W(p.field_4c1fd4));
        c.queue.bottom(477);
        int i = 0;
        for (int type = 0; type <= 43 && i < 10; ++type) {
            if (!r.field_6683f0.at(80*team + type) || type == 20 ||
                !c.world.tables.build.u16(2*(80*kind + type))) continue;
            const auto& rule = c.world.tables.units[type];
            if (rule.u16(44) != 0xffff && rule.u16(44) != r.field_6df140.at(team)) continue;
            s.field_6682e0[i] = 1;
            p.field_4e10e0[i] = W(type);
            p.field_4e0eb8[i] = W(x);
            p.field_4e1498[i] = W(y);
            if (!p.field_8564e0) {
                c.queue.animation(kind == 11 ? p.bank_803438 : p.bank_6dd204, rule.i16(42), x, y);
                if (kind == 11) {
                    if (upgrade(type)) {
                        const CrtArg args[]{std::uint32_t(level(r, team, type))};
                        crt_sprintf(label, "%d", args);
                        c.queue.text(p.fonts, label, p.bank_6683e0, I(x+2), I(y+2));
                    }
                } else {
                    constexpr int digits[]{29, 30, 32, 36};
                    for (int k = 0; k < 4; ++k) {
                        c.queue.animation(p.bank_83a340, 3, I(x+4+10*k), I(y+42));
                        c.queue.animation(p.bank_6683e0, I(digits[k]), I(x+4+10*k), I(y+41));
                    }
                    quantities = true;
                }
            }
            ++i;
            x = I(x+52);
        }
        slide(p.field_4c1fd4, I(s.field_6df0f8));
        c.queue.bottom(480);
    } else p.field_4c1fd4 = 0;
    if (m.right) {
        close_strip(c);
        return close();
    }
    if ((!m.left && !m.previous_left) || p.field_4e0d08 == -1) {
        s.field_77b762 = 0;
        for (int i = 0; i < 80 && p.field_4e0eb8[i] != 999; ++i) {
            const I x = I(p.field_4e0eb8[i]), y = I(p.field_4e1498[i]);
            if (on_button(I(m.x), I(m.y), x, y)) {
                p.field_6682d6 = 1;
                p.field_4e0d08 = i;
                p.field_4e146c = I(m.x) - x;
                p.field_4e0d44 = I(m.y) - y;
                break;
            }
            reset_hit();
        }
    }
    if (p.field_4e0d08 < 0) return;
    auto& type = p.field_4e10e0.at(p.field_4e0d08);
    bool capped = false;
    if (I(type) >= 0 && !p.field_8564e0) {
        auto quote = [&](int rank) {
            const CrtArg args[]{unit_name(c, type, c.options.side), std::uint32_t(price(c, type, rank))};
            crt_sprintf(label, "%s: %dcr.", args);
        };
        quote(0);
        if (upgrade(type)) {
            const int rank = level(r, team, type);
            if (rank >= 5) {
                type = 0xffff;
                capped = true;
            } else quote(rank);
        }
        if (!capped) post_status(s, label, 3);
    }
    if (m.left && !capped) s.field_77b762 = I(m.y) < I(c.screen.field_7166a4)*32 ? 5 : 0;
    if (m.previous_left && !m.left) {
        s.field_77b762 = m.previous_left = 0;
        if (I(type) >= 0) order_production(c, b, quantities);
    }
}

// 0x4646c1 includes the radar edges and never tests its visibility.
// The emplacement orders at 0x464bb7 use the smaller, visible box.
bool target_point(StepContext& c, I& x, I& y, bool missile) {
    const auto& v = c.screen;
    const int dx = x - I(v.field_66cdc8), dy = y - I(v.field_66d194);
    const int limit = missile ? 128 : 127;
    if ((missile || v.field_71a2d8) && dx >= 0 && dx <= limit && dy >= 0 && dy <= limit) {
        const auto point = c.world.mission.forward.at(128*dx + dy);
        x = I((point >> 16) * 32);
        y = I(point * 32);
    } else {
        x = I(x - v.field_85e76a);
        y = I(y - v.field_85e768);
        if (x < 0 || y < 0 || x > I(v.field_80315c)*32 || y > I(v.field_7166a4)*32) return false;
        x = I(x + c.s.field_7168ce*32);
        y = I(y + c.s.field_71693e*32);
    }
    return x >= 0 && y >= 0 && x < 4096 && y < 4096;
}

// 0x464ad0, order 2 from 0x462544. Hover and release perform
// different scans. Release compares an eight-pixel margin around the
// saved press with the first active unit's centre and drawn size.
void aim(StepContext& c, Building& b) {
    auto& s = c.s;
    auto& m = s.input;
    auto& p = c.step;
    p.field_6dd230 = 11;
    if (!p.field_8564e0) s.field_77b762 = 3;
    if (m.field_67fdbc == 0x2e) {
        if (!p.field_8564e0) s.field_77b762 = 0;
        return;
    }
    if (m.left && !m.previous_left) {
        p.field_4e157c = m.x;
        p.field_4e0d38 = m.y;
        if (!p.field_8564e0) p.field_4c1fc4 = 30000;
    }
    if (m.left || !m.previous_left) return;
    p.field_4e1748 = p.field_4e157c;
    p.field_4e1084 = p.field_4e0d38;
    I x = I(p.field_4e157c), y = I(p.field_4e0d38);
    if (!target_point(c, x, y, false)) return;
    for (int i = 0; i <= I(s.field_6e5b38); ++i) {
        auto& u = unit_row(c.world, i, "Unit outside 0x67fe10 at 0x464d1f");
        if (!u.u16(0) || !u.u16(12)) continue;
        const int mx = u.i16(0x1a), my = u.i16(0x1e);
        const int w = u.i16(0x666) >> 1, h = u.i16(0x668) >> 1;
        if (mx-w > x+8 || my-h > y+8 || mx+w <= x-8 || my+h <= y-8) continue;
        u.set16(0x66c, 90);
        b.set32(0x8c, i);
        break;
    }
    if (!p.field_8564e0) {
        s.field_77b762 = 0;
        s.field_7733b0 = s.field_83a400 = 3;
    }
}

// 0x4644c0, action 5. The first loaded silo launches. A unit target
// uses the unit centre, a building uses its top left, and empty ground
// uses the tile centre.
void launch_missile(StepContext& c) {
    auto& s = c.s;
    auto& p = c.step;
    const auto team = s.field_668ccc;
    auto& r = s.team_rows;
    auto cancel = [&](const char* message = nullptr) {
        p.field_83a3f4 = 0xffff;
        if (p.field_8564e0) return;
        s.field_77b762 = 0;
        s.field_7733b0 = s.field_83a400 = 3;
        if (message) post_status(s, {reinterpret_cast<const std::uint8_t*>(message),
                                      std::char_traits<char>::length(message)+1}, 120);
    };
    int silo = -1;
    for (int i = 0; i <= I(s.field_83a402); ++i) {
        auto& b = structure(c, i);
        if (b.i32(4) == 16 && b.i32(0) == I(team) && b.i32(0xa0) == 1) {
            silo = i;
            break;
        }
    }
    if (silo == -1) return cancel("No Missiles Ready.");
    if (I(r.field_763380.at(team)) > I(r.field_6683d0.at(team))) return cancel("No Power For Launch");
    if (!p.field_8564e0) s.field_77b762 = 3;
    if (s.input.field_67fdbc == 0x2e) return cancel();
    if (!s.input.pressed) return;
    I x = I(s.input.x), y = I(s.input.y);
    if (x >= 428 && x <= 630 && y >= 386 && y < 396) {
        if (!p.field_8564e0) play_sample(c, 27);
        return cancel();
    }
    if (!target_point(c, x, y, true)) return;
    auto target = [&] {
        for (int i = 0; i <= I(s.field_6e5b38); ++i) {
            const auto& u = unit_row(c.world, i, "Unit outside 0x67fe10 at 0x4647d4");
            if (!u.u16(0) || !u.u16(12) || i == s.field_858514) continue;
            const int mx = u.i16(0x1a), my = u.i16(0x1e);
            const int w = u.i16(0x20) >> 1, h = u.i16(0x22) >> 1;
            if (x >= mx-w && x < mx+w && y >= my-h && y < my+h) return std::pair{mx, my};
        }
        for (int i = 0; i <= I(s.field_83a402); ++i) {
            const auto& b = structure(c, i);
            if (!b.i32(0) || !b.i32(8) || b.i32(4) == 1) continue;
            const auto dx = (x >> 5) - b.i32(0x18), dy = (y >> 5) - b.i32(0x1c);
            if (dx >= 0 && dy >= 0 && dx < b.i32(0x20) && dy < b.i32(0x24))
                return std::pair{int(I(b.u16(0x18)*32)), int(I(b.u16(0x1c)*32))};
        }
        return std::pair{(x & ~31)+16, (y & ~31)+16};
    }();
    auto& source = structure(c, silo);
    auto& w = c.world;
    w.last = I(s.field_804310);
    const int slot = w.create(16, I(team), I(source.u16(0x18)*32 + 16), I(source.u16(0x1c)*32 + 16), -1, I(silo));
    s.field_804310 = W(w.last);
    if (slot != -1) {
        --r.field_71b330.at(team);
        source.set32(0xa0, 0);
        auto& effect = w.slots.at(slot);
        effect.set32(0x68, target.first);
        effect.set32(0x6c, target.second);
        effect.set32(0x5c, 0);
    }
    cancel();
}

// 0x4619c1. The lower edge of a building is a repair toggle. The
// label layer at 0x461c09 passes the building's X as both coordinates.
bool building_labels(StepContext& c, Building& b, bool primary) {
    auto& p = c.step;
    auto& s = c.s;
    auto& v = c.screen;
    auto& m = s.input;
    if (!b.i32(0x58)) throw std::runtime_error("Building health divide fault at 0x4619e5");
    auto toggle = [&] { control_command(c, 8, s.field_858514, b.u32(0x5c) == 0); };
    if (m.field_67fdbc == 0x13) {
        m.keys_71b3e0[0x13] = 0;
        toggle();
    }
    const int left = I((b.u16(0x18) - s.field_7168ce)*32 + v.field_85e76a);
    const int right = I(left + b.u16(0x20)*32 - 10);
    const int bottom = I((b.u16(0x1c) + b.u16(0x24) - s.field_71693e)*32 + v.field_85e768 - 10);
    const bool hit = I(m.x) >= left + 9 && I(m.x) <= right - 6 &&
                     I(m.y) >= bottom + 7 && I(m.y) <= bottom + 12;
    if (hit && m.left && !m.previous_left) {
        if (!p.field_8564e0) play_sample(c, 27);
        toggle();
        m.previous_left = 0;
    }
    const int x = b.i16(0xb8), y = b.i16(0xbc);
    const auto offset = s.field_858514 * 0xe0u; // ESI at 0x461b83
    if (primary) {
        p.drag.building = offset; // 0x461bc8 -> PUSH ESI at 0x4945a4
        constexpr std::uint8_t tag[]{'(', 'P', ')', 0};
        c.queue.text(p.fonts, tag, p.bank_6683e0, I(x + b.u16(0x20)*32 - 16), I(y+10));
    }
    const int action = b.i32(0x68);
    if (action == 1 || action == 2 || action == 4) return hit;
    p.drag.headquarters = offset; // 0x461c20 -> PUSH ESI at 0x41e92b
    c.world.mark_rectangle(b.i16(0x18), b.i16(0x18), b.i16(0x20), b.i16(0x24));
    if (p.field_8564e0) return hit;
    // 0x41e900 leaves the clipped column limit in EDX. Each nonempty
    // rule at 0x461c6e replaces it with the building table offset.
    std::uint32_t edx_high = 0;
    auto line = [&](I a, I d, std::span<const std::uint8_t> name, int amount, std::uint32_t esi) {
        if (a < 0 || d < 0 || a >= I(v.field_762f60)-136 || d >= I(v.field_7166a4)*32-10) return;
        auto& text = p.scratch_4e0ce0.bytes;
        const CrtArg args[]{CrtArg(name), std::uint32_t(amount)};
        crt_sprintf(text, amount >= 0 ? "%s %d" : "%s ", args);
        if (I(p.field_4c1db8) > 0) {
            text.at(p.field_4c1db8) = '-';
            text.at(p.field_4c1db8 + 1) = 0;
        }
        // 0x49f830 leaves EDX pointing at sprintf's stream. The
        // controlled guest enters 0x418c2f with ESP 0x3fed68. The
        // stream is 0x84 or 0x80 bytes below that address.
        constexpr std::uint32_t guest_esp = 0x3fed68;
        edx_high = (guest_esp - (amount >= 0 ? 0x84 : 0x80)) & 0xffff0000u;
        if (amount >= 0) p.drag.headquarters = 0x49c464; // CALL at 0x49c45f
        p.drag.building = esi; // 0x461ff4 or 0x4622f8 -> 0x4945a4
        c.queue.text(p.fonts, text, p.bank_6683e0, I(a+2), d);
    };
    const auto& rule = c.world.tables.buildings.at(b.u32(4));
    const int numbers[]{I(s.field_78fdd4), b.i16(0xa0), I(s.field_85e778), I(s.team_rows.field_71b330.at(s.field_668ccc))};
    constexpr int rows[]{160, 162, 161, 163};
    for (int i = 0; i < 4; ++i) {
        const int code = rule.i16(44 + 2*i);
        if (code != -1) edx_high = offset & 0xffff0000u;
        const int item = code - 11;
        if (item < 0 || item >= 4) continue;
        const auto name = text_row(c.text, rows[item]);
        const auto n = crt_strlen(name) + 1;
        auto& dest = p.scratch_4e10b0.bytes;
        if (n > dest.size()) throw std::runtime_error("Long building label at 0x461cd0");
        std::copy_n(name.begin(), n, dest.begin());
        // ESI after REP MOVSD and REP MOVSB includes the terminator.
        const auto end = std::uint32_t(0x85ef60 + 80*rows[item] + n);
        line(I(x+4), I(y+20+i*10), dest, numbers[item], end);
    }
    if (b.i32(0x20) > 2) {
        const int hp = b.i32(0x54) >> 16, max = b.i32(0x58);
        const int row = hp < max/4 ? (p.field_4c1db8 ? 166 : (p.field_753414 & 16) ? 165 : 164)
                                  : hp < max/2 ? 167 : 168;
        // 0x462018 writes DX, 0x462036 shifts AX and 0x462049 uses
        // both full registers. The final SUB SI,3 leaves the high word.
        const auto height = (b.u32(0x24) & 0xffff0000u) | W(b.u16(0x24)*32);
        const auto pos = (edx_high | W(y)) + height - 2;
        const auto label = (pos & 0xffff0000u) | W(pos - 3);
        line(I(x+6), I(label), text_row(c.text, row), -1, label);
    }
    return hit;
}

constexpr std::array<int, 7> panel_types{0, 5, 9, 13, 19, 11, 18}; // 0x4aa268

void reset_panel(MissionStep& p, W value) {
    p.field_4e1088 = p.field_4e1224 = p.field_4e0d40 = p.field_4e1650 = p.field_4e15e4 = 0xffff;
    p.field_4e1228 = p.field_4e10dc = value;
}

// 0x45f709. Missing entries consume neither a screen column nor a
// mask word. 0x716674 holds the original table index before compaction.
void buttons(StepContext& c, int left, int top) {
    auto& s = c.s;
    auto& p = c.step;
    auto& m = s.input;
    const int x = I(m.x), y = I(m.y);
    unsigned visible = 0;
    for (unsigned i = 0; i < panel_types.size(); ++i) {
        const auto slot = 80*s.field_668ccc + panel_types[i];
        const auto id = s.team_rows.field_852b20.at(slot);
        if (!s.team_rows.field_834a80.at(slot) || id == 0xffff) continue;
        const bool header = y < top + 8;
        if (on_button(x, y, left, top) && (header || !s.field_6682e0.at(visible))) {
            p.field_6682d6 = 1;
            if (!m.left && m.previous_left) {
                m.previous_left = 0;
                if (header) {
                    const auto action = structure(c, id).i32(0x68);
                    if (action == 2) return control_command(c, 9, id, 4);
                    if (action == 4 || action == 904) return control_command(c, 10, id, 2);
                }
                reset_panel(p, 0xffff);
                c.screen.field_4c1dac = 2;
                p.field_4c1db0 = 1;
                s.field_716674 = W(i);
                return;
            }
            if (m.right) {
                if (header) {
                    const auto action = structure(c, id).i32(0x68);
                    if (action == 4 || action == 904) return control_command(c, 9, id, 0);
                } else {
                    reset_panel(p, 0xffff);
                    c.screen.field_4c1dac = 2;
                    s.field_716674 = s.field_6729b0 = p.field_83a3f4 = 0xffff;
                    return;
                }
            }
        }
        ++visible;
        left += 52;
    }
}
} // namespace

// 0x45f9a1. A pinned panel borrows the seven selection words. Restore
// the player's live selection even if the panel cancelled itself.
void production_panel(StepContext& c, int left, int top) {
    buttons(c, left, top);
    auto& s = c.s;
    auto& p = c.step;
    if (I(s.field_716674) < 0) return reset_panel(p, 0);
    auto exchange = [&] {
        std::swap(s.field_858514, p.field_4e15e4);
        std::swap(s.field_66d418, p.field_4e1650);
        std::swap(s.field_78bd70, p.field_4e0d40);
        std::swap(s.field_834f90, p.field_4e1224);
        std::swap(s.field_6729b0, p.field_4e10dc);
        std::swap(s.field_8464ee, p.field_4e1228);
        std::swap(p.field_83a3f4, p.field_4e1088);
    };
    exchange();
    const auto type = panel_types.at(s.field_716674);
    const auto id = s.team_rows.field_852b20.at(80*s.field_668ccc + type);
    s.field_858514 = 0xffff;
    if (id != 0xffff) {
        s.field_858514 = s.field_66d418 = id;
        if (!type) {
            headquarters(c, p.drag.pinned);
            if (I(s.field_6729b0) >= 0) p.field_4c1db0 = 1;
        } else if (type <= 13) factory(c); // jump tables 0x45fc78 and 0x45fc90
        else s.field_858514 = 0xffff;
    }
    if (s.field_858514 == 0xffff) {
        s.field_716674 = 0xffff;
        c.screen.field_4c1dac = 2;
    }
    exchange();
}

// 0x461750. In mode 1 an active building can become primary only
// when it and the current primary have no order.
void building_controls(StepContext& c) {
    auto& s = c.s;
    auto& p = c.step;
    auto& r = s.team_rows;
    auto& m = s.input;
    const auto id = s.field_858514;
    s.field_78bd70 = 0xffff;
    r.field_6dd208 = 0;
    auto cancel = [&](bool clear) {
        p.field_83a3f4 = s.field_858514 = 0xffff;
        s.field_834f90 = 0;
        if (clear && !p.field_8564e0) s.field_77b762 = 0;
    };
    if (id >= 800) return cancel(true);
    auto& b = structure(c, id);
    if (!b.i32(0) || !b.i32(8)) return cancel(false);
    if (m.previous_right_8056c0 && !m.right && !p.field_6682d6) return cancel(true);
    const auto kind = b.i32(4);
    const bool own = b.i32(0) == I(s.field_668ccc);
    if (own) {
        auto& primary = r.field_852b20.at(80*s.field_668ccc + kind);
        if (!b.i32(0x68) && (primary == 0xffff || !structure(c, primary).i32(0x68))) primary = id;
        if (!c.world.tables.buildings.at(kind).u16(44)) p.field_83a3f4 = 0;
    } else if (!p.field_8564e0 && b.i16(0xb8) != -1 && !b.i32(0x58)) {
        throw std::runtime_error("Building health divide fault at 0x4618e3");
    }
    p.field_6dd230 = 8;
    const int y = I(m.y) - 32*I(c.screen.field_7166a4);
    if (own && I(m.x) >= 4 && I(m.x) <= 66 && y >= 21 && y <= 33 && m.left && !m.previous_left) {
        const auto saved = s.field_4aee00;
        s.field_4aee00 = 1;
        destroy_building(c, I(id));
        s.field_4aee00 = saved;
        p.field_83a3f4 = 0xffff;
        s.field_834f90 = 0;
        if (!p.field_8564e0) s.field_77b762 = 0;
        return;
    }
    const bool repair = own && b.i16(0xb8) != -1 &&
                        building_labels(c, b, r.field_852b20.at(80*s.field_668ccc + kind) == id);
    const int action = b.i32(0x68);
    auto normal = [&] { if (!repair) normal_controls(c, p.drag.building); };
    if (action == 1) return normal();
    if (own && (action == 2 || action == 4)) {
        // 0x462356 tests the -1 stack sentinel set at 0x46180f.
        if (m.field_67fdbc == 0x2e) control_command(c, 10, id, 4);
        return normal();
    }
    if (!own) p.field_83a3f4 = 0xffff;
    if (!p.field_83a3f4 && std::find(panel_types.begin(), panel_types.end(), kind) != panel_types.end()) {
        if (c.screen.field_8464e0 == 0xffff) c.screen.field_8464e0 = 80;
        p.field_4c1db0 = 0;
        if (!kind) headquarters(c, p.drag.headquarters);
        else factory(c);
        if (p.field_4c1db0) {
            c.screen.field_4c1dac = 1;
            return;
        }
        if (!kind) return;
    } else if (p.field_83a3f4 == 5) return launch_missile(c);
    if (kind == 10 && own) {
        p.field_83a3f4 = order_cursor(c);
        if (p.field_83a3f4 == 4) {
            aim(c, b);
            p.field_83a3f4 = 0xffff;
            return;
        }
        s.field_77b762 = 0;
    }
    normal();
}

} // namespace legion
