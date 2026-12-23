#include "files.hpp"
#include "startup_settings.hpp"
#include "temp_slots.hpp"
#include "live_clock.hpp"
#include "sdl_fixture.hpp"
#include "mission_flow.hpp"
#include "transition_device.hpp"
#include "voice_records.hpp"
#include <bit>
#include <iostream>
#include <memory>
#include <vector>

enum class Session { live, reload, campaign, orders, restart, next, next_audio, victory, victory_audio, sound, window,
                     profile, profile_orders, jive };

namespace {
struct FrameCheck {
    Reference& trace;
    Clock& clock;
    legion::MissionRuntime* game;
    std::optional<check::Window>& window;
    std::array<std::uint8_t, 256>& physical;
    Session mode;
    bool orders;
    PlaybackClock& playback;
    std::optional<Device> device{};
    std::uint16_t brightness{};

    void run(const std::vector<legion::Record<12>>& inputs, const std::vector<std::uint32_t>& retired,
             bool last_notice = false);
};

void FrameCheck::run(const std::vector<legion::Record<12>>& inputs, const std::vector<std::uint32_t>& retired,
                     bool last_notice) {
    const bool mixed = mode == Session::victory_audio || mode == Session::next_audio;
    const bool sound = mode == Session::sound || mixed;
    auto& s = game->state;
    auto& loop = game->loop;
    auto& sim = game->simulation;
    auto& gfx = game->graphics;
    std::array<std::array<bool, 2048>, 3> overwritten{};
    std::string tag = "InitGame ";
    auto word = [&](std::uint16_t v, const char* field) { trace.check(v, 2, tag + field); };
    auto dword = [&](std::uint32_t v, const char* field) { trace.check(v, 4, tag + field); };
    auto rng = [&] {
        dword(game->campaign.random.state(), "CRT");
        dword(game->cursors.main.state(), "main");
        dword(game->cursors.effects.state(), "effects");
    };
    std::vector<std::uint32_t> pointers;
    auto records = [&] {
        trace.bytes(s.palette_9d5af0.bytes, tag + "adjacent palette");
        trace.rows(s.rows_5bbd40, tag + "AI team");
        trace.rows(std::span(s.pool).first(32), tag + "AI node");
        trace.rows(game->units, tag + "unit");
        check_buildings(trace, *game, tag, pointers);
        check_pixels(trace, game->primary, tag);
    };
    dword(clock.flips, "flips");
    dword(clock.now, "clock");
    dword(clock.polls, "polls");
    dword(gfx.memory.total, "total bytes");
    dword(game->display.field_8564ec, "cursor ticks");
    dword(game->display.field_7533c8, "cursor count");
    word(s.profile.map_6cdf10, "map");
    word(game->prepared.terrain, "terrain");
    word(s.field_7168ce, "camera x");
    word(s.field_71693e, "camera y");
    word(gfx.screen.field_80315c, "width");
    word(gfx.screen.field_7166a4, "height");
    word(s.field_83a402, "last building");
    word(s.field_6e5b38, "last unit");
    word(s.field_804310, "last object");
    if (mode == Session::jive || (mode == Session::profile_orders && game->options.language)) {
        dword(game->options.language, "mission language");
        word(s.profile.difficulty_8046ec, "difficulty");
        word(s.profile.difficulty_507484, "active difficulty");
        dword(s.profile.how_to_win, "HowToWin");
        dword(s.field_6ccad8, "StartCash");
    }
    if (mode == Session::profile || mode == Session::profile_orders) {
        word(s.field_507478, "speed");
        word(s.field_80315e, "speed counter");
        word(s.field_71b5f8, "animation");
        word(game->settings.field_5474a0, "detail");
        word(brightness, "brightness");
        word(game->settings.field_50748c, "depth");
    }
    rng();
    dword(s.field_834f84, "seed");
    dword(s.field_4afbe0, "step");
    dword(s.field_6cc850, "tile mode");
    records();
    pointers = check_graphics(trace, gfx.memory);
    legion::Record<4> value;
    word(loop.history_index, "history");
    word(loop.calls_index, "calls");
    trace.bytes(loop.calls[0], "initial call");
    for (unsigned i = 0; i < 16; ++i) trace.bytes(loop.history[i], "log " + std::to_string(i));
    trace.read(value.bytes);
    auto frames = value.u32(0);
    if (orders && inputs.size() != frames) throw std::runtime_error("Input count does not match frame count");
    if (frames < 30) throw std::runtime_error("Short live-loop comparison");
    game->start();
    if (mixed) {
        playback.name = (game->options.side ? "B" : "G") + std::to_string(game->options.number);
        device.emplace(game->audio, playback);
    }
    std::unique_ptr<TemporarySlots::Location> editor_files;
    std::uint32_t last_visible_edi = 0;
    const auto start_flips = clock.flips;
    unsigned callbacks = 0, played = 0, sound_starts = 0;
    std::array<std::uint32_t, 8> last_start{};
    for (unsigned i = 1; i <= frames; ++i) {
        tag = "frame " + std::to_string(i) + " ";
        const bool paused = gfx.palette.field_7ffe50;
        const auto picture = sim.capture.number;
        if (orders && i > 1) {
            const auto& event = inputs.at(i-1);
            if (window) {
                window->input(*game, event, physical);
            } else {
                install_order_input(s, event);
            }
            clock.point = {std::uint32_t(s.input.raw_x), std::uint32_t(s.input.raw_y)};
            if (paused || s.input.keys_71b3e0[0x22] || s.input.keys_71b3e0[0x1f]) {
                if (!editor_files) editor_files = std::make_unique<TemporarySlots::Location>();
                sim.app = &editor_files->root;
            } else sim.app = &game->app;
        }
        try {
            // A completed campaign pass still submits a final frame.
            // Its run word is compared below, including natural endings.
            if (!game->advance() && i != frames) {
                if (mode != Session::campaign && mode != Session::orders && mode != Session::sound &&
                    mode != Session::profile_orders)
                    throw std::runtime_error("premature mission exit");
                // Keep checking the terminal submission. A premature exit
                // on either side differs at the running word or trace end.
                frames = i;
            }
        } catch (const std::exception& ex) {
            throw std::runtime_error(tag + ex.what());
        }
        if (mode == Session::victory || mixed) {
            dword(s.field_9e2d84, "mission result");
            dword(sim.field_4b56f8, "end timer");
            word(sim.globals.mission_8574f8, "mission number");
        }
        dword(i, "number");
        dword(game->world.field_6df3b0, "game time");
        dword(s.field_8351d0, "updates");
        rng();
        dword(0xa580c0 + loop.current * 0xe008, "active");
        dword(0xa580c0 + loop.display * 0xe008, "display");
        dword(0xa580c0 + loop.next * 0xe008, "next");
        dword(sim.checksum.crc, "checksum");
        dword(sim.checksum.count, "checksum length");
        dword(loop.baseline, "clock");
        dword(sim.field_753414, "visible");
        auto& r = game->renderer;
        dword(r.count, "particle count");
        dword(r.clock, "particle time");
        dword(r.updated, "particle update");
        dword(loop.submitted, "submitted");
        dword(loop.queued, "queued");
        dword(pointers.at(game->display.pointer_bank_4c4e70), "cursor");
        dword(game->display.pointer_frame_4c4e74, "cursor sprite");
        dword(r.minimum, "fog minimum");
        dword(r.maximum, "fog maximum");
        dword(std::bit_cast<std::uint32_t>(r.wind), "wind");
        dword(std::bit_cast<std::uint32_t>(r.velocity), "velocity");
        dword(gfx.palette.variants.back().u32(760), "particle sentinel");
        dword(r.camera_x, "renderer x");
        dword(r.camera_y, "renderer y");
        dword(sim.field_4c1dd4, "drag start x");
        dword(sim.field_4c1dd8, "drag start y");
        dword(clock.polls, "polls");
        dword(std::uint32_t(sim.key_operand.value()), "key comparison");
        word(loop.running, "run");
        word(s.field_7168ce, "camera x");
        word(s.field_71693e, "camera y");
        word(s.field_834f90, "selection");
        word(s.field_716674, "pick");
        word(s.input.left, "button");
        word(s.field_77b762, "pointer");
        word(s.field_6e5b38, "last unit");
        word(s.field_83a402, "last building");
        word(s.field_804310, "last object");
        word(s.commands.field_67fd94, "turn");
        word(s.commands.field_83a3f6, "message turn");
        word(loop.history_index, "history");
        word(loop.calls_index, "calls");
        word(sim.field_6dd174, "turn ticks");
        for (auto value : {sim.field_6682d6, sim.field_4c1db0, sim.field_4e1088, sim.field_4e1224,
                           sim.field_4e0d40, sim.field_4e1650, sim.field_4e15e4, sim.field_4e1228,
                           sim.field_4e10dc, sim.field_4e0f58, sim.field_4e0d3c, sim.field_4e1654, sim.field_6dd230})
            word(value, "local player");
        word(s.input.field_67fdbc, "key");
        const auto& q = game->queues.at(loop.current);
        dword(loop.frames.at(loop.current).status, "status");
        dword(q.count, "command count");
        for (unsigned j = 0; j < q.count; ++j) {
            auto command = q.commands[j];
            const auto id = command.u32(0);
            // Only these commands store the bank dword. Remaining commands
            // preserve it from the last use of this slot, even across InitGame.
            auto& current = overwritten.at(loop.current).at(j);
            switch (command.u16(24)) {
            case 1: case 2: case 4: case 5: case 6: case 7: case 8:
            case 9: case 12: case 99: case 100: current = true; break;
            }
            const auto& banks = !retired.empty() && !current ? retired : pointers;
            if (id && id < banks.size()) command.set32(0, banks.at(id));
            trace.bytes(command.bytes, tag + "command " + std::to_string(j));
        }
        if (orders) {
            word(s.field_858514, "primary selection");
            word(s.field_78bd70, "current unit");
            word(s.field_66d418, "current building");
            word(s.team_rows.field_6dd208, "selection count");
            word(sim.field_83a3f4, "order cursor");
            word(s.field_8042fc, "order flag 0x8042fc");
            word(sim.field_4e12d4, "highlight row");
            word(sim.field_4e164c, "unit state 0x4e164c");
            word(s.commands.field_66ccf0, "outgoing head");
            word(s.commands.field_834f94, "outgoing tail");
            for (auto v : s.team_rows.field_6df160) word(v, "selected units");
            trace.bytes(s.commands.field_671a20.bytes, tag + "outgoing commands");
            word(s.field_6729b0, "building choice");
            word(s.field_8464ee, "unit choice");
            word(sim.field_4c1dcc, "preview X");
            word(sim.field_4c1dd0, "preview Y");
            word(sim.field_4c1fc8, "first choice");
            word(sim.field_4c1fcc, "last choice");
            dword(sim.field_4c1fd0, "headquarters offset");
            dword(sim.field_4c1fd4, "factory offset");
            dword(sim.field_4e0d08, "unit button");
            dword(sim.field_4e146c, "button X");
            dword(sim.field_4e0d44, "button Y");
            dword(sim.field_4e0eb0, "quantity");
            // Paused frames jump to 0x418b2e over the guest sample
            // at 0x418b24. Both observers retain their last reading.
            if (!paused) last_visible_edi = sim.visible_edi;
            dword(last_visible_edi, "UpDateVisible saved EDI");
            word(gfx.palette.field_7ffe50, "map editor");
            const auto& editor = sim.editor;
            for (auto v : {editor.tile, editor.alternate, editor.width, editor.height, editor.help, editor.weapons, editor.unit})
                word(v, "editor mode");
            word(s.field_716676, "land mode");
            word(s.field_6dd270, "coordinate mode");
            word(sim.capture.number, "capture counter");
            if (sim.capture.number != picture) {
                if (!editor_files || picture != 0) throw std::runtime_error(tag + "unexpected capture");
                std::ifstream bmp(legion::find_file(editor_files->root, "PIC000.BMP"), std::ios::binary);
                std::vector<std::uint8_t> contents{std::istreambuf_iterator<char>(bmp), {}};
                dword(std::uint32_t(contents.size()), "BMP size");
                trace.bytes(contents, tag + "BMP output");
            } else dword(0, "BMP size");
            dword(s.field_7fbe44, "held card");
            dword(sim.field_9e2574, "hand owner");
            for (auto v : s.field_75ba20) word(v, "hand");
            for (int row : {4,5,6,7})
                for (auto v : s.reset.counters_40f5f6[row]) dword(v, "hand timer");
            trace.bytes(s.grid_8352f0, tag + "ground");
            trace.bytes(s.grid_8464f0, tag + "owner");
            trace.bytes(game->prepared.grids.coordinate_types, tag + "occupancy");
            trace.bytes(game->map.layers.t, tag + "terrain");
        }
        if (i <= 120 || i % 16 == 0 || i == frames) records();
        else if (window) check_pixels(trace, game->primary, tag);
        if (sound) {
            auto& audio = game->audio;
            const auto& wave = audio.output();
            check_audio_frame(trace, audio, tag);
            unsigned channel = 0;
            for (const auto& v : wave.effects.voices) {
                if (last_start[channel] != v.channel.group) ++sound_starts;
                last_start[channel++] = v.channel.group;
            }
            if (device) {
                check_voices(trace, audio, tag);
                device->advance(50);
            } else if (i * 50 >= (callbacks + 1) * audio.period_ms) {
                const auto frame = ++callbacks * wave.effects.rate / 8;
                dword(frame * wave.stride, "waveOut position");
                audio.render(frame - played);
                played = frame;
                audio.timer();
                dword(wave.effects_cursor, "effects cursor");
                dword(wave.music_cursor, "music cursor");
                word(wave.tick_left, "tick left");
                word(wave.effects.tick_size, "tick size");
                dword(wave.tick, "ticks");
                trace.bytes(wave.ring, tag + "waveOut ring");
            }
        }
        if (last_notice && i + 1 == frames) {
            s.field_9e2d84 = 1;
            sim.field_4b56f8 = 480;
        }
        if (clock.flips != start_flips + i) throw std::runtime_error(tag + "missing primary unlock");
    }
    if (window) std::cout << "Read back " << clock.flips << " SDL surfaces\n";
    if (device) std::cout << "Compared " << playback.callbacks << " cumulative waveOut callbacks, "
                          << playback.played << " played bytes and " << playback.bytes << " ring bytes\n";
    else if (sound) std::cout << "Matched " << callbacks << " waveOut updates and "
                         << sound_starts << " changes of voice start tick\n";
    std::cout << "Matched " << frames << " " << (game->options.side ? "B" : "G")
              << game->options.number << " iterations from mission startup through display\n";
}
}

// Only the verifier stops the otherwise unbounded search at 0x404a1e.
static bool load_alternate_g13(Reference& trace, legion::MissionRuntime& game,
                               const legion::SiegeSettings& config, const Clock& clock,
                               std::array<unsigned, 2> rolls) {
    struct Repeated {};
    std::array<std::array<unsigned, 2>, 64> positions{};
    unsigned attempts = 0, count = 0, copy = 0;
    game.options.observe_placement = [&](legion::SetupOptions::PlacementAttempt p) {
        const auto tag = "PAStart trial " + std::to_string(++attempts) + " ";
        auto dword = [&](unsigned v, const char* name) { trace.check(v, 4, tag + name); };
        dword(p.x, "x");
        dword(p.y, "y");
        dword(p.ai, "AI");
        dword(p.copy, "copy");
        dword(p.type, "type");
        dword(game.state.profile.roll_28, "x roll");
        dword(game.state.profile.roll_e4, "y roll");
        const auto cell = (p.x + 15) * 128 + p.y + 14;
        const auto& land = game.map.layers.l;
        const std::array<std::uint8_t, 6> cells{
            land.at(cell), game.prepared.grids.coordinate_types.at(cell),
            land.at(cell + 128), land.at(cell + 1), land.at(cell - 128), land.at(cell - 1)
        };
        trace.bytes(cells, tag + "land and occupancy");
        if (game.state.profile.roll_28 != rolls[0] || game.state.profile.roll_e4 != rolls[1])
            throw std::runtime_error(tag + "unexpected placement rolls");
        if (p.copy != copy) {
            copy = p.copy;
            count = 0;
        }
        const std::array position{p.x, p.y};
        if (count < 64) positions[count] = position;
        else if (positions[count % 64] != position)
            throw std::runtime_error(tag + "placement did not repeat");
        if (++count == 129) throw Repeated{};
    };
    bool started = true;
    try {
        game.load(config);
    } catch (const Repeated&) {
        trace.finish();
        started = false;
    }
    game.options.observe_placement = {};
    if (started && copy != 4) throw std::runtime_error("Missing fifth G13 placement");
    std::cout << "G13 rolls " << rolls[0] << ", " << rolls[1] << " matched " << attempts
              << " placement trials and " << clock.flips << " opening surfaces";
    if (!started) std::cout << " through two cycles on unit " << copy + 1;
    std::cout << '\n';
    return started;
}

static int verify_session(const char* reference, const char* app, Session mode) {
    const bool reload = mode == Session::reload;
    const bool mixed = mode == Session::victory_audio || mode == Session::next_audio;
    const bool sound = mode == Session::sound || mixed;
    const bool victory = mode == Session::victory || mixed;
    const bool controlled = mode == Session::window || mode == Session::profile || mode == Session::jive;
    const bool orders = victory || mode == Session::orders || sound || controlled || mode == Session::profile_orders;
    const bool campaign = mode == Session::campaign || mode == Session::next || orders;
    const bool restart = mode == Session::restart || mode == Session::next;
    Reference trace(reference);
    std::optional<check::Window> window;
    std::array<std::uint8_t, 256> physical{};
    if (victory || controlled) {
        window.emplace();
        trace.read(physical);
    }
    std::unique_ptr<TemporarySlots> files;
    if (reload) {
        files = std::make_unique<TemporarySlots>();
        legion::Record<4> size;
        trace.read(size.bytes);
        if (size.u32(0) > legion::SaveGame::max_size) throw std::runtime_error("Oversized slot in reference");
        std::vector<std::uint8_t> slot(size.u32(0));
        trace.read(slot);
        std::ofstream(files->path, std::ios::binary).write(reinterpret_cast<const char*>(slot.data()), slot.size());
    }
    std::uint16_t side = 0;
    std::int16_t number = reload ? 1 : 11;
    if (campaign) {
        legion::Record<4> header;
        trace.read(header.bytes);
        side = header.u16(0);
        number = header.i16(2);
        if (side > 1 || number < 1 || number > 15) throw std::runtime_error("Invalid campaign header");
    }
    if ((mode == Session::next || mode == Session::next_audio) && number == 15) throw std::runtime_error("No mission after the credits");
    if (victory && mode != Session::next_audio && (side != 1 || number != 10)) throw std::runtime_error("Expected B10 campaign");
    std::vector<legion::Record<12>> inputs;
    if (orders) {
        legion::Record<4> count;
        trace.read(count.bytes);
        if (count.u32(0) > 5120) throw std::runtime_error("Oversized input script");
        inputs.resize(count.u32(0));
        for (auto& event : inputs) trace.read(event.bytes);
    }
    Clock clock;
    std::array<unsigned, 2> rolls{};
    const bool alternate_g13 = mode == Session::jive && !side && number == 13;
    if (mode == Session::jive) {
        legion::Record<8> clock_input;
        trace.read(clock_input.bytes);
        clock.startup_tick = clock_input.u32(0);
        rolls = {clock_input.u16(4), clock_input.u16(6)};
        if (alternate_g13 && (rolls[0] < 3 || rolls[0] > 6 || rolls[1] < 1 || rolls[1] > 4))
            throw std::runtime_error("Invalid placement rolls");
    }
    legion::CampaignState session;
    session.language = mode == Session::jive;
    legion::SiegeSettings config{{64, 64, 44000, 3, 0}, 1, 3, 68, 1, 0};
    if (mode == Session::profile || mode == Session::profile_orders) {
        legion::Record<12> profile;
        trace.read(profile.bytes);
        session.random.seed(profile.u32(0));
        clock.startup_tick = profile.u32(4);
        clock.startup_epoch = profile.u32(8);
        config = legion::read_settings(app);
        check_startup_settings(trace, config);
    } else session.random.seed(42);
    if (mode == Session::profile_orders) {
        legion::Record<4> selector;
        trace.read(selector.bytes);
        session.language = selector.u32(0);
        if (session.language > 1) throw std::runtime_error("Invalid campaign language");
    }
    const auto game = std::make_unique<legion::MissionRuntime>(app, legion::Campaign(side), number, session, clock);
    if (mode == Session::profile || mode == Session::profile_orders || mode == Session::jive)
        check_game_text(trace, game->text);
    auto& s = game->state;
    auto& loop = game->loop;
    auto& sim = game->simulation;
    auto& gfx = game->graphics;
    s.input.raw_x = 320;
    s.input.raw_y = 240;
    const auto startup = [&](const legion::Frame& frame) {
        const auto tag = "startup flip " + std::to_string(clock.flips) + " ";
        trace.check(clock.now, 4, tag + "clock");
        trace.check(clock.polls, 4, tag + "polls");
        if (window) window->present(frame);
        check_pixels(trace, frame, tag);
    };
    std::optional<legion::CampaignMusic> music;
    if (sound) {
        config.audio.use_sound = 1;
        legion::Random startup_random;
        startup_random.seed(3); // offset 0 before the mission RNG is seeded
        music.emplace(startup_random);
    }
    std::vector<std::uint32_t> retired;
    PlaybackClock playback{trace, clock.now, true};
    FrameCheck check{trace, clock, game.get(), window, physical, mode, orders, playback};
    check.brightness = config.brightness;
    if (victory) {
        clock.observe = startup;
        game->load(config, music ? &*music : nullptr);
        clock.observe = [&](const legion::Frame& frame) { window->present(frame); };
        check.run(inputs, retired, mode == Session::next_audio);
        if (mixed) check_voices(trace, game->audio, "before intermission ");
        if (loop.running || s.field_9e2d84 != 1 || sim.globals.mission_8574f8 != number + 1)
            throw std::runtime_error("Mission did not finish in victory");
    } else if (restart) {
        game->load(config);
        game->start();
        for (int i = 0; i < 20; ++i) {
            const bool scripted_victory = mode == Session::next && i == 19;
            if (scripted_victory) {
                s.field_9e2d84 = 1;
                sim.field_4b56f8 = 480;
            }
            if (game->advance() == scripted_victory) throw std::runtime_error("Unexpected mission exit on scripted handoff");
        }
    }
    if (restart || victory) {
        retired = check_graphics(trace, gfx.memory);
        if (victory) {
            inputs.resize(120);
            for (auto& event : inputs) trace.read(event.bytes);
        }
        if (mode == Session::restart) {
            sim.field_4b95e8 = 123;
            sim.field_4b95e4 = s.field_6e5a60 = loop.running = 0;
        }
        auto menu = std::make_unique<legion::MenuSession>(app, game->text, session.random, s.input, loop, game->display, game->graphics.memory);
        menu->sleep = [&](unsigned n) {
            if (check.device) check.device->advance(n);
            clock.sleep(n);
        };
        menu->poll = [&] { clock.poll(); };
        clock.observe = startup;
        unsigned movie_time = 0;
        legion::MissionFlow flow{*game, *menu, config, [&] {
            if (check.device && movie_time) check.device->advance(100);
            movie_time += 100;
            if (movie_time >= 600) s.input.keys_71b3e0[1] = 1;
            return movie_time;
        }, [&](legion::MissionFlow::Request cmd) {
            if (cmd.action == legion::MissionFlow::Sound::load) playback.name = cmd.file;
            legion::MissionFlow::playback(cmd, *game, config.audio, check.device, playback);
        }};
        flow.loaded = game->audio.loaded();
        if (flow.finish() != legion::MissionFlow::Destination::mission)
            throw std::runtime_error("Incorrect restart destination");
        if (mixed) check_voices(trace, game->audio, "after intermission ");
        trace.check(std::uint16_t(game->options.number), 2, "next mission");
        trace.check(s.profile.map_6cdf10, 2, "next map");
        trace.check(sim.field_4b95e8, 2, "return code");
        trace.check(sim.field_4b95e4, 2, "exit flag");
        trace.check(sim.field_835034, 2, "save slot");
        trace.check(session.cycle, 4, "terrain cycle");
        trace.bytes(game->world.deck.bytes, "previous deck");
        trace.check(movie_time, 4, "movie time");
    }
    clock.observe = startup;
    if (alternate_g13) {
        if (!load_alternate_g13(trace, *game, config, clock, rolls)) return 0;
    } else if (reload) game->load_slot(*files, 7, config);
    else game->load(config, music ? &*music : nullptr);
    clock.observe = {};
    if (window) clock.observe = [&](const legion::Frame& frame) { window->present(frame); };

    check.run(inputs, retired);
    if (reload) {
        trace.check(files->reads, 4, "slot reads");
        trace.check(files->deletions, 4, "temporary deletions");
        trace.check(std::uint16_t(game->list.bit_x[344]), 2, "HQ alias low word");
        trace.check(std::uint16_t(game->list.bit_x[345]), 2, "HQ alias high word");
        trace.check(game->simulation.field_835034, 2, "cleared slot");
    }
    trace.finish();
    return 0;
}

int verify_live_loop(const char* reference, const char* app) {
    return verify_session(reference, app, Session::live);
}

int verify_slot_startup(const char* reference, const char* app) {
    return verify_session(reference, app, Session::reload);
}

int verify_campaign_loop(const char* reference, const char* app) {
    return verify_session(reference, app, Session::campaign);
}

int verify_jive_orders(const char* reference, const char* app) {
    return verify_session(reference, app, Session::jive);
}

int verify_profile_orders(const char* reference, const char* app) {
    return verify_session(reference, app, Session::profile_orders);
}

int verify_profile_loop(const char* reference, const char* app) {
    return verify_session(reference, app, Session::profile);
}

int verify_window_orders(const char* reference, const char* app) {
    return verify_session(reference, app, Session::window);
}

int verify_orders_loop(const char* reference, const char* app) {
    return verify_session(reference, app, Session::orders);
}

int verify_restart_loop(const char* reference, const char* app) {
    return verify_session(reference, app, Session::restart);
}

int verify_next_audio(const char* reference, const char* app) {
    return verify_session(reference, app, Session::next_audio);
}

int verify_victory_audio(const char* reference, const char* app) {
    return verify_session(reference, app, Session::victory_audio);
}

int verify_victory_loop(const char* reference, const char* app) {
    return verify_session(reference, app, Session::victory);
}

int verify_next_loop(const char* reference, const char* app) {
    return verify_session(reference, app, Session::next);
}

int verify_play_loop(const char* reference, const char* app) {
    return verify_session(reference, app, Session::sound);
}
