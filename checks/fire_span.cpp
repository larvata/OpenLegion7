#include "battlefield.hpp"
#include "step_fixture.hpp"
#include "reference.hpp"
#include <algorithm>
#include <bit>
#include <iostream>

int verify_fire_span(const char* reference, const char* app) {
    Reference trace(reference);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& w = f->world.objects;
    auto& g = f->graphics;
    auto& q = f->queue;
    legion::Battlefield r;
    g.memory.allocate(1, false);
    const auto bank = g.memory.allocate(14 + 641, false);
    auto sprite = g.memory.bytes(bank);
    auto back = std::make_unique<legion::Frame>();
    auto primary = std::make_unique<legion::Frame>();
    f->display.primary = primary.get();
    f->display.lock_back = [&] { return back.get(); };
    f->display.present = [](const auto&) {};
    legion::Record<4> n;
    trace.read(n.bytes);
    if (!n.u32(0)) throw std::runtime_error("Empty fire span reference");
    auto words = [&](const auto& frame, const std::string& name) {
        if constexpr (std::endian::native == std::endian::little)
            trace.bytes({reinterpret_cast<const std::uint8_t*>(frame.data()), frame.size() * 2}, name);
        else for (auto v : frame) trace.check(v, 2, name);
    };
    for (unsigned i = 0; i < n.u32(0); ++i) {
        auto tag = "frame " + std::to_string(i) + " ";
        legion::Record<8> a;
        trace.read(a.bytes);
        back->fill(a.u16(6));
        legion::Record<14> header{};
        header.set32(0, 4);
        header.set16(4, 10);
        header.set16(6, 1);
        header.set16(8, 1);
        header.set16(12, a.u16(4));
        std::copy(header.bytes.begin(), header.bytes.end(), sprite.begin());
        for (unsigned k = 0; k < a.u16(4); ++k) sprite[14 + k] = std::uint8_t(a.u16(6) + k * 37);
        q.count = 0;
        q.boom(bank, 0, a.i16(0), a.i16(2));
        r.submit(f->display, q, g, f->start, w, f->options);
        words(r.span_level, tag + "levels");
        words(r.span_color, tag + "colours");
        words(*primary, tag + "surface");
    }
    trace.finish();
    std::cout << "Matched " << n.u32(0) << " packed fire runs with scratch buffers and surfaces\n";
    return 0;
}
