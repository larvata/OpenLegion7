#include "battlefield.hpp"
#include "reference.hpp"
#include "step_fixture.hpp"
#include <bit>
#include <iostream>

int verify_display_queue(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& w = f->world.objects;
    auto& g = f->graphics;
    auto& q = f->queue;
    legion::Battlefield r;
    auto& s = f->start;
    auto& display = f->display;
    auto back = std::make_unique<legion::Frame>();
    auto primary = std::make_unique<legion::Frame>();
    display.primary = primary.get();
    display.lock_back = [&] { return back.get(); };
    display.present = [](const auto&) {};
    g.memory.allocate(1, false);
    const auto tiles = g.memory.allocate(35088, false);
    const auto sprite = g.memory.allocate(256, false);
    legion::Record<4> n;
    trace.read(n.bytes);
    if (!n.u32(0)) throw std::runtime_error("Empty display comparison");
    trace.read(g.palette.rgb565.bytes);
    trace.read(g.palette.pairs.bytes);
    trace.read(g.memory.bytes(tiles));
    trace.read(g.memory.bytes(sprite));
    trace.read(w.layers.t);
    trace.read(s.grid_8464f0);
    trace.read(w.mission.grids.grid_672d80);
    trace.read(s.grid_85a760);
    s.field_803c40 = 1;
    for (int i : {2, 5, 7}) s.team_rows.field_6df140[i] = 1;
    w.random.seed(1);
    g.palette.variants.back().set32(760, 1);
    auto words = [&](const auto& frame, const std::string& name) {
        if constexpr (std::endian::native == std::endian::little)
            trace.bytes({reinterpret_cast<const std::uint8_t*>(frame.data()), frame.size() * 2}, name);
        else for (auto v : frame) trace.check(v, 2, name);
    };
    unsigned commands{}, cursors{};
    for (unsigned i = 0; i < n.u32(0); ++i) {
        const auto tag = "display " + std::to_string(i) + " ";
        legion::Record<24> row;
        trace.read(row.bytes);
        for (unsigned j = 0; j < back->size(); ++j) (*back)[j] = row.u16(2*(j & 1));
        display.pointer_bank_4c4e70 = row.i32(4) < 0 ? 0 : sprite;
        display.pointer_frame_4c4e74 = row.u32(4);
        display.cursor = {row.u32(8), row.u32(12)};
        f->options.mode = row.i32(16);
        q.count = row.u32(20);
        commands += q.count;
        for (unsigned k = 0; k < q.count; ++k) {
            auto& cmd = q.commands.at(k);
            trace.read(cmd.bytes);
            if (cmd.u32(0) == 0x195000) cmd.set32(0, sprite);
            if (cmd.u32(0) == 0x1e0000) cmd.set32(0, tiles);
        }
        r.submit(display, q, g, s, w, f->options);
        auto d = [&](unsigned v, const char* field) { trace.check(v, 4, tag + field); };
        if (display.pointer_bank_4c4e70) {
            ++cursors;
            d(r.cursor_x, "cursor x");
            d(r.cursor_y, "cursor y");
            d(r.cursor_frame, "cursor frame");
            d(r.cursor_bank == sprite ? 0x195000 : r.cursor_bank, "cursor bank");
        }
        d(r.height, "height");
        d(r.camera_x, "camera x");
        d(r.camera_y, "camera y");
        d(r.minimum, "minimum");
        d(r.maximum, "maximum");
        d(r.count, "particles");
        d(r.clock, "clock");
        d(r.updated, "updated");
        d(w.random.state(), "CRT");
        words(r.span_level, tag + "levels");
        words(r.span_color, tag + "colors");
        words(r.saved, tag + "saved cursor");
        words(*primary, tag + "frame");
    }
    trace.finish();
    std::cout << "Matched " << commands << " commands and " << cursors << " cursors in "
              << n.u32(0) << " display submissions\n";
    return 0;
}
