#include "battlefield.hpp"
#include "step_fixture.hpp"
#include "reference.hpp"
#include <bit>
#include <iostream>

int verify_particle_light(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& w = f->world.objects;
    auto& g = f->graphics;
    auto& q = f->queue;
    legion::Battlefield r;
    w.renderer = &r;
    w.random.seed(0x12345678);
    r.maximum = 0;
    r.updated = 0;
    r.camera_x = 40;
    r.camera_y = 30;
    g.memory.allocate(1, false);
    auto bank = g.memory.allocate(1, false);
    g.palette.variants.back().set32(760, 1);
    auto back = std::make_unique<legion::Frame>();
    auto primary = std::make_unique<legion::Frame>();
    f->display.primary = primary.get();
    f->display.lock_back = [&] { return back.get(); };
    f->display.present = [](const auto&) {};
    legion::Record<4> n;
    trace.read(n.bytes);
    if (!n.u32(0)) throw std::runtime_error("Empty particle reference");
    auto bits = [](float v) { return std::bit_cast<std::uint32_t>(v); };
    auto words = [&](const auto& frame, const std::string& name) {
        if constexpr (std::endian::native == std::endian::little)
            trace.bytes({reinterpret_cast<const std::uint8_t*>(frame.data()), frame.size() * 2}, name);
        else for (auto v : frame) trace.check(v, 2, name);
    };
    for (unsigned i = 0; i < n.u32(0); ++i) {
        auto tag = "frame " + std::to_string(i) + " ";
        legion::Record<16> a;
        trace.read(a.bytes);
        for (unsigned k = 0; k < back->size(); k += 2) {
            (*back)[k] = 0x7fff;
            (*back)[k + 1] = 0xdfef;
        }
        g.palette.rgb565.set16(14, a.u16(8));
        r.emit(w, 1280 + a.u16(12), 960 + a.u16(14), a.u16(10));
        q.count = 0;
        q.fog(bank, 0x672d80);
        q.glow(a.i16(0), a.i16(2), a.i16(4), a.i16(6), 7);
        r.submit(f->display, q, g, f->start, w, f->options);
        trace.check(w.random.state(), 4, tag + "random");
        trace.check(r.count, 4, tag + "count");
        trace.check(r.clock, 4, tag + "clock");
        trace.check(r.updated, 4, tag + "last update");
        trace.check(bits(r.wind), 4, tag + "wind");
        trace.check(bits(r.velocity), 4, tag + "velocity");
        for (unsigned j = 0; j < r.smoke.size(); ++j) {
            const auto& p = r.smoke[j];
            legion::Record<32> state;
            state.set32(0, bits(p.x));
            state.set32(4, bits(p.y));
            state.set32(12, bits(p.dx));
            state.set32(16, bits(p.dy));
            state.set32(24, p.life);
            state.set32(28, p.age);
            trace.bytes(state.bytes, tag + "particle " + std::to_string(j));
        }
        words(r.span_level, tag + "levels");
        words(r.span_color, tag + "colours");
        words(*primary, tag + "surface");
    }
    trace.finish();
    std::cout << "Matched " << n.u32(0) << " light and smoke frames with all 512 particle slots\n";
    return 0;
}
