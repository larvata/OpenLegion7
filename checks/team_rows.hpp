#pragma once
#include "objects.hpp"
#include "reference.hpp"

inline void compare_team_rows(Reference& trace, const legion::MissionStart& s, const legion::TableCursor& main) {
    const auto& r = s.team_rows;
    trace.rows(r.names, "team names");
    auto check = [&](const auto& row, const char* label) {
        for (auto value : row) trace.check(value, sizeof(value), label);
    };
    check(r.field_70db60, "0x70db60");
    check(r.field_6dd2a0, "0x6dd2a0");
    check(r.field_719f90, "0x719f90");
    check(r.field_6dd180, "0x6dd180");
    check(r.field_8046d0, "0x8046d0");
    check(r.field_66d8f0, "0x66d8f0");
    check(r.field_7534c0, "0x7534c0");
    check(r.field_66d3b0, "0x66d3b0");
    check(r.field_7fbe30, "0x7fbe30");
    check(r.field_7f7df0, "0x7f7df0");
    check(r.field_716d70, "0x716d70");
    check(r.field_716640, "0x716640");
    check(r.field_716660, "0x716660");
    check(r.field_70d860, "0x70d860");
    check(r.field_804320, "0x804320");
    check(r.field_834fa0, "0x834fa0");
    check(r.field_7533d0, "0x7533d0");
    check(r.field_804700, "0x804700");
    check(r.field_85e7d0, "0x85e7d0");
    check(r.field_71b330, "0x71b330");
    check(r.field_803180, "0x803180");
    check(r.field_70db20, "0x70db20");
    check(r.field_716d50, "0x716d50");
    check(r.field_672d60, "0x672d60");
    check(r.field_77b490, "0x77b490");
    check(r.field_6df3c0, "0x6df3c0");
    check(r.field_6df140, "0x6df140");
    check(r.field_8030f0, "0x8030f0");
    check(r.field_803100, "0x803100");
    check(r.field_859720, "0x859720");
    check(r.field_835260, "0x835260");
    check(r.field_7f7e00, "0x7f7e00");
    check(r.field_834a00, "0x834a00");
    check(r.field_7533e0, "0x7533e0");
    check(r.field_7ffe60, "0x7ffe60");
    check(r.field_70db50, "0x70db50");
    check(r.field_753440, "0x753440");
    check(r.field_83a410, "0x83a410");
    check(r.field_6724b0, "0x6724b0");
    check(r.field_834a80, "0x834a80");
    check(r.field_6683f0, "0x6683f0");
    check(r.field_754fb0, "0x754fb0");
    check(r.field_852b20, "0x852b20");
    check(r.field_6df160, "0x6df160");
    check(r.field_67fde0, "0x67fde0");
    check(r.field_66cdd0, "0x66cdd0");
    check(r.field_6cc880, "0x6cc880");
    check(r.field_66cd30, "0x66cd30");
    check(r.field_6dd280, "0x6dd280");
    check(r.field_6dd2c0, "0x6dd2c0");
    check(r.field_7ffec0, "0x7ffec0");
    check(r.field_7ffeb0, "0x7ffeb0");
    check(r.field_66cd90, "0x66cd90");
    check(r.field_668cd0, "0x668cd0");
    check(r.field_7733c0, "0x7733c0");
    check(r.field_7733e0, "0x7733e0");
    check(r.field_67fe00, "0x67fe00");
    check(r.field_6dd240, "0x6dd240");
    check(r.field_853050, "0x853050");
    check(r.field_6df3e0, "0x6df3e0");
    trace.rows(r.field_75baa0, "0x75baa0");
    for (auto value : {r.field_66ccf2, r.field_6df700, r.field_6df702, r.field_66cda4,
                       r.field_66cda6, r.field_835150, r.field_66ccf4, r.field_6dd208,
                       s.field_7168ce, s.field_71693e, s.field_859528, s.field_85952a,
                       s.field_75ba10, s.field_668ccc})
        trace.check(value, 2, "team setup word");
    trace.check(s.field_6ccad8, 4, "0x6ccad8 after scaling");
    trace.check(main.state(), 4, "team cursor");
}
