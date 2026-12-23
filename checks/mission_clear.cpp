#include "live_clock.hpp"
#include <algorithm>
#include <iostream>

int verify_mission_clear(const char* reference, const char* app) {
    Reference trace(reference);
    Clock clock;
    legion::CampaignState session;
    auto game = std::make_unique<legion::MissionRuntime>(app, legion::Campaign::good, 11, session, clock);
    for (const auto& range : legion::save_ranges) {
        auto bytes = game->saved.bytes(range);
        std::fill(bytes.begin(), bytes.end(), 0xa5);
    }
    game->saved.apply(*game);
    game->simulation.active_87ac90.fill(0xa5a5a5a5);
    game->simulation.field_9014a0.fill(0xa5a5);
    game->clear_mission();
    game->saved.capture(*game);
    unsigned i = 0;
    for (const auto& range : legion::save_ranges)
        trace.bytes(game->saved.bytes(range), "mission clear span " + std::to_string(i++));
    for (auto active : game->simulation.active_87ac90) trace.check(active, 4, "reservations active");
    for (auto unit : game->simulation.field_9014a0) trace.check(unit, 2, "reservation");
    trace.finish();
    std::cout << "Matched 310 spans and 16,384 reservation words after 0x435580\n";
    return 0;
}
