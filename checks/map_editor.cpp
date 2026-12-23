#include "files.hpp"
#include "reference.hpp"
#include "step_fixture.hpp"
#include "unit_update.hpp"
#include "temp_slots.hpp"
#include <iostream>
#include <vector>

namespace {
struct EditorEvents final : legion::StepEvents {
    unsigned polls{}, delay{};
    std::uint32_t ticks() override { throw std::logic_error("Unexpected editor tick"); }
    void poll() override { ++polls; }
    void sleep(std::uint32_t t) override { delay += t; }
};
}

int verify_map_editor(const char* reference, const char* app) {
    Reference trace(reference);
    TemporarySlots::Location location;
    const auto& root = location.root;
    const auto data = legion::find_file(root, "data");
    for (const auto* stem : {"mapt", "mapo", "mapl", "mapcx", "mapcy", "mapct"}) {
        const auto name = std::string(stem) + ".001";
        std::filesystem::copy_file(legion::find_file(legion::find_file(app, "DATA"), name), data/name);
    }
    auto f = std::make_unique<check::StepFixture>(app);
    auto& s = f->start;
    auto& in = s.input;
    auto& w = f->world.objects;
    auto& m = w.layers;
    auto& p = f->step;
    auto& editor = p.editor;
    auto& g = f->graphics;
    auto& screen = g.screen;
    EditorEvents events;
    legion::StepContext c{s, w, f->world.cursors, f->loop, f->display, p, g.sound_list, events,
                          f->options, f->text, screen, f->queue, g.tiles, g.palette, f->settings,
                          f->list, g.sample_handles, g.panels, f->music};
    p.app = &root;
    p.fonts = f->world.fonts;
    p.bank_6683e0 = 0x160000;
    g.panels.pointers = 0x150000;
    g.tiles.bank = 0x170000;
    s.field_668ccc = s.field_75ba10 = s.field_803c40 = 1;
    g.palette.field_7ffe50 = 1;
    s.field_7168ce = 5;
    s.field_71693e = 6;
    screen.field_80315c = 17;
    screen.field_7166a4 = 13;
    screen.field_85e76a = 12;
    screen.field_85e768 = 19;
    f->display.cursor_position = [] { return legion::LoadingDisplay::Point{}; };
    s.input.history[6][39] = 768;
    w.mission.grids.coordinate_types[0x3eae] = 64;
    w.random.seed(1);
    c.cursors.seed(0);
    m = {};
    for (unsigned i = 0; i < 16384; ++i) {
        m.t[2*i] = std::uint8_t(i % 3891);
        m.t[2*i+1] = std::uint8_t((i % 3891) >> 8);
        s.grid_8352f0[i] = 1;
        s.grid_83e4e0.set16(2*i, (i+63) % 1934);
        w.mission.forward[i] = (i/128 << 16) + i % 128;
    }
    auto integer = [&] {
        legion::Record<4> value;
        trace.read(value.bytes);
        return value.u32(0);
    };
    const unsigned cases = integer();
    if (!cases) throw std::runtime_error("No editor cases");
    for (unsigned address = 0x839300; address < 0x839330; ++address) {
        if (address >= 0x839304 && address < 0x839310) continue;
        trace.check(legion::terrain_byte(c, address - 0x8352f0, "0x46f23d"), 1, "unloaded sprite address");
    }
    unsigned writes = 0, draws = 0;
    for (unsigned i = 0; i < cases; ++i) {
        legion::Record<24> a;
        trace.read(a.bytes);
        in.x = a.u16(0);
        in.y = a.u16(2);
        in.left = a.u16(4);
        in.right = a.u16(6);
        in.previous_left = a.u16(8);
        in.field_716632 = a.u16(10);
        in.field_803154 = a.u16(12);
        in.keys_71b3e0.fill(0);
        for (int j = 0; j < a.u16(14); ++j) in.keys_71b3e0.at(a.u16(16+2*j)) = 1;
        f->queue.count = w.flag_6df3d4 = 0;
        events.polls = events.delay = 0;
        const std::string tag = "editor " + std::to_string(i) + " ";
        try {
            editor.update(c);
        } catch (const std::exception& error) {
            throw std::runtime_error(tag + error.what());
        }
        while (const auto len = integer()) {
            if (len > 128) throw std::runtime_error(tag + "bad file name");
            std::vector<std::uint8_t> name(len);
            trace.read(name);
            std::string leaf(name.begin(), name.end());
            std::replace(leaf.begin(), leaf.end(), '\\', '/');
            auto path = legion::find_file(leaf.find('/') == std::string::npos ? root : data,
                                           std::filesystem::path(leaf).filename().string());
            trace.check(std::uint32_t(std::filesystem::file_size(path)), 4, tag + leaf + " length");
            std::ifstream input(path, std::ios::binary);
            const std::vector<std::uint8_t> contents{std::istreambuf_iterator<char>(input), {}};
            trace.bytes(contents, tag + leaf);
            ++writes;
        }
        unsigned k = 0;
        for (auto v : {editor.tile, editor.alternate, editor.scroll_x, editor.scroll_y, editor.width, editor.height,
                       editor.x0, editor.y0, editor.x1, editor.y1, editor.building, editor.variant, editor.placed,
                       editor.macro, editor.help, editor.weapons, editor.unit, editor.barrel, editor.side})
            trace.check(v, 2, tag + "control " + std::to_string(k++));
        for (std::uint16_t v : {s.field_7168ce, s.field_71693e, s.field_859528, s.field_85952a,
                               m.coordinate_count, s.field_716676, s.field_6dd270, s.field_753410, s.field_6dd17c,
                               g.palette.field_7ffe50, std::uint16_t(w.flag_6df3d4), s.field_83a3f2, in.field_67fdbc,
                               s.field_773408, s.field_805a54, s.field_79fde4, s.profile.map_50747c, s.field_7733fe})
            trace.check(v, 2, tag + "field " + std::to_string(k++));
        for (auto v : {s.field_4b5b3c, s.field_4b5b40, editor.ore, w.random.state(), c.cursors.main.state(),
                       c.cursors.effects.state(), events.polls, events.delay, f->display.field_7533c8})
            trace.check(v, 4, tag + "counter " + std::to_string(k++));
        for (auto v : in.keys_71b3e0) trace.check(v, 2, tag + "key");
        trace.bytes(s.field_6df1b0.bytes, tag + "message");
        trace.bytes(editor.tiles.bytes, tag + "tiles");
        trace.bytes(editor.terrain.bytes, tag + "terrain");
        trace.bytes(editor.placed_type.bytes, tag + "type");
        trace.bytes(editor.placed_x.bytes, tag + "x");
        trace.bytes(editor.placed_y.bytes, tag + "y");
        trace.bytes(editor.macro_tiles.bytes, tag + "macro tiles");
        trace.bytes(editor.macro_land.bytes, tag + "macro land");
        trace.bytes(editor.macro_width.bytes, tag + "macro widths");
        trace.bytes(editor.macro_height.bytes, tag + "macro heights");
        trace.bytes(m.t, tag + "map");
        trace.bytes(s.grid_83e4e0.bytes, tag + "selector");
        trace.bytes(s.grid_8352f0, tag + "land");
        trace.bytes(m.o, tag + "ore");
        trace.bytes(m.cx, tag + "cx");
        trace.bytes(m.cy, tag + "cy");
        trace.bytes(m.ct, tag + "ct");
        trace.bytes(w.mission.grids.coordinate_types, tag + "marks");
        trace.bytes(s.grid_7f7e30, tag + "radar");
        trace.bytes(s.grid_7fbe50, tag + "deposits");
        trace.bytes(w.mission.grids.grid_668cf0, tag + "refresh");
        trace.bytes(w.mission.grids.grid_70e620, tag + "area");
        trace.bytes(w.units[179].bytes, tag + "preview");
        trace.bytes(s.offsets.tox.bytes, tag + "tox");
        trace.bytes(s.offsets.toy.bytes, tag + "toy");
        trace.bytes(s.offsets.w1ox.bytes, tag + "w1ox");
        trace.bytes(s.offsets.w1oy.bytes, tag + "w1oy");
        trace.bytes(s.offsets.w2ox.bytes, tag + "w2ox");
        trace.bytes(s.offsets.w2oy.bytes, tag + "w2oy");
        trace.check(c.queue.count, 4, tag + "commands");
        trace.rows(std::span(c.queue.commands).first(c.queue.count), tag + "command");
        draws += c.queue.count;
    }
    trace.finish();
    std::cout << "Matched " << cases << " editor frames, " << draws << " draws and " << writes << " writes\n";
    return 0;
}
