#pragma once
#include "mission_step.hpp"
#include "siege.hpp"
#include "save_game.hpp"
#include "battlefield.hpp"
#include "music_playback.hpp"

namespace legion {
// Platform inputs used by InitGame and the scheduler. A poll dispatches at
// most one message, exactly like 0x41d174 and the individual input reads.
struct MissionHost : StepEvents {
    virtual std::uint32_t frame_ticks() { return ticks(); }
    virtual std::uint32_t tick_count() = 0;
    virtual std::uint32_t epoch() = 0;
    virtual Record<16> local_time() = 0;
    virtual LoadingDisplay::Point cursor() = 0;
    virtual void present(const Frame&) = 0;
    // Sleep inside the window procedure does not dispatch another message.
    virtual void window_sleep(std::uint32_t ms) { sleep(ms); }
    virtual void show_options() { throw std::runtime_error("Missing host menu at 0x43f7f0"); }
};

// A fresh single-player mission owns each table once. ObjectWorld and
// StepContext borrow it throughout startup, simulation and presentation.
class MissionRuntime final : private MissionEvents {
public:
    MissionRuntime(const std::filesystem::path& app, Campaign side, std::int16_t number,
                   CampaignState& campaign, MissionHost& host);
    MissionRuntime(const MissionRuntime&) = delete;
    MissionRuntime& operator=(const MissionRuntime&) = delete;

    void window_focus(bool gained);
    void window_activate(bool active, bool minimized);
    void clear_mission();
    void load(const SiegeSettings& config, const CampaignMusic* soundtrack = nullptr);
    void load_slot(SaveFiles&, std::int16_t slot, const SiegeSettings&, const CampaignMusic* = nullptr);
    void start();
    bool advance();
    void save(SaveFiles& files, std::int16_t slot, std::string_view title);
    bool restore(SaveFiles& files, std::int16_t slot);

    const std::filesystem::path app;
    CampaignState& campaign;
    MissionHost& host;
    SaveGame saved;
    SetupOptions options;
    GameText text;
    GameTables tables;
    MissionMap map;
    MissionSettings settings;
    TableRandom cursors;
    MusicPlayback audio;
    PreparedMission prepared{};
    std::array<Unit, 180> units{};
    std::array<Building, 800> buildings{};
    ObjectWorld world;
    MissionGraphics graphics;
    Frame back{}, primary{};
    LoadingDisplay display;
    Battlefield renderer;
    MissionStart state;
    MissionLoop loop;
    MissionStep simulation;
    VolumeRamp music;
    DrawList list;
    std::array<DrawQueue, 3> queues{};
    std::uint32_t tick_a56004{}, epoch_92ab50{};
    std::uint32_t loading{}; // 0x4b564c

private:
    SaveFiles* startup_files{}; // borrowed through the fifth read in start()
    void briefing();
    void bind_graphics();
    void release_display();
    void restore_display();
    std::uint32_t ticks() override { return host.ticks(); }
    std::uint32_t frame_ticks() override { return host.frame_ticks(); }
    void poll() override { host.poll(); }
    StepContext frame_context();
    void step(std::uint32_t mode) override;
    void before_check_keys() override;
    void open_options() override;
    void submit() override;
};
}
