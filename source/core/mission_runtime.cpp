#include "mission_runtime.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
namespace {
template<std::size_t N>
void enter(MissionLoop& loop, const char (&name)[N]) {
    loop.enter({reinterpret_cast<const std::uint8_t*>(name), N});
}
}

MissionRuntime::MissionRuntime(const std::filesystem::path& path, Campaign side, std::int16_t number,
                               CampaignState& session, MissionHost& platform)
    : app(path), campaign(session), host(platform), saved(app),
      options{std::uint16_t(side), number, 0, 0, 0, 0, 0, session.language},
      text(load_game_text(app, session.language)), tables(app, GameTables::Rules::defer),
      map{}, settings{7, 1, 3, 2, 1},
      cursors(tables.random_table), world{tables, map.layers, prepared, campaign.random, audio, buildings, units} {
    display.renderer = &renderer;
    display.back = &back;
    display.primary = &primary;
    display.lock_back = [this] { return &back; };
    display.cursor_position = [this] { return host.cursor(); };
    display.present = [this](const Frame& pixels) { host.present(pixels); };
    world.calls = &loop;
    world.renderer = &renderer;
    // Defaults from the image and the fresh campaign caller at 0x4515e9.
    prepared.terrain = 1; // 0x450fa7, before 0x402e2d selects a mission terrain
    // 0x45128c calls 0x40b8d0 regardless of sound. The two initial
    // teams affect the deal and shield level before SetupMission
    // replaces 0x834f88 with the map's team count at 0x403d56.
    state.field_803c40 = settings.field_4e7350;
    state.field_834f88 = settings.field_507358;
    state.field_4aee00 = 1;
    state.field_507478 = 1;
    simulation.field_4af900 = 999;
    simulation.field_4d858c = 15;
    simulation.field_4c1dd4 = simulation.field_4c1dd8 = -1;
    simulation.frame_4ad440 = -1;
    simulation.field_835034 = 0xffff;
    simulation.field_4b95e8 = 0x141;
    simulation.active_4aea54 = 1;
    simulation.globals.mission_8574f8 = number;
    simulation.alerts.field_71a08c = 1;
    simulation.alerts.text_909500 = 0x85ef60 + 236 * 80;
    simulation.music_507368 = 64;
    simulation.fonts = FontTables::load(app);
}

void MissionRuntime::bind_graphics() {
    const auto& p = graphics.panels;
    auto& s = simulation;
    s.app = &app;
    s.graphics_memory = &graphics.memory;
    s.editor.field_6d3914.set32(0, graphics.memory.mission_address(p.fire2, "Unknown fire2 address at 0x4118fb"));
    s.field_66cd60 = prepared.variant;
    s.palette_66cd44 = graphics.memory.bytes(graphics.palette.palette_block);
    s.bank_83a340 = p.id;
    s.bank_834f8c = p.sides;
    s.bank_853024 = p.capital;
    s.bank_763370 = p.fog;
    s.bank_66cdc0 = p.boom;
    s.bank_719fa0 = p.panel;
    s.bank_803438 = p.icons;
    s.bank_6ce120 = p.icons_b;
    s.bank_6dd204 = p.icons_t;
    s.bank_7733a0 = p.bars;
    s.bank_6724a4 = p.cards;
    s.bank_6ccad0 = p.card_faces;
    s.bank_6683e0 = p.small_font;
    s.banks_9d5a54 = {std::uint32_t(p.rank_f), std::uint32_t(p.rank_e), std::uint32_t(p.rank_d),
                       std::uint32_t(p.rank_c), std::uint32_t(p.rank_b), std::uint32_t(p.rank_a)};
    s.bank_66cdb8 = p.info_font;
    s.bank_66d904 = p.alternate_font;
    s.bank_804064 = p.troopsh;
    s.bank_8046e0 = p.mechshad;
    s.bank_66d900 = p.gmtank;
    s.bank_762f58 = p.gltank;
    s.bank_66cdb4 = p.jcltop;
    s.bank_75ed44 = p.lbtank;
    s.bank_66cda8 = p.lttank;
    s.bank_7f7e20 = p.pow;
    s.bank_83a4c0 = p.select;
    s.bank_77b450 = p.pointer2;
    s.bank_7ffed4 = p.move;
    s.bank_8532d0 = p.attack;
    s.bank_671a10 = p.stop;
    s.bank_66cdc4 = p.deploy;
    s.bank_716670 = p.bless;
    s.bank_66cd10 = p.large_font;
    s.bank_7166a8 = p.radar;
    world.bank_variables = {{0x71b320, p.powa}, {0x78fdd0, p.powb}, {0x79fde0, p.powc},
                            {0x7166b8, p.blood}, {0x7fbe40, p.splash}, {0x6683c4, p.tankfire},
                            {0x6df134, p.mmmiss}, {0x804060, p.explc},
                            {0x858510, p.rocket}, {0x67fdc0, 0}};
}

namespace {
void clear_reservations(MissionStep& step) {
    step.active_87ac90.fill(0); // 0x446450
    step.field_9014a0.fill(0xffff);
}
}

void MissionRuntime::clear_mission() {
    clear_reservations(simulation);
    // 0x435580 clears the same ranges as SaveGame entries 10..185
    // except 0x672d80. Preserve the other spans, including the deck,
    // name rows, AI pool and opaque bytes without C++ views.
    saved.capture(*this);
    static_assert(save_ranges[10].address == 0x773450 && save_ranges[185].address == 0x7534c0);
    for (unsigned i = 10; i <= 185; ++i) {
        const auto range = save_ranges[i];
        if (range.address == 0x672d80) continue;
        auto span = saved.bytes(range);
        std::fill(span.begin(), span.end(), 0);
    }
    saved.apply(*this);
}

void MissionRuntime::load_slot(SaveFiles& files, std::int16_t slot, const SiegeSettings& config,
                               const CampaignMusic* soundtrack) {
    startup_files = &files;
    simulation.field_835034 = std::uint16_t(slot);
    load(config, soundtrack);
}

void MissionRuntime::load(const SiegeSettings& config, const CampaignMusic* soundtrack) {
    loading = 1;
    simulation.field_4b95e8 = 321; // 0x451637 on every retry
    settings.field_5474a0 = config.detail;
    settings.field_5474a4 = config.resolution;
    settings.field_50748c = config.depth;
    simulation.music_507368 = std::int16_t(config.audio.music);
    simulation.sound_4c4620 = config.audio.use_sound;
    state.field_507478 = config.speed;
    // 0x40f2d0. Only the first byte in each of the four lines is cleared.
    state.reset.progress_90a278 = simulation.field_4d8580 = loop.pause = loop.field_4af818 = 0;
    simulation.alerts.read_9d5a44 = simulation.alerts.write_92ab58 = 0;
    for (unsigned i = 0; i < 4; ++i) simulation.alerts.ring_90a5c0.bytes[i * 256] = 0;
    simulation.alerts.text_909500 = 0x85ef60 + 236 * 80;
    enter(loop, "InitGame().");
    if (state.field_803c40 == 1 && options.mode == 0) clear_mission();
    clear_reservations(simulation); // 0x40f399 repeats the call
    state.field_90a280 = 1;
    state.reset.field_a06fd0 = 0;
    auto& palette = graphics.palette;
    palette.log_index = loop.history_index;
    for (unsigned i = 0; i < loop.history.size(); ++i) palette.log[i].bytes = loop.history[i];
    palette.append_log("DDSetMode(640,480,16).");
    palette.append_log("CLSOSB().[loading screen]");
    back.fill(0);
    palette.append_log("DubBuff().[loading screen]");
    display.flip();
    std::function<void()> reload;
    if (simulation.field_835034 != 0xffff) {
        if (!startup_files) throw std::runtime_error("Missing file source at 0x40f4b2");
        reload = [this] {
            if (!restore(*startup_files, std::int16_t(simulation.field_835034)))
                throw std::runtime_error("Cannot load selected save at 0x433a60");
        };
        reload(); // 0x40f4b2, before choosing the mission file
    }
    palette.append_log("LoadMission()");
    map = load_mission_map(app, Campaign(options.side), options.number, options.language);
    options.number = map.mission_number;
    simulation.globals.mission_8574f8 = std::uint16_t(options.number);
    settings.difficulty = map.difficulty;
    prepare_mission(map, campaign, prepared);
    briefing();

    // 0x40f504, after the briefing. Preserve the RNG and the prepared
    // map through the visible load and the return from SetupMission.
    const auto sleep = [this](unsigned ms) { host.sleep(ms); };
    // 0x407f41 clears 0x4aebe0 at startup. 0x407ec0(1) leaves
    // 0xa06fd0 zero, so the panel banks also use GlobalAlloc.
    world.start_after_briefing(app, state, cursors, 0, settings, &display);
    world.clear_mission_records(state, &display);
    auto& count = state.reset.progress_90a278;
    graphics.load_visible(app, host.local_time(), state.reset.field_a06fd0, map.terrain,
                          options.number, config.resolution, options.side, 0, 1, display, count, reload); // 0x40ff65
    if (soundtrack && config.audio.use_sound == 1) {
        audio.load_mission_audio(app, *soundtrack, map, &graphics, {&display, count});
        graphics.finish_palette({&display, count});
        simulation.sound_4d85a0 = 1;
        simulation.alerts.sample_85964c = graphics.sample_handles[47];
        simulation.alerts.field_71a08c = graphics.sound_list.channels[47];
    } else {
        graphics.finish_without_sound(app, state.field_803c40, {&display, count});
    }
    graphics.enter_screen(config.depth, config.resolution, display, sleep);
    const auto tick = host.tick_count();
    world.set_mission_variables(state, graphics, cursors, settings, options.mode, tick, host.epoch());
    world.shuffle_deck(cursors.main);
    world.deal_cards(state, options.side, options.number, map.terrain, options.mode);
    world.set_team_defaults(state, settings.difficulty, options.side, options.mode);
    world.initialize_teams(state, text, cursors.main, map.difficulty, 1, options.side, options.mode);
    tables.load_rules(app);
    state.initialize_commands(graphics);
    const auto& screen = graphics.screen;
    world.setup_profile(app, state, cursors.main, options, {screen.field_80315c, screen.field_7166a4, 0, 0});
    state.field_6cc850 = graphics.tiles.mode;
    world.place_starting_objects(app, state, options, text);
    state.grid_8352f0 = map.layers.l;
    world.initialize_radar(state, graphics, settings, reload); // 0x416941
    auto context = frame_context();
    state.initialize_input(options.mode, graphics, display, sleep, [this] { host.poll(); }, &context);
    world.finish_initialization(state, graphics, host.local_time(), reload); // 0x416ce9
    loop.history_index = palette.log_index;
    for (unsigned i = 0; i < loop.history.size(); ++i) loop.history[i] = palette.log[i].bytes;
    bind_graphics();
}

void MissionRuntime::start() {
    loading = 0; // 0x451650
    // 0x41cd90..0x41d0a7, one local player.
    enter(loop, "MainGameLoop().");
    simulation.field_9d5ae0 = simulation.field_4d8580 = 0;
    simulation.field_90a274 = simulation.field_92ab54 = 0;
    simulation.alerts.field_773400 = simulation.alerts.field_7ffee0 = 0;
    simulation.field_90aaf0 = simulation.field_9dbbf0 = simulation.field_90a270 = 0;
    simulation.field_92ab20 = 0;
    loop.field_4af818 = 0;
    simulation.alerts.field_719fb0.fill(0);
    simulation.alerts.field_859560.fill(0);
    display.field_8564ec = 0;
    state.field_83a3f2 = 1;
    display.field_7533c8 = 0;
    mark_frame(state);
    for (int i = 0; i < 2; ++i) {
        host.sleep(16);
        display.update_cursor();
    }
    state.field_9e2d84 = simulation.field_994978 = simulation.field_753414 = simulation.field_4af7a4 = 0;
    world.field_6df3b0 = simulation.field_9de400 = 0;
    if (simulation.field_835034 != 0xffff) {
        constexpr char name[] = "LoadGame(LoadAGameNow).";
        loop.record({reinterpret_cast<const std::uint8_t*>(name), sizeof name});
        if (!startup_files || !restore(*startup_files, std::int16_t(simulation.field_835034)))
            throw std::runtime_error("Cannot reload selected save at 0x41cf21");
        simulation.field_835034 = 0xffff;
        startup_files = nullptr;
    }
    if (simulation.sound_4d85a0 == 1) audio.start_mission(app);
    simulation.alerts.field_8464ec = simulation.alerts.field_7733f8 = 0;
    loop.players = std::int16_t(state.field_803c40);
    loop.running = state.field_6e5a60 = 1;
    if (loop.players > 1) throw std::runtime_error("Unported synchronization at 0x41cfe3");
    loop.baseline = host.ticks();
    tick_a56004 = host.tick_count();
    epoch_92ab50 = host.epoch();
    display.field_8564ec = 1;
    loop.initialize_frames();
    // 0x492b90..0x492b9a clears all three counts. The renderer reads
    // these same fields through the queues, including on the first
    // submission after a retry. Preserve command storage and status.
    for (auto& queue : queues) queue.count = 0;
    loop.surface = display.primary != nullptr;
    constexpr char label[] = "Simons Blitlist...";
    std::copy_n(label, sizeof label, loop.text.begin());
}

// 0x4940d0 and 0x495e20. The game releases the locked surface, primary,
// device and drawing descriptor. The storage for their pixels stays owned
// by the host. Poll batches repeat until focus or activation restores it.
void MissionRuntime::release_display() {
    display.locked = false;
    display.primary = nullptr;
    loop.surface = 0;
    display.renderer = nullptr;
    state.input.field_507364 = 1;
}

// 0x493d20, 0x495d70 and 0x4975f0, successful RGB565 device. The three
// command counts are cleared even if the queues are still marked ready.
// Their positions, status, command bytes and particle state survive.
void MissionRuntime::restore_display() {
    for (unsigned i = 0; i < queues.size(); ++i)
        loop.frames[i].count = queues[i].count = 0;
    loop.surface = 1;
    display.primary = &primary;
    renderer.height = 480;
    renderer.cursor_bank = 0;
    display.renderer = &renderer;
    simulation.inactive_4aea50 = state.input.field_507364 = 0;
    display.inhibit_9e2570 = 1;
}

// 0x4053b2 and 0x405470 once the application has installed its display
// (0x4d85ac == 1 and 0x4d85a8 != 0).
void MissionRuntime::window_focus(bool gained) {
    if (gained) {
        simulation.active_4aea54 = 1;
        simulation.inactive_4aea50 = 0;
        if (state.input.field_507364 == 1) restore_display();
    } else if (!state.input.field_507364) {
        release_display();
    }
}

// 0x40550d..0x405654. The iconic path yields even on a repeated message.
void MissionRuntime::window_activate(bool active, bool minimized) {
    simulation.active_4aea54 = active;
    if (minimized) {
        if (state.input.field_5474a8 != 1 && simulation.inactive_4aea50 != 1) {
            release_display();
            simulation.inactive_4aea50 = 1;
            if (state.field_6e5a60) {
                for (int i = 0; i < 100 && !display.inhibit_9e2570; ++i)
                    host.window_sleep(20);
            }
        }
        host.window_sleep(0);
    } else if (state.input.field_5474a8 != 1 && simulation.inactive_4aea50) {
        restore_display();
    }
}

void MissionRuntime::save(SaveFiles& files, std::int16_t slot, std::string_view title) {
    saved.capture(*this);
    saved.store(files, slot, title);
}

bool MissionRuntime::restore(SaveFiles& files, std::int16_t slot) {
    return saved.restore(files, slot, *this);
}

bool MissionRuntime::advance() {
    auto& p = graphics.panels;
    const bool running = advance_mission(loop, *this, graphics.memory.bytes(p.fog), p.fog_image);
    state.input.keys_71b3e0[1] = loop.options_request;
    state.field_6e5a60 = loop.running;
    return running;
}

StepContext MissionRuntime::frame_context() {
    simulation.display_queues = queues;
    return {state, world, cursors, loop, display, simulation, graphics.sound_list, host, options,
            text, graphics.screen, queues.at(loop.current), graphics.tiles, graphics.palette, settings, list,
            graphics.sample_handles, graphics.panels, audio.active() ? audio.music_level() : music};
}

void MissionRuntime::step(std::uint32_t mode) {
    auto context = frame_context();
    auto& queue = context.queue;
    queue.count = 0;
    run_step(context, mode);
    loop.frames[loop.current].count = queue.count;
    loop.running = state.field_6e5a60;
}

void MissionRuntime::before_check_keys() {
    loop.options_request = state.input.keys_71b3e0[1];
    loop.field_716632 = state.input.field_716632;
}

void MissionRuntime::open_options() {
    state.input.keys_71b3e0[1] = 0;
    host.show_options();
    loop.options_request = state.input.keys_71b3e0[1];
    loop.running = state.field_6e5a60;
}

void MissionRuntime::submit() {
    auto& queue = queues[loop.display];
    renderer.submit(display, queue, graphics, state, world, options);
    queue.count = 0;
}
}
