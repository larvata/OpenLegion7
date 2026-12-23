#include "../source/sdl3/mission_window.hpp"
#include "live_clock.hpp"
#include "compare_networks.hpp"
#include "boot_audio.hpp"
#include "voice_records.hpp"
#include "files.hpp"
#include "temp_slots.hpp"
#include <iostream>

namespace {
struct Replay final : legion_sdl::LaunchObserver {
    Reference trace;
    legion::Record<1056> menu;
    unsigned ending{}, retry{};
    std::uint16_t side{}, number{}, map{}, slot{}, graphics_count{};
    bool switching{}, alternate{}, continuous{};
    unsigned frames{};
    BootAudio audio{trace};
    bool resuming{};
    unsigned dialog_frames{}, writes{};
    std::vector<std::uint8_t> profile;

    explicit Replay(const char* reference) : trace(reference) {
        trace.read(menu.bytes);
        if (menu.u16(16) > 1 || menu.u16(18) != 1 || menu.u16(20) != 0xffff)
            throw std::runtime_error("Invalid launch menu result");
    }

    void options_frame(const legion::MissionRuntime& game) override {
        if (resuming) check_pixels(trace, game.primary, "dialog " + std::to_string(++dialog_frames));
    }
    void settings_written(const legion::MissionRuntime& game) override {
        if (!resuming) return;
        auto field = [&](std::string_view value) {
            profile.insert(profile.end(), value.begin(), value.end());
            profile.push_back(0);
        };
        legion::read_settings(game.app).write_options([&](auto key, auto value) {
            field("options");
            field(key);
            field(value);
            field("C:\\siege.ini");
        });
        ++writes;
    }
    void completed(const legion::MissionRuntime& game) override {
        audio.done = true;
        if (resuming) check_allocations(trace, game.graphics.memory, game.state.reset.field_a06fd0);
    }

    void selected(const legion::MissionRuntime& game, std::uint32_t offset) override {
        if (alternate) {
            trace.check(game.campaign.language, 4, "menu language");
            check_game_text(trace, game.text);
        }
        if (!game.campaign.networks) throw std::runtime_error("Missing startup network tables at 0x45108e");
        check_networks(trace, *game.campaign.networks, 0x3c20000);
        trace.check(game.prepared.terrain, 2, "menu terrain 0x70db34");
        trace.check(game.settings.field_4e7350, 2, "human players");
        trace.check(game.state.field_803c40, 2, "active players");
        trace.check(game.settings.field_507358, 2, "initial teams");
        trace.check(game.state.field_834f88, 2, "active teams");
        if (continuous) check_allocations(trace, game.graphics.memory, game.state.reset.field_a06fd0);
        const auto& input = game.state.input;
        legion::Record<1056> got;
        got.set32(0, game.campaign.random.state());
        got.set32(4, offset);
        got.set32(8, game.display.field_8564ec);
        got.set32(12, game.display.field_7533c8);
        got.set16(16, game.options.side);
        got.set16(18, game.options.number);
        got.set16(20, game.simulation.field_835034);
        got.set16(22, game.simulation.field_4b95e8);
        got.set16(24, input.raw_x);
        got.set16(26, input.raw_y);
        got.set16(28, input.raw_left);
        got.set16(30, input.raw_right);
        std::copy_n(game.state.palette_9d5af0.bytes.begin(), 1024, got.bytes.begin() + 32);
        for (unsigned i = 0; i < menu.bytes.size(); ++i)
            if (got.bytes[i] != menu.bytes[i])
                throw std::runtime_error("menu handoff byte " + std::to_string(i) + " expected " +
                                         std::to_string(menu.bytes[i]) + " got " + std::to_string(got.bytes[i]));
    }

    void submitted(const legion::MissionRuntime& game, unsigned run, unsigned frame) override {
        const auto tag = "run " + std::to_string(run) + " frame " + std::to_string(frame) + " ";
        auto dword = [&](std::uint32_t v, const char* name) { trace.check(v, 4, tag + name); };
        auto word = [&](std::uint16_t v, const char* name) { trace.check(v, 2, tag + name); };
        const auto& s = game.state;
        const auto& sim = game.simulation;
        if ((continuous && !frames) || (switching && run == 1 && frame == 21))
            check_allocations(trace, game.graphics.memory, s.reset.field_a06fd0);
        ++frames;
        if (alternate) dword(game.options.language, "mission language");
        dword(run, "run");
        dword(frame, "iteration");
        dword(game.world.field_6df3b0, "clock");
        dword(s.field_8351d0, "updates");
        dword(game.campaign.random.state(), "CRT");
        dword(game.cursors.main.state(), "main");
        dword(game.cursors.effects.state(), "effects");
        dword(sim.checksum.crc, "checksum");
        dword(sim.checksum.count, "checksum length");
        dword(s.field_9e2d84, "outcome");
        dword(sim.field_4b56f8, "notice timer");
        word(game.loop.running, "running");
        word(sim.globals.mission_8574f8, "mission");
        word(sim.field_4b95e4, "quit");
        word(sim.field_4b95e8, "retry");
        word(s.field_7168ce, "camera x");
        word(s.field_71693e, "camera y");
        word(s.field_6e5b38, "units");
        word(s.field_83a402, "buildings");
        word(s.field_804310, "objects");
        if (frame <= 120 || !(frame & 15) || game.loop.running != 1) {
            trace.bytes(s.palette_9d5af0.bytes, tag + "allegiance");
            trace.rows(s.rows_5bbd40, tag + "team");
            trace.rows(game.units, tag + "unit");
            if (switching || continuous) {
                check_buildings(trace, game, tag);
                trace.rows(game.world.slots, tag + "effect");
            }
            check_pixels(trace, game.primary, tag);
        }
        if (mission_audio) {
            if (!game.audio.active()) throw std::runtime_error("No audio at 0x41cf32");
            check_audio_frame(trace, game.audio, tag);
            check_voices(trace, game.audio, tag);
        }
        if (run == 1 && !game.loop.running) ending = frame;
        if (run == 2) {
            retry = frame;
            side = game.options.side;
            number = game.options.number;
            map = s.profile.map_6cdf10;
            slot = sim.field_835034;
            graphics_count = std::uint16_t(game.graphics.memory.blocks.size());
        }
    }
};

int retry_campaign(const char* reference, const char* app, bool alternate) {
    Replay replay(reference);
    replay.alternate = alternate;
    const auto side = replay.menu.u16(16);
    const auto route = alternate ? (side ? "loss-jive-bad" : "loss-jive-good")
                                 : (side ? "loss-bad" : "loss-good");
    legion_sdl::run_mission(app, legion::Campaign::good, 1, true, -1, route, &replay);
    replay.trace.finish();
    if (!replay.ending || replay.retry != 120) throw std::runtime_error("Incomplete defeat and retry");
    std::cout << "Matched " << (side ? "B1" : "G1") << " through loss at " << replay.ending
              << " iterations and " << replay.retry << " after retry\n";
    return 0;
}

}

static int boot_campaign(const char* reference, const char* app, bool sound) {
    Replay replay(reference);
    auto& audio = replay.audio;
    if (sound) replay.mission_audio = &audio;
    replay.continuous = true;
    const auto side = replay.menu.u16(16);
    legion_sdl::run_mission(app, legion::Campaign::good, 1, true, -1, side ? "bad" : "good", &replay);
    replay.trace.finish();
    if (replay.frames != 120 || replay.ending || replay.retry) throw std::runtime_error("Incomplete launch");
    if (sound) {
        if (audio.timer != audio.intervals) throw std::runtime_error("Incomplete mission playback");
        std::cout << "Matched " << audio.timer << " timers and " << audio.bytes << " SDL PCM bytes\n";
    }
    std::cout << "Matched startup, " << (side ? "B1" : "G1") << " allocations and "
              << replay.frames << " frames in one guest\n";
    return 0;
}

int verify_boot_loop(const char* reference, const char* app) {
    return boot_campaign(reference, app, false);
}

int verify_boot_audio(const char* reference, const char* app) {
    return boot_campaign(reference, app, true);
}

int verify_launch_loop(const char* reference, const char* app) {
    return retry_campaign(reference, app, false);
}

int verify_jive_loop(const char* reference, const char* app) {
    return retry_campaign(reference, app, true);
}

int verify_switch_slot(const char* reference, const char* app) {
    Replay replay(reference);
    replay.switching = true;
    legion_sdl::run_mission(app, legion::Campaign::good, 1, true, -1, "reload", &replay);
    if (replay.ending != 21 || replay.retry != 120) throw std::runtime_error("Incomplete mission load");
    replay.trace.check(5, 4, "original slot reads");
    replay.trace.check(5, 4, "original temporary deletions");
    replay.trace.check(0, 2, "bank count after release");
    replay.trace.check(3, 2, "bank count before panels");
    for (int i = 0; i < 3; ++i) replay.trace.check(replay.graphics_count, 2, "allocated graphics");
    replay.trace.check(replay.side, 2, "restored side");
    replay.trace.check(replay.map, 2, "restored map");
    replay.trace.check(replay.slot, 2, "cleared slot");
    replay.trace.finish();
    std::cout << "Matched G1 through options and " << replay.retry << " frames after loading "
              << (replay.side ? "B" : "G") << replay.number << " on map " << replay.map << '\n';
    return 0;
}

int verify_resume_loop(const char* reference, const char* app) {
    namespace fs = std::filesystem;
    Replay replay(reference);
    replay.continuous = replay.resuming = true;
    // Keep the write operations local even for direct --verify-diff calls.
    TemporarySlots::Location sandbox;
    const auto& root = sandbox.root;
    const auto original = fs::absolute(app);
    for (auto name : {"anim", "gfx", "sfx"})
        fs::create_directory_symlink(legion::find_file(original, name), root / name);
    fs::create_symlink(legion::find_file(original, "legion.exe"), root / "LEGION.EXE");
    fs::copy_file(legion::find_file(original, "siege.ini"), root / "sIeGe.InI");
    const auto data = root / "DaTa";
    for (const auto& file : fs::directory_iterator(legion::find_file(original, "data"))) {
        if (!file.is_regular_file()) continue;
        auto stem = file.path().stem().string();
        for (auto& c : stem) if (c >= 'A' && c <= 'Z') c += 32;
        if (stem.starts_with("save")) continue;
        fs::copy_file(file.path(), data / file.path().filename());
    }
    const auto enabled = legion::read_settings(root).audio.use_sound == 1;
    if (enabled) replay.mission_audio = &replay.audio;
    const bool second = replay.menu.u16(16) != 0;
    legion_sdl::run_mission(root, legion::Campaign::good, 1, true, -1, second ? "resume-bad" : "resume", &replay);
    auto& trace = replay.trace;
    trace.check(17, 4, "options input count");
    trace.check(1, 4, "temporary file deletion");
    trace.check(replay.dialog_frames, 4, "menu surfaces");
    trace.check(replay.audio.timer, 4, "timers");
    trace.check(replay.audio.changes, 4, "device changes");
    trace.check(unsigned(replay.profile.size()), 4, "profile bytes");
    trace.bytes(replay.profile, "settings");
    auto path = legion::find_file(data, "save3.sav");
    const auto length = fs::file_size(path);
    if (length <= 20 || length > legion::SaveGame::max_size || legion::lookup_file(data, "save.tmp"))
        throw std::runtime_error("Invalid slot after options");
    std::vector<std::uint8_t> contents(length);
    if (!std::ifstream(path, std::ios::binary).read(reinterpret_cast<char*>(contents.data()), length))
        throw std::runtime_error("Truncated saved slot");
    trace.check(unsigned(length), 4, "slot length");
    trace.bytes(contents, "slot");
    trace.finish();
    if (replay.frames != 120 || replay.ending || replay.retry || replay.writes != 2 ||
        replay.audio.changes != 2 * unsigned(enabled))
        throw std::runtime_error("Incomplete game after options");
    std::cout << "Matched " << replay.dialog_frames << " dialog surfaces, " << length
              << " slot bytes, " << replay.writes << " settings writes, " << replay.audio.timer
              << " timers, " << replay.audio.changes << " device changes and " << replay.audio.bytes << " SDL PCM bytes\n";
    return 0;
}
