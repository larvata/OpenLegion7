#include "soundtrack_trace.hpp"
#include "objects.hpp"
#include "panels.hpp"
#include "ws1.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

static void verify_countdown(Trace& trace, const char* app) {
    auto& audio = trace.audio;
    legion::GameTables tables(app);
    legion::MapLayers layers{};
    legion::PreparedMission mission{};
    legion::Random random;
    legion::Building buildings[1]{};
    legion::Unit units[1]{};
    legion::ObjectWorld world{tables, layers, mission, random, audio, buildings, units};
    world.camera_x = 40;
    world.camera_y = 30;
    auto& slots = world.slots;
    auto& object = slots[3];
    object.set32(4, 29);
    object.set32(0x88, tables.effects[29].i16(8));
    object.set32(0x10, 0x59fffff);
    object.set32(0x14, 0x4c00000);
    object.set32(0x30, 7);
    object.set32(0x90, 42);
    object.set32(0x94, 41);
    audio.channel_sources[6] = audio.channel_sources[7] = -1;
    auto step = [&](int delta) {
        world.update_type29(3, delta);
        trace.check(object.u32(0x30), 4, "phase time");
        trace.check(object.u32(0x38), 4, "elapsed");
        trace.check(object.u32(0x5c), 4, "field 65c");
        trace.check(object.u32(0x88), 4, "remaining");
        trace.check(object.u32(0x8c), 4, "phase");
        trace.check(object.u32(0x90), 4, "field 690");
        trace.check(object.u32(0x94), 4, "field 694");
        for (unsigned c : {6, 7}) trace.check(audio.channel_sources[c], 4, "source");
        trace.check(audio.requested_order, 4, "requested order");
        trace.check(audio.output().tracker->order, 1, "order");
        trace.check(audio.output().tracker->row_mask, 1, "row mask");
        trace.check(audio.output().tracker->field_4c7c19, 1, "order reset byte");
        for (unsigned c : {6, 7})
            trace.check(audio.output().effects.voices[c-1].channel.group, 4, "start tick");
        trace.run(1);
    };
    step(76);
    step(1);
    step(80);
    object.set32(0x10, 0xc000000);
    audio.channel_sources[6] = audio.channel_sources[7] = -1;
    step(80);
    step(700);
    object.set32(0x30, 51);
    step(700);
    object.set32(0x88, -1);
    step(1);

    buildings[0].set32(0, 1);
    buildings[0].set32(8, 1);
    slots[3].set32(0, 2);
    world.last = 3;
    slots[0].bytes.fill(0x55);
    slots[0].set32(0, 0);
    auto& m = mission.objects;
    m.count = 1;
    m.x[0] = 86;
    m.y[0] = 48;
    m.width[0] = m.height[0] = 2;
    m.tile[0] = 300;
    for (int i = 0; i < 4; ++i) {
        int pos = 2 * ((86 + i / 2) * 128 + 48 + i % 2);
        int tile = 300 + i / 2 + 20 * (i % 2) + (i == 3);
        layers.t[pos] = std::uint8_t(tile);
        layers.t[pos + 1] = std::uint8_t(tile >> 8);
    }
    auto phase_step = [&] {
        step(1);
        for (auto byte : slots[0].bytes) trace.check(byte, 1, "type 11 slot");
        trace.check(slots[3].u32(0), 4, "owner");
        trace.check(world.last, 2, "last slot");
        trace.check(world.flag_6df3d4, 2, "flag 6df3d4");
        trace.check(world.flag_9d6304, 4, "flag 9d6304");
        for (int x : {86, 87})
            for (int i = 0; i < 4; ++i)
                trace.check(layers.t[2 * (x * 128 + 48) + i], 1, "tile");
    };
    object.set32(0x30, 51);
    for (int i = 0; i < 4; ++i) phase_step();
    world.flag_9d6304 = 0;
    for (int i = 0; i < 5; ++i) phase_step();
    object.set32(0x30, 70);
    phase_step();
    world.flag_6df3d4 = 0;
    object.set32(0x30, 71);
    phase_step();
    for (auto cell : mission.grids.grid_668cf0) trace.check(cell, 1, "grid 668cf0");
    for (auto cell : mission.grids.grid_70e620) trace.check(cell, 1, "grid 70e620");

    const auto& playing = *audio.output().tracker;
    legion::XmTracker tracker(app, playing.module, playing.rate);
    for (unsigned order : {0u, 34u, unsigned(playing.module.last_order), 255u}) {
        for (unsigned request = 0; request < 256; ++request) {
            tracker.order = order;
            tracker.row_mask = 255;
            tracker.field_4c7c19 = 0x5a;
            trace.check(tracker.select_order(request), 1, "select order status");
            trace.check(tracker.order, 1, "selected order");
            trace.check(tracker.row_mask, 1, "selected row mask");
            trace.check(tracker.field_4c7c19, 1, "selected order reset");
        }
    }
}

int verify_mission_audio(const char* reference, const char* app) {
    std::ifstream input(reference, std::ios::binary);
    std::array<unsigned char, 8> seeds{};
    if (!input.read(reinterpret_cast<char*>(seeds.data()), seeds.size()))
        throw std::runtime_error("Missing campaign RNG states");
    unsigned total = 0;
    for (auto seed : seeds) {
        legion::Random random;
        random.seed(seed);
        legion::CampaignMusic music(random);
        for (auto side : {legion::Campaign::good, legion::Campaign::bad}) {
            for (int number = 1; number <= 15; ++number) {
                auto map = legion::load_mission_map(app, side, number);
                auto name = "sfx\\" + music.filename(app, map);
                auto check_name = [&] {
                    std::string expected;
                    if (!std::getline(input, expected, '\0') || expected != name)
                        throw std::runtime_error("Mission " + std::to_string(number) + " offset " +
                            std::to_string(music.offset) + " port " + name + " original " + expected);
                };
                legion::MusicPlayback audio;
                Trace trace{input, name, audio, false};
                const bool positional = total == 0;
                if (!positional) {
                    check_name();
                    audio.load_mission_audio(app, music, map, nullptr, {});
                } else {
                    auto graphics = std::make_unique<legion::MissionGraphics>();
                    auto first = std::make_unique<legion::Frame>();
                    auto second = std::make_unique<legion::Frame>();
                    auto primary = std::make_unique<legion::Frame>();
                    first->fill(0xa55a);
                    second->fill(0x1234);
                    auto& palette = graphics->palette;
                    palette.load(app, graphics->memory, false, {}, {}, map.terrain, number,
                                 graphics->animation_4afbe4, true);
                    palette.load_xfd(app, graphics->memory, false, map.terrain);
                    graphics->sample_handles.fill(0xa5a5a5a5);
                    legion::LoadingDisplay display;
                    display.back = first.get();
                    display.primary = primary.get();
                    display.cursor_position = [] { return legion::LoadingDisplay::Point{}; };
                    std::uint32_t count = 65;
                    unsigned frames = 0;
                    display.lock_back = [&] { return frames & 1 ? second.get() : first.get(); };
                    display.present = [&](const legion::Frame& pixels) {
                        trace.check(count, 4, "loading progress");
                        trace.check(audio.sample_bank().count(), 4, "samples at flip");
                        trace.check(graphics->palette.log_index, 2, "log at flip");
                        trace.check(audio.loaded(), 2, "module at flip");
                        trace.check(audio.active(), 1, "device at flip");
                        trace.check(audio.playing(), 1, "playback at flip");
                        for (auto pixel : pixels) trace.check(pixel, 2, "loading pixel");
                        if (++frames == 1) check_name();
                    };
                    audio.load_mission_audio(app, music, map, graphics.get(), {&display, count});
                    graphics->finish_palette({&display, count});
                    if (frames != 7) throw std::runtime_error("Expected seven audio loading frames");
                    for (auto byte : palette.tint.bytes) trace.check(byte, 1, "tint");
                    for (const auto& row : palette.shades)
                        for (auto byte : row.bytes) trace.check(byte, 1, "shade");
                    for (unsigned i = 1; i <= 3; ++i)
                        for (unsigned j = 0; j < 256; ++j)
                            trace.check(palette.log[i].bytes[j], 1, "loading log");
                    const auto& slots = audio.mission_effects().slots;
                    trace.check(slots.size(), 2, "effect count");
                    trace.check(audio.sample_bank().count(), 4, "sample count");
                    for (unsigned i = 0; i < slots.size(); ++i) {
                        const auto& slot = slots[i];
                        std::string path;
                        if (!std::getline(input, path, '\0') || path != slot.path)
                            throw std::runtime_error("Effect path differs at " + slot.path);
                        trace.check(slot.channel, 4, "channel");
                        trace.check(graphics->sample_handles[i] != 0, 1, "handle");
                    }
                }
                trace.check(music.offset, 4, "startup offset");
                trace.check(random.state(), 4, "CRT state");
                trace.levels();
                trace.check(audio.active(), 1, "loading device active");
                trace.check(audio.playing(), 1, "loading playback");
                trace.check(audio.loaded(), 2, "loading module");
                trace.check(audio.channels(), 1, "loading channels");
                trace.run(music.offset);
                total += trace.timer;
                trace.timer = trace.position = 0;
                audio.start_mission(app);
                trace.check(audio.output().tracker->order, 1, "order");
                trace.levels();
                trace.check(audio.active(), 1, "device active");
                trace.check(audio.playing(), 1, "playing");
                trace.check(audio.loaded(), 2, "loaded");
                trace.check(audio.channels(), 1, "channels");
                trace.run(8);
                if (positional) {
                    for (unsigned i = 0; i < 88; ++i) {
                        auto index = trace.read(4);
                        auto x = std::int16_t(trace.read(2));
                        auto y = std::int16_t(trace.read(2));
                        audio.positional_effect(index, 40, 30, x, y);
                        auto channel = audio.mission_effects().slots.at(index).channel;
                        const auto& voice = audio.output().effects.voices.at(channel - 1);
                        trace.check(voice.channel.pan, 1, "effect pan");
                        trace.check(voice.channel.level, 1, "effect level");
                        trace.check(voice.channel.group, 4, "effect start tick");
                        trace.run(1);
                    }
                    verify_countdown(trace, app);
                }
                total += trace.timer;
            }
        }
    }
    for (int terrain : {0, 3}) {
        for (int value = -1; value < 128; ++value) {
            const auto choice = legion::CampaignMusic::multiplayer(app, terrain, value);
            legion::Record<4> local;
            std::string filename;
            if (!input.read(reinterpret_cast<char*>(local.bytes.data()), 4) ||
                !std::getline(input, filename, '\0') || local.u32(0) != choice.track ||
                filename != "sfx\\" + choice.filename)
                throw std::runtime_error("Multiplayer music mismatch at terrain " +
                    std::to_string(terrain) + " choice " + std::to_string(value));
        }
    }
    if (input.peek() != EOF) throw std::runtime_error("Unconsumed mission music trace");
    std::cout << "Matched 240 campaign and 258 multiplayer music selections and " << total << " waveOut callbacks\n";
    return 0;
}

int verify_soundtrack(const char* reference, const char* app, bool menu) {
    std::ifstream input(reference, std::ios::binary);
    std::vector<std::string> stems(menu ? 2 : 32);
    for (auto& stem : stems)
        if (!std::getline(input, stem, '\0')) throw std::runtime_error("Missing soundtrack name");
    unsigned total = 0;
    for (auto& stem : stems) {
        using Playback = legion::MusicPlayback;
        const bool title = stem == "title";
        Playback audio = menu ? Playback(app, title ? Playback::Screen::title : Playback::Screen::menu)
                              : Playback(app, stem);
        Trace trace{input, stem, audio, !menu && &stem == &stems.back()};
        if (title) {
            auto state = [&] {
                trace.check(audio.active(), 1, "device active");
                trace.check(audio.playing(), 1, "playing");
                trace.check(audio.loaded(), 2, "loaded");
                trace.check(audio.channels(), 1, "channels");
            };
            state();
            trace.run(4);
            audio.stop();
            trace.check(audio.stop_ms, 4, "title stop duration");
            trace.run(8);
            audio.close();
            trace.check(audio.close_ms, 4, "title close duration");
            audio.unload();
            state();
            audio.open_menu(app);
            total += trace.timer;
            trace.position = trace.timer = 0;
        }
        if (menu) {
            trace.check(audio.menu_ms, 4, "menu delay");
            trace.run(4);
            audio.menu_click();
            trace.run(1);
            audio.menu_click();
            trace.run(7);
            audio.centered_click();
            trace.run(4);
            audio.centered_click();
            trace.run(16);
            // The running menu changes format with a click still pending.
            auto config = legion::audio_options(app);
            for (auto [rate, mode] : {std::pair{22050u, 3u}, {11000u, 1u}, {44000u, 3u}, {44000u, 3u}}) {
                audio.menu_click();
                audio.set_volume(0, 41);
                audio.set_volume(1, 102);
                config.rate = rate;
                config.type = mode;
                audio.reopen(app, config);
                trace.levels();
                total += trace.timer;
                trace.position = trace.timer = 0;
                trace.run(8);
            }
            total += trace.timer;
            continue;
        }
        legion::Ws1 movie(app, stem, legion::Ws1::Mode::cinematic);
        trace.run(movie.length() * 4 / 5);
        audio.fade();
        trace.check(audio.fade_ms, 4, "fade duration");
        trace.run(8);
        audio.stop();
        trace.check(audio.stop_ms, 4, "stop duration");
        trace.run(8 + (movie.length() % 5 != 0));
        total += trace.timer;
        audio.close();
        trace.check(audio.close_ms, 4, "close duration");
        audio.unload();
        trace.check(audio.active(), 1, "device active");
        trace.check(audio.playing(), 1, "playing");
        trace.check(audio.loaded(), 2, "loaded");
        trace.check(audio.channels(), 1, "channels");
    }
    if (input.peek() != EOF) throw std::runtime_error("Unconsumed soundtrack trace");
    std::cout << "Matched " << total << " waveOut callbacks for "
              << (menu ? "fresh menu and title-to-menu playback" : "31 cinematic soundtracks") << "\n";
    return 0;
}
