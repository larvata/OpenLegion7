#include "ai.hpp"
#include "reference.hpp"
#include <iostream>
#include <memory>

int verify_ai(const char* reference, const char* app) {
    Reference trace(reference);
    legion::GameTables tables(app, legion::GameTables::Rules::defer);
    auto buildings = std::make_unique<std::array<legion::Building, 800>>();
    auto& last = (*buildings)[798];
    last.set32(0, 1);
    last.set32(24, 18);
    last.set32(28, 52);
    unsigned scripts = 0, total = 0;
    for (;;) {
        legion::Record<4> header;
        trace.read(header.bytes);
        if (header.i32(0) == -1) break;
        ++scripts;
        auto s = std::make_unique<legion::MissionStart>();
        s->field_803c40 = 1;
        s->field_668ccc = 3;
        s->field_83a402 = 798;
        s->field_8349f0 = 77;
        s->profile.map_6cdf10 = header.u16(2);
        legion::SetupOptions options{};
        options.side = header.u16(0);
        const auto name = (options.side ? "B" : "G") + std::to_string(header.u16(2)) + " ";
        auto state = [&] {
            for (auto balance : s->team_rows.field_834a00) trace.check(balance, 4, name + "cash");
            trace.check(s->field_4adb30, 2, name + "building flag");
            trace.check(s->field_8349f0, 2, name + "unit list size");
        };
        const auto count = legion::read_campaign_ai(app, tables, *s, *buildings, options,
            [&](legion::Placement p) {
                const auto tag = name + std::to_string(++total) + " ";
                trace.check(p.caller + 5, 4, tag + "return address");
                trace.check(p.type, 2, tag + "type");
                trace.check(p.team, 2, tag + "team");
                trace.check(p.x, 2, tag + "x");
                trace.check(p.y, 2, tag + "y");
                state();
            });
        trace.check(count, 4, name + "building count");
        state();
    }
    trace.finish();
    if (!scripts || !total) throw std::runtime_error("Empty AI reference");
    std::cout << scripts << " AI scripts, " << total << " creation calls matched\n";
    return 0;
}
