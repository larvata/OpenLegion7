#pragma once
#include "step_world.hpp"
#include <stdexcept>

namespace check {
// Small, deterministic world for invoking one original simulation callback.
// Use the executable's initial rules. The short probes do not load Stuff.dat.
struct StepFixture {
    struct Events final : legion::StepEvents {
        std::uint32_t ticks() override { throw std::logic_error("Unexpected callback tick"); }
        void poll() override { throw std::logic_error("Unexpected callback poll"); }
        void sleep(std::uint32_t) override { throw std::logic_error("Unexpected callback sleep"); }
    };
    World world;
    legion::MissionStart start{};
    legion::MissionGraphics graphics{};
    legion::GameText text;
    legion::MissionLoop loop{};
    legion::LoadingDisplay display;
    legion::MissionStep step{};
    Events events;
    legion::SetupOptions options{};
    legion::DrawQueue queue;
    legion::MissionSettings settings{};
    legion::DrawList list;
    legion::VolumeRamp music{};
    legion::StepContext context{start, world.objects, world.cursors, loop, display, step, graphics.sound_list,
                                events, options, text, graphics.screen, queue, graphics.tiles, graphics.palette,
                                settings, list, graphics.sample_handles, graphics.panels, music};

    explicit StepFixture(const char* app) : world(app), text(legion::load_game_text(app, 0)) {
        world.objects.calls = &loop;
    }
};
}
