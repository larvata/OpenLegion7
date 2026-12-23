#pragma once
#include "mission.hpp"
#include <string_view>

namespace legion { class MissionRuntime; }

namespace legion_sdl {
struct AudioObserver;
// Read-only observations for the SDL launch differential. The ordinary
// application runs without an observer.
struct LaunchObserver {
    AudioObserver* mission_audio{};
    virtual void selected(const legion::MissionRuntime& game, std::uint32_t music_offset) = 0;
    virtual void submitted(const legion::MissionRuntime& game, unsigned run, unsigned frame) = 0;
    virtual void options_frame(const legion::MissionRuntime&) {}
    virtual void settings_written(const legion::MissionRuntime&) {}
    virtual void completed(const legion::MissionRuntime&) {}
    virtual ~LaunchObserver() = default;
};

int run_mission(const std::filesystem::path& app, legion::Campaign side, std::int16_t number,
                bool smoke, std::int16_t slot = -1, std::string_view route = {},
                LaunchObserver* observer = nullptr);
}
