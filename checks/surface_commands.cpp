#include "battlefield.hpp"
#include "step_fixture.hpp"
#include "reference.hpp"
#include <algorithm>
#include <bit>
#include <iostream>

int verify_surface_commands(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& g = f->graphics;
    auto& q = f->queue;
    legion::Battlefield r;
    auto back = std::make_unique<legion::Frame>();
    auto primary = std::make_unique<legion::Frame>();
    f->display.primary = primary.get();
    f->display.lock_back = [&] { return back.get(); };
    f->display.present = [](const auto&) {};
    g.memory.allocate(1, false);
    const auto id = g.memory.allocate(260, false);
    legion::Record<4> n;
    trace.read(n.bytes);
    if (!n.u32(0)) throw std::runtime_error("Empty drawing reference");
    auto words = [&](const auto& frame, const std::string& name) {
        if constexpr (std::endian::native == std::endian::little)
            trace.bytes({reinterpret_cast<const std::uint8_t*>(frame.data()), frame.size() * 2}, name);
        else for (auto v : frame) trace.check(v, 2, name);
    };
    for (unsigned i = 0; i < n.u32(0); ++i) {
        auto tag = "draw " + std::to_string(i) + " ";
        legion::Record<276> a;
        trace.read(a.bytes);
        r.height = a.u16(2);
        for (unsigned j = 0; j < back->size(); ++j) (*back)[j] = a.u16(12 + (j & 1) * 2);
        g.palette.rgb565.set16(14, a.u16(16));
        for (unsigned j = 0; j < 16; ++j)
            g.palette.pairs.set32(4 * (0x107 + j * 257), a.u32(16) + j * 0x07091151u);
        auto data = g.memory.bytes(id);
        data[0] = 16;
        std::copy_n(a.bytes.begin() + 20, 256, data.begin() + 4);
        q.count = 0;
        if (a.u16(0) == 19) q.command_13(a.i16(4), a.i16(6));
        else {
            auto& cmd = q.commands[q.count++];
            cmd.set32(0, std::uint32_t(id));
            cmd.set32(8, a.u32(4));
            cmd.set16(14, 7);
            cmd.set32(16, a.u32(8));
            cmd.set16(24, a.u16(0));
        }
        r.submit(f->display, q, g, f->start, f->world.objects, f->options);
        trace.bytes(data, tag + "point list");
        words(r.span_level, tag + "levels");
        words(r.span_color, tag + "colors");
        words(*primary, tag + "surface");
    }
    trace.finish();
    std::cout << "Matched " << n.u32(0) << " fades, radial pulses and point lists\n";
    return 0;
}
