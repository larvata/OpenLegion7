#include "map_editor.hpp"
#include "crt_format.hpp"
#include "files.hpp"
#include "mission_step.hpp"
#include "player_controls.hpp"
#include "unit_update.hpp"
#include <algorithm>
#include <fstream>
#include <string>

namespace legion {
namespace {
using I = std::int16_t;
using Bytes = std::span<const std::uint8_t>;

bool inside(int x, int y) {
    return unsigned(x) < 128 && unsigned(y) < 128;
}

I get_tile(const MapLayers& m, int i) {
    return I(m.t.at(2*i) | m.t.at(2*i+1) << 8);
}

void set_tile(MapLayers& m, int i, std::uint16_t value) {
    m.t.at(2*i) = std::uint8_t(value);
    m.t.at(2*i+1) = std::uint8_t(value >> 8);
}

Bytes string_at(const StepContext& c, unsigned address) {
    const auto& t = c.world.tables;
    if (address - 0x4b8294u < t.editor_labels.bytes.size())
        return Bytes(t.editor_labels.bytes).subspan(address - 0x4b8294);
    if (address - 0x4b6658u < t.editor_dialog.bytes.size())
        return Bytes(t.editor_dialog.bytes).subspan(address - 0x4b6658);
    if (address - 0x4baa70u < t.vehicle_tokens().bytes.size())
        return Bytes(t.vehicle_tokens().bytes).subspan(address - 0x4baa70);
    throw std::runtime_error("Unknown editor label at 0x436b7d");
}

std::string_view as_text(Bytes bytes) {
    return {reinterpret_cast<const char*>(bytes.data()), crt_strlen(bytes)};
}

void text(StepContext& c, Bytes str, int x, int y) {
    c.queue.text(c.step.fonts, str, c.step.bank_6683e0, I(x), I(y));
}

void show(StepContext& c, unsigned format, int x, int y, std::initializer_list<CrtArg> args) {
    auto& scratch = c.step.editor.label.bytes;
    crt_sprintf(scratch, as_text(string_at(c, format)), args);
    text(c, scratch, x, y);
}

const std::filesystem::path& directory(const StepContext& c) {
    if (!c.step.app) throw std::runtime_error("Missing editor files at 0x408440");
    return *c.step.app;
}

std::filesystem::path target(const std::filesystem::path& dir, const std::string& name) {
    return lookup_file(dir, name).value_or(dir / name);
}

void output(std::ostream& out, Bytes bytes) {
    out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
}

// 0x408440 opens in binary mode. On failed open it simply returns.
void save_bytes(const std::filesystem::path& dir, const std::string& name, Bytes bytes) {
    std::ofstream out(target(dir, name), std::ios::binary);
    if (out) output(out, bytes);
}

void write_offsets(const StepContext& c) {
    const auto& offsets = c.s.offsets;
    const auto dir = find_file(directory(c), "DATA");
    save_bytes(dir, "tox.bin", offsets.tox.bytes);
    save_bytes(dir, "toy.bin", offsets.toy.bytes);
    save_bytes(dir, "w1ox.bin", offsets.w1ox.bytes);
    save_bytes(dir, "w1oy.bin", offsets.w1oy.bytes);
    save_bytes(dir, "w2ox.bin", offsets.w2ox.bytes);
    save_bytes(dir, "w2oy.bin", offsets.w2oy.bytes);
}

void refresh(StepContext& c) {
    c.world.layers.l = c.s.grid_8352f0;
    c.world.draw_radar_map(c.s, c.world.mission.terrain);
    c.s.field_83a3f2 = 1;
}

void rebuild(StepContext& c) {
    auto& m = c.world.layers;
    m.l = c.s.grid_8352f0;
    rebuild_coordinates(m, c.world.mission.grids.coordinate_types);
}
}

// 0x43777c and 0x4385db. The upper limits are inclusive. Even when
// the mouse is outside the window, the clipped part can land on the map.
void MapEditor::paste(StepContext& c, int x, int y) {
    for (int j = 0; j <= height; ++j) {
        for (int i = 0; i <= width; ++i) {
            if (!inside(x+i, y+j)) continue;
            const int at = 2 * (40*i+j);
            const int cell = 128 * (x+i) + y+j;
            set_tile(c.world.layers, cell, tiles.u16(at));
            c.s.grid_8352f0[cell] = terrain.bytes.at(at);
        }
    }
}

// 0x43830f..0x438b0c. Right-drag copies a rectangle on release. The
// alternate tile bank uses the same selection but writes land type 1.
void MapEditor::blocks(StepContext& c, int x, int y, int px, int py) {
    auto& s = c.s;
    auto& m = c.world.layers;
    auto& in = s.input;
    auto& key = in.keys_71b3e0;
    const auto& screen = c.screen;
    const int left = I(screen.field_85e76a), top = I(screen.field_85e768);
    const int cols = I(screen.field_80315c), rows = I(screen.field_7166a4);
    auto marker = [&](int index, int dx, int dy) {
        c.queue.animation(c.panels.pointers, I(index), I(left + dx), I(top + dy));
    };
    if (!in.right) {
        const bool release = x0 != -1;
        if (release) {
            if (x1 < x0) std::swap(x1, x0);
            if (y1 < y0) std::swap(y1, y0);
            width = I(x1 - x0);
            height = I(y1 - y0);
            for (int i = 0; i <= width; ++i) {
                for (int j = 0; j <= height; ++j) {
                    const int at = 2 * (40*i+j);
                    if (unsigned(at + 1) >= tiles.bytes.size())
                        throw std::runtime_error("Editor block outside 0x4dc680 at 0x4383ea");
                    const int cell = (x0+i)*128 + y0+j;
                    tiles.set16(at, get_tile(m, cell));
                    terrain.set16(at, alternate ? 1 : s.grid_8352f0.at(cell));
                }
            }
            x0 = y0 = -1;
        }
        if (!alternate) {
            if (width == -1) {
                if (px != -1) c.queue.preview(c.tiles.bank, tile, I(left+px), I(top+py));
                if (in.left && inside(x, y)) set_tile(m, 128*x+y, tile);
            } else {
                if (px != -1) {
                    tile = tiles.i16(0);
                    for (int j = 0; j <= height; ++j) {
                        for (int i = 0; i <= width; ++i) {
                            if (px + 32*i < 32*cols && py + 32*j < 32*rows)
                                c.queue.preview(c.tiles.bank, tiles.i16(2*(40*i+j)), I(left+px+32*i), I(top+py+32*j));
                        }
                    }
                }
                if (in.left) paste(c, x, y);
            }
        } else if (release) {
            key[0x39] = 1;
        } else {
            if (px != -1) {
                marker(2, px, py);
                marker(3, px, py);
            }
            if (!in.left && in.previous_left && inside(x, y)) {
                key[0x39] = 1;
                tile = get_tile(m, x*128+y);
                x0 = y0 = width = height = -1;
            }
        }
        c.world.flag_6df3d4 = 1;
    } else if (inside(x, y)) {
        if (x0 == -1) {
            x0 = I(x);
            y0 = I(y);
        }
        x1 = I(x);
        y1 = I(y);
        const int a = x0 - I(s.field_7168ce), b = y0 - I(s.field_71693e);
        for (int i = a; i <= x1 - I(s.field_7168ce); ++i)
            if (i >= 0 && b >= 0 && i < cols && b < rows) marker(3, 32*i, 32*b);
        for (int j = b; j <= y1 - I(s.field_71693e); ++j)
            if (a >= 0 && j >= 0 && a < cols && j < rows) marker(2, 32*a, 32*j);
        c.world.flag_6df3d4 = 1;
    }
    if (key[0x39]) {
        alternate = I(1 - alternate);
        std::swap_ranges(m.t.begin(), m.t.end(), s.grid_83e4e0.bytes.begin());
        key[0x39] = 0;
        const auto old_x = s.field_7168ce, old_y = s.field_71693e;
        s.field_859528 = s.field_7168ce = scroll_x;
        s.field_85952a = s.field_71693e = scroll_y;
        scroll_x = I(old_x);
        scroll_y = I(old_y);
        c.world.flag_6df3d4 = 1;
    }
}

// 0x43750b..0x437a95. A removed entry is filled from the end only
// when the matching slot is strictly positive.
void MapEditor::edit_buildings(StepContext& c, int x, int y) {
    auto& key = c.s.input.keys_71b3e0;
    for (int scan : {2, 3}) {
        if (!key[scan]) continue;
        building = I((building + (scan == 2 ? 22 : 1)) % 23);
        const auto& rule = c.world.tables.buildings.at(building);
        width = I(rule.i16(2*variant) - 1);
        height = I(rule.i16(4 + 2*variant) - 1);
        for (int i = 0; i <= width; ++i) {
            for (int j = 0; j <= height; ++j) {
                const int at = 2 * (40*i+j);
                terrain.set16(at, 4);
                tiles.set16(at, rule.u16(56 + 2*(100*variant + 10*j + i)));
            }
        }
        key[scan] = 0;
    }
    if (key[4] && placed < 399) {
        placed_type.set16(2*placed, building);
        placed_x.set16(2*placed, x);
        placed_y.set16(2*placed, y);
        ++placed;
        paste(c, x, y);
        key[4] = 0;
    }
    if (key[5]) {
        for (int i = 0; i < placed; ++i) {
            if (placed_x.i16(2*i) != x || placed_y.i16(2*i) != y || placed_type.i16(2*i) != building) continue;
            --placed;
            if (i > 0) {
                for (auto* row : {&placed_type, &placed_x, &placed_y}) row->set16(2*i, row->u16(2*placed));
            }
            for (int j = y; j <= y+height; ++j) {
                for (int k = x; k <= x+width; ++k) {
                    if (!inside(k, j)) continue;
                    set_tile(c.world.layers, k*128+j, 6 + ((j*k) & 1));
                    c.s.grid_8352f0[k*128+j] = 1;
                }
            }
            break;
        }
        key[5] = 0;
    }
    if (key[0xb]) {
        std::ofstream file(target(directory(c), "aibuild.tmp"), std::ios::binary);
        if (!file) throw std::runtime_error("Missing output at 0x4379ac");
        for (int i = 0; i < placed; ++i) {
            const auto type = placed_type.i16(2*i);
            const auto name = Bytes(c.world.tables.building_tokens().bytes).subspan(20*type);
            const auto value = (std::uint32_t(placed_x.i16(2*i)) << 8) | std::uint32_t(placed_y.i16(2*i));
            file << as_text(name) << '=' << std::hex << value << '\n';
        }
        key[0xb] = 0;
    }
}

// 0x437433 and 0x437baf. The stored stride is 15 by 15, while the
// current brush has stride 40. Large brushes can cross macro boundaries.
void MapEditor::edit_macros(StepContext& c) {
    auto& count = c.s.field_6dd17c;
    auto& key = c.s.input.keys_71b3e0;
    if (key[0x32] && I(count) < 49) {
        macro_width.set16(2*count, width);
        macro_height.set16(2*count, height);
        for (int i = 0; i <= width; ++i) {
            for (int j = 0; j <= height; ++j) {
                const int at = 2*(225*count+15*i+j);
                macro_tiles.set16(at, tiles.u16(2*(40*i+j)));
                macro_land.set16(at, terrain.u16(2*(40*i+j)));
            }
        }
        key[0x32] = 0;
        ++count;
    }
}

void MapEditor::files(StepContext& c) {
    auto& count = c.s.field_6dd17c;
    auto& key = c.s.input.keys_71b3e0;
    if (key[0x33] || key[0x34]) {
        macro += (key[0x34] != 0) - (key[0x33] != 0);
        if (macro < 0) macro = I(count - 1);
        if (macro >= I(count)) macro = 0;
        // With no stored macros the words before 0x6dd1a0 and
        // 0x6d7920 are read, as are the preceding tile and land rows.
        const auto& marks = c.world.mission.grids.coordinate_types;
        auto mark = [&](int index) { return I(marks.at(index) | (marks.at(index+1) << 8)); };
        width = macro < 0 ? 0 : macro_width.i16(2*macro); // padding at 0x6dd19e
        height = macro < 0 ? mark(0x3ffe) : macro_height.i16(2*macro);
        for (int i = 0; i <= width; ++i) {
            for (int j = 0; j <= height; ++j) {
                const int at = 2*(225*macro+15*i+j);
                if (at < 0) {
                    // 0x6cdf6e is part of input history row 6, while
                    // 0x6d77ce is in the last rows of the mark grid.
                    tiles.set16(2*j, c.s.input.history[6].at(39+j));
                    terrain.set16(2*j, mark(0x3eae + 2*j));
                } else {
                    tiles.set16(2*(40*i+j), macro_tiles.u16(at));
                    terrain.set16(2*(40*i+j), macro_land.u16(at));
                }
            }
        }
        key[0x33] = key[0x34] = 0;
    }
    if (key[0x31] || (key[0x30] && I(count) > 0)) {
        const auto file = target(directory(c), "macros.mac");
        Record<2> size;
        const std::span<std::uint8_t> fields[]{macro_tiles.bytes, macro_land.bytes, macro_width.bytes,
                                               macro_height.bytes, size.bytes};
        if (key[0x31]) {
            std::ifstream in(file, std::ios::binary);
            if (!in) throw std::runtime_error("Missing macros.mac at 0x437cf8");
            size.set16(0, count);
            for (auto a : fields) in.read(reinterpret_cast<char*>(a.data()), a.size());
            count = size.u16(0);
            key[0x31] = 0;
        }
        if (key[0x30] && I(count) > 0) {
            std::ofstream out(file, std::ios::binary);
            if (!out) throw std::runtime_error("Missing output at 0x437d9a");
            size.set16(0, count);
            for (auto a : fields) output(out, a);
            key[0x30] = 0;
        }
    }
    if (alternate) return;
    auto& load = c.s.field_7733fe; // reused power deficit word
    for (int scan : {0x1f, 0x26}) {
        if (!key[scan]) continue;
        load = scan == 0x26;
        choose_file(c);
        if (key[0x1c]) {
            auto& m = c.world.layers;
            const auto dir = find_file(directory(c), "DATA");
            auto path = [&](std::string prefix) {
                auto suffix = std::to_string(1000 + c.s.profile.map_50747c);
                return prefix + "." + suffix.substr(1);
            };
            if (!load) {
                // 0x437e76 writes only the three coordinate arrays.
                // The two temporary transforms cancel before returning.
                m.cx[5998] = std::uint8_t(m.coordinate_count);
                m.cx[5999] = std::uint8_t(m.coordinate_count >> 8);
                save_bytes(dir, path("MAPCX"), m.cx);
                save_bytes(dir, path("MAPCY"), m.cy);
                save_bytes(dir, path("MAPCT"), m.ct);
            } else {
                auto read = [&](const std::string& stem, std::span<std::uint8_t> bytes) {
                    const auto name = find_file(dir, path(stem));
                    auto length = std::filesystem::file_size(name);
                    if (length > bytes.size()) throw std::runtime_error("Oversized editor layer at 0x408360");
                    m.last_file_size = std::uint32_t(length);
                    std::ifstream in(name, std::ios::binary);
                    in.read(reinterpret_cast<char*>(bytes.data()), length);
                };
                read("MAPT", m.t);
                read("MAPO", m.o);
                read("MAPL", m.l);
                read("MAPCX", m.cx);
                read("MAPCY", m.cy);
                read("MAPCT", m.ct);
                m.coordinate_count = std::uint16_t(m.cx[5998] | (m.cx[5999] << 8));
                decode_land(m);
                c.s.grid_8352f0 = m.l;
            }
        }
        key[scan] = key[0x1c] = key[1] = 0;
        if (load) placed = 0;
    }
}

// 0x437a95 consumes both CRT and effects-table values for every attempt.
// The original upper coordinate cutoff is 254, not the map width.
void MapEditor::scatter(StepContext& c) {
    auto pick = [&] {
        const auto value = c.cursors.effects.mask(255);
        return int((value + c.world.random.draw()) & 127);
    };
    for (int n = 0; n < 20; ++n) {
        const int x = pick(), y = pick();
        if (!x || !y) continue;
        bool open = true;
        for (int offset : {0, -1, 127, 128, 129, 1, -127, -128, -129}) {
            if (terrain_byte(c, x*128 + y + offset, "Unknown editor land at 0x437b2a") != 1) {
                open = false;
                break;
            }
        }
        if (open) set_tile(c.world.layers, x*128+y, tile);
    }
    c.s.input.keys_71b3e0[0x1e] = 0;
}

// 0x46efc7. A pass visits ore added earlier in the same pass.
void MapEditor::generate_ore(StepContext& c) {
    auto& m = c.world.layers.o;
    auto& rng = c.cursors.main;
    m.fill(0);
    ore = 0;
    int prev_x = 0, prev_y = 0, seeds = 0;
    for (int n = 0; n < 16000 && seeds < 15; ++n) {
        const int x = 16 * rng.remainder(8), y = 16 * rng.remainder(8);
        const int dx = prev_x - x, dy = prev_y - y;
        if (c.s.grid_8352f0[x*128+y] != 1 || m[x*128+y] || I(dx*dx+dy*dy) <= 150) continue;
        m[x*128+y] = std::uint8_t(rng.mask(3) + 1);
        ore += m[x*128+y];
        ++seeds;
        prev_x = x;
        prev_y = y;
    }
    for (int n = 0; n < 80 && ore < 55000; ++n) {
        for (int x = 1; x < 127; ++x) {
            for (int y = 1; y < 127; ++y) {
                if (!m[x*128+y] || rng.mask(3) > 2) continue;
                int dx = int(rng.remainder(5)) - 2, dy = int(rng.remainder(5)) - 2;
                auto cell = [&] { return (x+dx)*128 + y+dy; };
                auto land = [&] { return terrain_byte(c, cell(), "Unknown editor land at 0x46f23d"); };
                if (land() != 1) dx = -dx;
                if (land() != 1) dy = -dy;
                if (land() != 1) continue;
                if (std::size_t(cell()) >= m.size()) throw std::runtime_error("Ore outside 0x67bd90 at 0x46f2cc");
                if (m[cell()] < 16) {
                    ++m[cell()];
                    ++ore;
                }
            }
        }
    }
}

// 0x438c10. The waits use a different cursor and timer path from
// 0x494060. The four other 0x4949xx/0x494axx display calls are RETs.
void MapEditor::choose_file(StepContext& c) {
    auto& in = c.s.input;
    auto& key = in.keys_71b3e0;
    auto& map = c.s.profile.map_50747c;
    auto poll = [&] { c.events.poll(); };
    for (;;) {
        c.step.field_a820dc = 1;
        c.step.field_a820e4 = 0;
        in.read_left(poll);
        show(c, 0x4b84e4, 5, 20, {std::uint32_t(I(map))});
        for (int i = 0; i < 4; ++i) text(c, string_at(c, 0x4b6658 + 24*i), 5, 40 + 6*i);
        text(c, string_at(c, 0x4b66b8 + 20*c.s.field_7733fe), 5, 10);
        in.read_left(poll);
        c.display.flip();
        if (key[0xc8]) {
            map = std::min<int>(I(map + 1), 999);
            key[0xc8] = 0;
        } else if (key[0xd0]) {
            map = std::max<int>(I(map - 1), 0);
            key[0xd0] = 0;
        } else if (key[1] || key[0x1c]) break;
    }
    for (int i = 0; i < 2; ++i) {
        c.events.sleep(16);
        c.display.update_cursor();
        c.display.flip();
    }
    c.step.field_a820e4 = 0;
}

// 0x436979..0x436fdc. Unit 179 is the live preview, including the
// ordinary draw callback and any changes it makes to the unit.
void MapEditor::draw_weapon(StepContext& c) {
    auto& s = c.s;
    auto& u = c.world.units[179];
    auto& key = s.input.keys_71b3e0;
    auto& offsets = s.offsets;
    const auto& rules = c.world.tables.units;
    int kind = unit;
    if (u.i16(4) == 1 && (unit == 7 || unit == 2)) kind = 9 - unit;
    u.set16(0, 1);
    u.set16(12, 1);
    u.set16(2, kind);
    if (!rules.at(unit).u16(28)) u.set16(0x656, 99);
    u.set32(0x18, std::uint32_t(I(s.field_7168ce)+8) << 21);
    u.set32(0x1c, std::uint32_t(I(s.field_71693e)+6) << 21);
    u.set32(0xcc, rules.at(kind).u32(64));
    draw_unit(c, 179);
    side = u.i16(4);
    auto muzzle = [&] { return 2*(64*unit + side + (I(u.u32(0x50) >> 16) & ~1)); };
    auto& horizontal = barrel ? offsets.w2ox : offsets.w1ox;
    auto& vertical = barrel ? offsets.w2oy : offsets.w1oy;
    const auto x = I((u.i32(0x18) >> 16) + horizontal.i16(muzzle()) - 32*s.field_7168ce);
    const auto y = I((u.i32(0x1c) >> 16) + vertical.i16(muzzle()) - 32*s.field_71693e);
    c.queue.pixel(x, y, c.world.field_6df3b0 & 15);
    show(c, 0x4b8454, 510, 30, {std::uint32_t(barrel), std::uint32_t(side)});
    show(c, side ? 0x4b8438 : 0x4b8444, 510, 40, {});
    const auto& rule = rules.at(unit);
    const auto& name = c.text.rows.at((rule.u32(48) - 0x85ef60) / 80);
    show(c, 0x4b8430, 320, 50, {Bytes(reinterpret_cast<const std::uint8_t*>(name.data()), name.size()),
                                string_at(c, 0x4baa70 + 20*unit)});
    show(c, rule.i16(44) == 0 ? 0x4b842c : rule.i16(44) == 1 ? 0x4b8428 : 0x4b8424, 478, 40, {});
    c.world.mark_rectangle(I(s.field_7168ce+14), I(s.field_71693e+1), 5, 4);
    if (key[0x1f]) {
        key[0x1f] = 0;
        side = I(1-u.i16(4));
        u.set16(4, side);
    }
    if (key[0xd]) {
        unit = I((unit+1)%44);
        key[0xd] = 0;
    }
    if (key[0xc]) {
        unit = I((unit+43)%44);
        key[0xc] = 0;
    }
    const bool shift = s.input.field_716632;
    for (int scan : {0x18, 0x19, 0x10, 0x1e}) {
        if (!key[scan]) continue;
        const bool axis = scan == 0x18 || scan == 0x19;
        const int amount = scan == 0x18 || scan == 0x10 ? -1 : 1;
        if (shift) {
            auto& a = axis ? horizontal : vertical;
            a.set16(muzzle(), a.u16(muzzle()) + amount);
        } else {
            auto& a = axis ? offsets.tox : offsets.toy;
            const int at = 64*unit + (I(u.u32(0x34) >> 16) & ~1);
            a.set16(at, a.u16(at) + amount);
            key[scan] = 0;
        }
    }
    for (int scan : {0x34, 0x33}) {
        if (!key[scan]) continue;
        const auto at = shift ? 0x34 : 0x50;
        u.set32(at, u.u32(at) + (scan == 0x34 ? 0x20000u : -0x20000u));
        for (int k : {0x34, 0x50}) u.set32(k, u.u32(k) & 0x3f0000u);
        key[scan] = 0;
    }
    if (key[0x11]) {
        if (++side == 2) side = 0;
        key[0x11] = 0;
    }
    if (key[0x30]) {
        if (++barrel == 2) barrel = 0;
        key[0x30] = 0;
    }
}

// 0x4368a0..0x438c09.
void MapEditor::update(StepContext& c) {
    auto& s = c.s;
    auto& m = c.world.layers;
    auto& in = s.input;
    auto& key = in.keys_71b3e0;
    auto& dirty = c.world.flag_6df3d4;
    post_status(s, string_at(c, 0x4b8478), -1);
    show(c, 0x4b8470, 530, 12, {std::uint32_t(tile)});
    show(c, 0x4b8468, 530, 21, {std::uint32_t(macro)});
    if (weapons) draw_weapon(c);
    if (key[0x3e]) {
        write_offsets(c);
        weapons = I(1 - weapons);
        key[0x44] = 0; // F4 is tested, but F10 is cleared
        auto& u = c.world.units[179];
        if (weapons) {
            u.set16(0x656, 0);
            for (int at : {0x34, 0x50, 0x38}) u.set32(at, 0);
        } else u.set16(0, 0);
    }
    if (key[1] || key[0x2d]) write_offsets(c);
    if (weapons) return;
    if (help) {
        constexpr unsigned lines[]{0x4b840c, 0x4b83ec, 0x4b83d8, 0x4b83c4, 0x4b83b0,
                                   0x4b8398, 0x4b8380, 0x4b8368, 0x4b834c, 0x4b833c,
                                   0x4b832c, 0x4b831c, 0x4b8308, 0x4b82e8, 0x4b82d4};
        int y = 40;
        for (auto address : lines) {
            text(c, string_at(c, address), 340, y);
            y += 10;
        }
    }
    if (key[0x3b]) {
        key[0x3b] = 0;
        help = I(1 - help);
    }
    const auto& screen = c.screen;
    int px = I(in.x - screen.field_85e76a) >> 5;
    int py = I(in.y - screen.field_85e768) >> 5;
    int x = -1, y = -1;
    if (px >= 0 && py >= 0 && px < I(screen.field_80315c) && py < I(screen.field_7166a4)) {
        x = I(px + s.field_7168ce);
        y = I(py + s.field_71693e);
        px *= 32;
        py *= 32;
        show(c, 0x4b82c4, 530, 3, {std::uint32_t(x), std::uint32_t(y)});
        show(c, 0x4b82b0, 510, 30, {std::uint32_t(x), std::uint32_t(y)});
    } else px = py = -1;
    edit_macros(c);
    edit_buildings(c, x, y);
    if (key[0x1e]) scatter(c);
    files(c);
    if (!alternate) {
        if (key[0x13]) {
            s.field_753410 = 1;
            m.coordinate_count = 0;
            m.l = s.grid_8352f0;
            for (int i = 0; i < 128; i += 11)
                for (int j = 0; j < 128; j += 11) add_coordinate(m, i, j, 1, true);
            s.field_753410 = 0;
            rebuild(c);
            key[0x13] = 0;
        }
        if (key[0x18]) {
            generate_ore(c);
            key[0x18] = 0;
        }
        if (key[0x2e]) {
            m.t.fill(0);
            m.o.fill(0);
            s.grid_8352f0.fill(0);
            m.cx.fill(0);
            m.cy.fill(0);
            m.ct.fill(0);
            m.coordinate_count = 0;
            placed = 0;
            key[0x2e] = 0;
            refresh(c);
        }
        dirty = 1;
    }
    // The mode from the preceding frame chooses the editor. Shift and
    // control take effect only on the following call.
    if (s.field_716676) {
        if (inside(x, y)) {
            if (in.left) s.grid_8352f0[x*128+y] = key[0x1d] ? 64 : 0;
            if (in.right) s.grid_8352f0[x*128+y] = 1;
        }
        dirty = 1;
        s.field_716676 = in.field_716632 != 0;
        return;
    }
    if (s.field_6dd270) {
        if (in.right && inside(x, y)) {
            m.l = s.grid_8352f0;
            add_coordinate(m, x, y, 9, s.field_753410 != 0);
        }
        dirty = 1;
        s.field_6dd270 = in.field_803154 != 0;
        return;
    }
    blocks(c, x, y, px, py);
    s.field_716676 = in.field_716632 != 0;
    s.field_6dd270 = in.field_803154 != 0;
    if (key[0xf]) refresh(c);
    if (!alternate && (key[0x2d] || (key[1] && in.field_716632))) {
        rebuild(c);
        c.palette.field_7ffe50 = 0;
        s.field_716676 = 0;
        dirty = 1;
        refresh(c);
        in.field_67fdbc = 0xffff;
        key[1] = 0;
    }
}
}
