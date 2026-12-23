#include "reference.hpp"
#include "step_fixture.hpp"
#include "unit_update.hpp"
#include <iostream>

int verify_site_search(const char* reference, const char* app) {
    Reference trace(reference);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("No building search cases");
    auto f = std::make_unique<check::StepFixture>(app);
    auto& s = f->start;
    auto& rows = s.team_rows;
    s.field_5bcd74 = 2;
    s.field_773440[2] = s.field_77b470[2] = 120;
    s.field_77b460[2] = s.field_77b480[2] = 126;
    s.field_878200 = 10;
    rows.field_7fbe30[2] = 471;
    s.grid_8464f0.fill(2);
    unsigned accepted = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        legion::Record<10> a;
        trace.read(a.bytes);
        s.grid_8352f0.fill(std::uint8_t(a.u16(2)));
        f->graphics.screen.field_8392f0.fill(a.u16(4));
        for (int j = 0; j < 6; ++j) f->step.editor.macro_height.set16(2*j, a.u16(6));
        auto marks = std::span(s.footprint_8031a0).subspan(162, 81);
        std::fill(marks.begin(), marks.end(), 0x55);
        s.site_y_4e0928[2] = s.site_best_y_4e09d0[2] = a.u16(0);
        s.site_phase_4e08a8[2] = a.u16(8);
        rows.field_859720[2] = 1;
        rows.field_8030f0[2] = rows.field_803100[2] = 0xffff;
        s.field_803c10[2] = s.field_803c20[2] = rows.field_7f7df0[2] = 0;
        rows.field_70db50[2] = 1;
        s.site_best_x_4e0908[2] = 122;
        s.site_w_4e0918[2] = 6;
        s.site_h_4e08c8[2] = 4;
        s.site_x_4e09e0[2] = 49;
        s.site_x_end_4e08b8[2] = 86;
        s.site_y_end_4e09b0[2] = 144;
        s.site_x0_4e08d8[2] = 90;
        s.site_cand_x_4e09c0[2] = s.site_cand_y_4e09f0[2] = 0;
        const auto label = "site " + std::to_string(i);
        trace.check(std::uint16_t(legion::find_site(f->context, 2, 58, 106, 6, 4)), 4, label + " result");
        int k = 0;
        for (auto v : {s.site_phase_4e08a8[2], s.site_best_x_4e0908[2], s.site_y_4e0928[2],
                       s.site_cand_x_4e09c0[2], s.site_best_y_4e09d0[2], s.site_x_4e09e0[2],
                       s.site_cand_y_4e09f0[2], rows.field_8030f0[2], rows.field_803100[2],
                       s.field_803c10[2], s.field_803c20[2], rows.field_859720[2], rows.field_7f7df0[2]})
            trace.check(v, 2, label + " word " + std::to_string(k++));
        trace.check(rows.field_70db50[2], 1, label + " flag");
        trace.bytes(marks, label + " footprint");
        if (rows.field_8030f0[2] != 0xffff) ++accepted;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " building site searches, " << accepted << " accepted\n";
    return 0;
}
