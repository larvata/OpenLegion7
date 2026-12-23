#include "menu.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace legion {
namespace {
std::span<const std::uint8_t> bytes(std::span<const char> label) {
    return {reinterpret_cast<const std::uint8_t*>(label.data()), label.size()};
}

std::string_view string(std::span<const char> label) {
    auto end = std::find(label.begin(), label.end(), '\0');
    if (end == label.end()) throw std::runtime_error("Unterminated control text at 0x475aa1");
    return {label.data(), std::size_t(end - label.begin())};
}

std::string_view string(std::span<const std::uint8_t> label) {
    return string({reinterpret_cast<const char*>(label.data()), label.size()});
}

void copy(std::span<std::uint8_t> dst, std::string_view value) {
    if (value.size() >= dst.size()) throw std::runtime_error("Long control label at 0x476482");
    std::copy(value.begin(), value.end(), dst.begin());
    dst[value.size()] = 0;
}

std::uint32_t address(unsigned index) { return 0x592bb0 + index * 960; }
std::span<std::uint8_t> buffer(Record<960>& r) { return std::span(r.bytes).subspan(0x2c, 512); }
}

MenuSession::MenuSession(const std::filesystem::path& path, GameText& t, Random& rng, MissionInput& m,
                         MissionLoop& calls, LoadingDisplay& view, GraphicMemory& graphics)
    : app(path), text(t), random(rng), input(m), log(calls), display(view), memory(graphics), fonts(FontTables::load(app)) {
    std::ifstream exe(find_file(app, "legion.exe"), std::ios::binary);
    auto read = [&](unsigned start, auto& data) {
        exe.seekg(start - 0x402400);
        if (!exe.read(reinterpret_cast<char*>(data.bytes.data()), data.bytes.size()))
            throw std::runtime_error("Cannot load menu key tables at 0x477426");
    };
    read(0x4c1d70, scan);
    read(0x4c58a0, accepted);
}

// 0x4081a0. Keep the menu allocations in the same table as any
// active mission, even while the player opens a nested dialog.
std::span<std::uint8_t> MenuSession::load(std::string_view name, std::uint32_t& pointer) {
    const auto data = read_graphic(find_file(find_file(app, "gfx"), name), &history);
    if (data.size() > 0x7fffffff) throw std::runtime_error("Invalid menu bank size at 0x40829d");
    const auto slot = memory.allocate(std::uint32_t(data.size()), false);
    pointer = memory.address(slot);
    auto block = memory.bytes(slot);
    std::copy(data.begin(), data.end(), block.begin());
    return block;
}

// 0x4752b0. Graphics are independent allocations (0x407ec0(0)).
void MenuSession::begin(std::int16_t terrain) {
    reset(display.field_8564ec);
    auto sprites = [&](const char* name, SpriteBank& dst, unsigned index) {
        const auto data = load(name, banks[index]);
        dst.bytes.assign(data.begin(), data.end());
    };
    auto colors = [&](std::span<const std::uint8_t> col, Palette& dst, bool tint = false) {
        if (col.size() != 768) throw std::runtime_error("Unexpected menu palette length at 0x47535a");
        for (unsigned i = 0; i < 256; ++i) {
            const auto r = col[3*i], g = col[3*i+1], b = col[3*i+2];
            dst[i] = pack_rgb565(r, g, b);
            if (tint) {
                auto dim = [](int v) { return (v >> 1) + (v >> 2); };
                hover[i] = pack_rgb565(r, g, 0);
                disabled[i] = pack_rgb565(dim(r), dim(g), dim(b));
            }
        }
    };
    sprites("newfont.bim", font, 0);
    colors(load("newfont.col", banks[1]), font.palette, true);
    sprites("logo.bim", logo, 2);
    colors(load("logo.col", banks[3]), logo.palette);
    sprites("vlogo.bim", vlogo, 4);
    colors(load("vlogo.col", banks[5]), vlogo.palette);
    display.pointer_frame_4c4e74 = 0;
    sprites("ptrsele.bim", pointer, 6);
    // 0x475510..0x475578 converts this bank in place at 0x5927b0.
    colors(load("pal" + std::to_string(terrain + 1) + ".col", banks[7]), terrain_palette);
    // 0x4970f0 reads PAL1 into static storage, outside the allocation table.
    colors(read_graphic(find_file(find_file(app, "gfx"), "pal1.col")), pointer.palette);
    auto data = load("ops001.col", banks[8]);
    if (data.size() < ops.bytes.size()) throw std::runtime_error("Short OPS001.COL at 0x4755a0");
    for (unsigned i = 0; i < ops.bytes.size(); ++i) ops.bytes[i] = data[i] = std::uint8_t(data[i] << 2);
    movies.emplace(app, random);
}

// 0x493f20 publishes at most once per back lock and draws the pointer
// directly on that surface, including the two pre-menu clears.
void MenuSession::present() {
    if (!display.locked || !display.back || !display.primary) return;
    if (!pointer.bytes.empty())
        pointer.draw(*display.back, std::int16_t(display.pointer_frame_4c4e74),
                     std::int16_t(display.cursor[0]), std::int16_t(display.cursor[1]));
    display.copy_back();
}

void MenuSession::flip() {
    display.update_cursor();
    present();
    if (display.primary) {
        display.back = display.lock_back();
        if (!display.back) throw std::runtime_error("Unported menu lock failure at 0x49409e");
        display.locked = true;
    }
}

// 0x475700
void MenuSession::clear() {
    flip();
    flip();
    if (display.back) display.back->fill(0);
    display.field_8564ec = 0;
    field_4c4e78 = 0xffff;
    field_59ef44 = 1;
}

// 0x4757c0
void MenuSession::close() {
    for (int i = 0; i < 2; ++i) {
        sleep(16);
        display.update_cursor();
        flip();
        if (display.back) display.back->fill(0);
    }
    // Only the cursor address is cleared at 0x4757ff. The other
    // pointers remain in their globals after a second 0x4757c0.
    for (auto i : {8, 6, 7, 0, 1, 2, 3, 4, 5}) memory.release_address(banks[i]);
    banks[6] = 0;
    pointer.bytes.clear();
    display.pointer_bank_4c4e70 = 0;
    font.bytes.clear();
    logo.bytes.clear();
    vlogo.bytes.clear();
    display.field_8564ec = 0;
    field_4c4e78 = 0xffff;
    field_59ef44 = 1;
    movies.reset();
}

Record<960>* MenuSession::add(std::int16_t id, std::int16_t type, std::int16_t x, std::int16_t y,
                              std::int16_t w, std::int16_t h, std::span<char> label, std::uint32_t source) {
    const auto it = std::find_if(rows.begin(), rows.end(), [](const auto& r) { return r.i16(0) == -1; });
    if (it == rows.end()) return nullptr;
    const auto index = std::size_t(it - rows.begin());
    labels[index] = label;
    auto& r = *it;
    auto title = string(label);
    if (title == string(text.rows[250])) field_4c5894 = 1;
    if (title == string(text.rows[401])) field_4c5894 = 2;
    if (type == 3) {
        w = 12;
        h = 16;
    } else if (type == 0 || type == 5) h = 22;
    else if (type == 4) h = 18;
    if (label[0] != '[' && label[0] != ']' && label[0] != '\\') {
        for (char& c : label.first(title.size()))
            if (c >= 'a' && c <= 'z') c -= 32;
    }
    auto data = buffer(r);
    if (type != 6) {
        std::fill_n(data.begin(), 255, 0);
        std::copy_n(title.begin(), std::min<std::size_t>(255, title.size()), data.begin());
        if (x == -1) {
            w = text_width(fonts, bytes(label));
            x = std::int16_t(std::max(0, (640 - w) / 2));
        }
    }
    if (type == 0 || type == 7 || type == 4) {
        w = text_width(fonts, bytes(label));
        h = 19;
    }
    // 0x475a78 and 0x475aba. The last character is never split.
    std::fill_n(r.bytes.begin() + 0x22c, 400, 0);
    const auto length = string(data).size();
    unsigned count = 1;
    for (unsigned i = 0; i + 1 < length; ++i) {
        if (data[i] != '|') continue;
        data[i] = 0;
        r.set16(0x22c + 2 * count++, std::uint16_t(i + 1));
        if (count == 200) {
            data[i + 1] = 0;
            break;
        }
    }
    r.set16(0x3bc, std::uint16_t(count));
    r.set16(0, type);
    r.set16(2, id);
    r.set16(4, x);
    r.set16(6, y);
    r.set16(8, w);
    r.set16(10, h);
    r.set32(12, source);
    r.set32(40, source);
    r.set16(0x10, 1);
    r.set16(0x14, 0);
    r.set16(0x24, 0);
    r.set16(0x26, 1);
    field_5926d0[index] = type == 4 ? 0xffffffff : field_59e734;
    field_59e734 += 2;
    display.field_8564ec = 0;
    return &r;
}

Record<960>* MenuSession::row(std::int16_t id) {
    for (auto& r : rows) if (r.i16(2) == id) return &r;
    return nullptr;
}

// 0x475fc0
std::string_view MenuSession::label(std::int16_t id) {
    auto* r = row(id);
    if (!r) throw std::runtime_error("Missing control label at 0x476008");
    unsigned i = unsigned(r - rows.data());
    if (r->u32(12) == address(i) + 0x2c) return string(buffer(*r));
    return string(labels[i]);
}

// 0x476200. Hover changes during hit testing below take effect on the
// following update. The counter is decremented before type dispatch.
void MenuSession::draw() {
    log.enter(bytes("DrawPendingGadgets()."));
    blink = 1 - blink;
    auto& frame = *display.back;
    auto write = [&](std::string_view title, const Palette& colors, int x, int y, int offset) {
        pen = draw_large_text(frame, font, fonts, title, colors, std::int16_t(x), std::int16_t(y), offset);
    };
    for (unsigned i = 0; i < rows.size(); ++i) {
        auto& r = rows[i];
        const auto type = r.i16(0);
        if (type == -1 || !r.u16(0x24)) continue;
        r.set16(0x24, r.u16(0x24) - 1);
        auto repeat = [&] { r.set16(0x24, r.u16(0x24) + 1); };
        const auto x = r.i16(4), y = r.i16(6), w = r.i16(8), h = r.i16(10);
        const bool enabled = r.u16(0x10) != 0, hot = r.u16(0x12) == 1;
        const auto& colors = !enabled ? disabled : hot ? hover : font.palette;
        const int offset = hot || !enabled ? 2 : 4;
        const auto value = r.i16(0x14);
        auto source = [&] { return r.u32(12) == address(i) + 44 ? string(buffer(r)) : string(labels[i]); };
        switch (type) {
        case 0: case 7: {
            log.record(bytes("GT_BUTTON Type."));
            auto title = source();
            if (type == 7) {
                const auto n = std::clamp<int>(value, 0, r.i16(0x3bc) - 1);
                auto data = buffer(r).subspan(r.u16(0x22c + n * 2));
                r.set16(8, text_width(fonts, data));
                title = string(data);
            }
            repeat();
            copy(scratch.bytes, title);
            write(title, colors, x + 3, y + 2, offset);
            break;
        }
        case 1: {
            log.record(bytes("GT_SLIDER Type."));
            repeat();
            draw_selection(frame, 480, x, y, w + 6, h, pointer.palette[1], display.renderer);
            write(source(), colors, x + w + 10, y + 1, offset);
            const int low = r.i16(0x16), width = r.i16(0x18) - low;
            if (!width) throw std::runtime_error("Zero slider range at 0x4765c4");
            const auto thumb = x + (value - low) * w / width;
            draw_corners(frame, 480, thumb, y + 2, 5, h - 4, pointer.palette[1]);
            r.set16(0x1a, std::uint16_t(thumb));
            r.set16(0x1c, y);
            break;
        }
        case 3:
            log.record(bytes("GT_TOGGLE Type."));
            if (value == 1) write("X", colors, x + 2, y + 2, offset);
            write(source(), colors, x + 20, y + 2, offset);
            break;
        case 4: {
            log.record(bytes("GT_TEXT Type."));
            auto title = source();
            copy(scratch.bytes, title);
            write(title, scratch.bytes[0] == '[' ? font.palette : scratch.bytes[0] == '\\' ? hover : disabled,
                  x, y, 2);
            break;
        }
        case 5: {
            log.record(bytes("GT_INPUT Type."));
            repeat();
            draw_selection(frame, 480, x, y, w, h, pointer.palette[1], display.renderer);
            const auto data = buffer(r);
            const bool editing = field_4c4e78 == i;
            write(string(data), editing ? font.palette : colors, x + (w - text_width(fonts, data)) / 2, y + 3, offset);
            if (!blink && editing) draw_corners(frame, 480, pen + 1, y + 4, 6, 12, pointer.palette[1]);
            break;
        }
        case 6: log.record(bytes("GT_GRAPHIC Type.")); break;
        default: log.record(bytes("GT_???? Type.")); break;
        }
    }
    log.leave();
}

// 0x477173..0x477525. Exactly one scan, the last non-modifier below 128.
std::int16_t MenuSession::edit(Record<960>& r) {
    r.set16(0x12, 1);
    std::uint8_t code = 0xff;
    for (unsigned i = 0; i < 128; ++i) {
        if (i == 0x2a || i == 0x1d || i == 0x36 || i == 0x9d) continue;
        if (input.keys_71b3e0[i]) code = std::uint8_t(i);
    }
    if (code == key) code = 0xff;
    else key = code;
    const auto id = r.i16(2);
    auto data = buffer(r);
    if (code == 0x1c) {
        data[position] = 0;
        r.set32(12, address(field_4c4e78) + 0x2c);
        mark(id);
        field_4c4e78 = 0xffff;
        selected = id;
        if (click) click();
        return 1;
    }
    if (code == 1) {
        if (r.u32(12) != address(field_4c4e78) + 0x2c) copy(data, string(labels.at(field_4c4e78)));
        mark(id);
        field_4c4e78 = 0xffff;
        return 0;
    }
    if (code == 0x0e) {
        data[position] = 0;
        if (position) --position;
    } else if (code && code <= 0x35 && position < 20) {
        const auto c = scan.bytes[code];
        if (accepted.i32(4 * c) != -1) data[position++] = c;
    }
    if (code == 0x39 && position < 20) data[position++] = ' ';
    data[position] = '-';
    data[position + 1] = 0;
    mark(id);
    under = id;
    return 0;
}

// 0x476def..0x477b49. Later overlapping rows win. Holding both left
// samples moves a slider. Buttons activate on release at the current row.
std::int16_t MenuSession::interact(std::int16_t x, std::int16_t y) {
    under = -1;
    if (field_4c4e78 != 0xffff) return edit(rows.at(field_4c4e78));
    position = 0;
    int index = -1;
    for (unsigned i = 0; i < rows.size(); ++i) {
        auto& r = rows[i];
        if (r.i16(0) == -1) continue;
        const bool hit = r.i16(4) <= x && r.i16(6) <= y && r.i16(4) + r.i16(8) > x &&
                         r.i16(6) + r.i16(10) > y && r.u16(0x10);
        if (hit != bool(r.u16(0x12))) {
            r.set16(0x12, hit);
            mark(r.i16(2));
        }
        if (hit) index = int(i);
    }
    if (index == -1) return 0;
    auto& r = rows[index];
    under = r.i16(2);
    const auto type = r.i16(0);
    if (left == 1 && previous == 1 && type == 1) {
        const int low = r.i16(0x16), width = r.i16(0x18) - low;
        if (width <= 0 || !int(r.i16(8) / width)) throw std::runtime_error("Zero slider step at 0x4775fc");
        auto delta = std::int16_t(x - r.i16(4)) / (r.i16(8) / width);
        row(under)->set16(0x14, std::uint16_t(low + std::clamp(delta, 0, width)));
        mark(under);
        selected = under;
        return 1;
    }
    if (left || previous != 1) return 0;
    int result = 0;
    switch (type) {
    case 0: case 1:
        result = 1;
        break;
    case 3:
        r.set16(0x14, 1 - r.u16(0x14));
        mark(under);
        result = 2;
        break;
    case 7:
        r.set16(0x14, r.u16(0x14) + 1);
        if (r.i16(0x14) >= r.i16(0x3bc)) r.set16(0x14, 0);
        mark(under);
        result = 2;
        break;
    case 5:
        field_4c4e78 = std::uint16_t(index);
        r.set16(0x14, 0);
        copy(original.bytes, label(under));
        mark(under);
        break;
    default: return 0;
    }
    if (result) selected = under;
    if (click) click();
    return std::int16_t(result);
}

std::int16_t MenuSession::update() {
    elapsed = std::uint16_t(display.field_8564ec);
    display.field_8564ec = 0;
    display.update_cursor();
    selected = -1;
    flip();
    mark(-1);
    if (!display.back || !movies) throw std::runtime_error("Missing menu display at 0x476b12");
    movies->advance(*display.back, random);
    elapsed = 2;
    ++field_5926b0;
    draw();
    logo.draw(*display.back, 0, 0, 6);
    logo_frame = (logo_frame - 1) & 63;
    if (field_4c5894 == 1) vlogo.draw(*display.back, std::int16_t(logo_frame), 12, 407);
    const auto x = std::int16_t(input.read_x(poll)), y = std::int16_t(input.read_y(poll));
    previous = left;
    left = input.read_left(poll);
    display.adjustment = {};
    if (field_4c5894 == 2) return -1;
    present();
    return interact(std::min<std::int16_t>(610, x), std::min<std::int16_t>(470, y));
}

SlotDialog::SlotDialog(MenuSession& session, SaveFiles& files, bool save, std::int16_t terrain)
    : menu(session), saving(save) {
    menu.begin(terrain);
    menu.clear();
    auto& labels = save ? save_labels : menu.load_labels;
    const std::string_view empty = save ? std::string_view("..Empty..") : string(menu.text.rows[271]);
    for (unsigned i = 0; i < labels.size(); ++i) {
        auto& title = labels[i];
        if (empty.size() >= title.size()) throw std::runtime_error("Long empty slot name at 0x40e204");
        std::copy(empty.begin(), empty.end(), title.begin());
        title[empty.size()] = 0;
        if (auto file = files.read("data\\save" + std::to_string(i) + ".sav")) {
            file->read(title.data(), 20);
            opened[i] = true;
        }
    }
    for (unsigned i = 0; i < 10; ++i) {
        // Save labels live on the caller's stack. Retain their offsets
        // from EBP rather than a host address.
        const auto source = (save ? 0u - 0x220 : 0x4dc4c8) + 40 * i;
        menu.add(std::int16_t(i), save ? 5 : 0, save ? 75 : -1, std::int16_t(160 + 27 * i),
                 save ? 490 : 200, save ? 22 : 16, labels[i], source);
    }
    menu.add(600, 0, -1, 450, 200, save ? 22 : 16, menu.text.rows[273], 0x8644b0);
    menu.mark(-1);
}

bool SlotDialog::consume(std::int16_t result) {
    if (result == 1) choice = menu.selected;
    else if (!saving && menu.under != -1 && menu.under < 100 && menu.under != last) {
        last = menu.under;
        menu.mark(900);
    }
    return choice == -1;
}

void SlotDialog::accept(std::uint16_t& slot, const std::function<void(std::int16_t, std::string_view)>& save) {
    if (choice == -1 || choice == 600) return;
    if (saving) {
        if (choice < 60) save(choice, menu.label(choice));
    } else if (opened.at(choice)) slot = std::uint16_t(choice);
}
}
