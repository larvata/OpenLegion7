#include "battlefield.hpp"
#include "step_fixture.hpp"
#include "reference.hpp"
#include <algorithm>
#include <bit>
#include <iostream>

int verify_ray(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& w = f->world.objects;
    auto& g = f->graphics;
    auto& q = f->queue;
    legion::Battlefield r;
    auto back = std::make_unique<legion::Frame>();
    auto primary = std::make_unique<legion::Frame>();
    f->display.primary = primary.get();
    f->display.lock_back = [&] { return back.get(); };
    f->display.present = [](const auto&) {};
    legion::Record<4> n;
    trace.read(n.bytes);
    if (!n.u32(0)) throw std::runtime_error("Empty ray reference");
    auto words = [&](const auto& frame, const std::string& name) {
        if constexpr (std::endian::native == std::endian::little)
            trace.bytes({reinterpret_cast<const std::uint8_t*>(frame.data()), frame.size() * 2}, name);
        else for (auto v : frame) trace.check(v, 2, name);
    };
    for (unsigned i = 0; i < n.u32(0); ++i) {
        auto tag = "frame " + std::to_string(i) + " ";
        legion::Record<20> a;
        trace.read(a.bytes);
        w.random.seed(a.u32(16));
        back->fill(a.u16(14));
        g.palette.pairs.set32(4 * 257 * 7, a.u16(12) * 65537u);
        q.count = 0;
        q.ray(a.i16(0), a.i16(2), a.i16(4), a.i16(6), a.i16(8), a.i16(10), 7);
        r.submit(f->display, q, g, f->start, w, f->options);
        trace.check(w.random.state(), 4, tag + "CRT state");
        words(*primary, tag + "surface");
    }
    trace.finish();
    std::cout << "Matched " << n.u32(0) << " clipped light rays and lightning bolts\n";
    return 0;
}
