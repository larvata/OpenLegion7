#include "audio_stream.hpp"
#include "mission_window.hpp"
#include "screen.hpp"
#include "surface.hpp"
#include "verification.hpp"
#include "objects.hpp"
#include "tracker.hpp"
#include "wave_output.hpp"
#include "cinematic.hpp"
#include "menu_movies.hpp"
#include "ws1.hpp"
#include "briefing.hpp"
#include "data_path.hpp"
#include <charconv>
#include <SDL3/SDL.h>
#include <iostream>
#include <memory>
#include <utility>
#include <stdexcept>
#include <string_view>

namespace {
void require(bool result) {
    if (!result) throw std::runtime_error(SDL_GetError());
}

template<class Produce>
int audio_preview(unsigned rate, Produce produce, unsigned mode = 3) {
    require(SDL_Init(SDL_INIT_AUDIO));
    struct Audio {
        ~Audio() { SDL_Quit(); }
    } audio;
    auto spec = wave_spec(rate, mode);
    const unsigned prime = rate * spec.channels * ((mode & 2) ? 2 : 1) / 4;
    std::unique_ptr<SDL_AudioStream, decltype(&SDL_DestroyAudioStream)> stream(
        SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr),
        SDL_DestroyAudioStream);
    require(stream != nullptr);
    bool started = false;
    auto last_progress = SDL_GetTicks();
    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event))
            if (event.type == SDL_EVENT_QUIT) return 0;
        const int queued = SDL_GetAudioStreamQueued(stream.get());
        require(queued >= 0);
        if (queued > int(prime)) {
            if (SDL_GetTicks() - last_progress >= 5000) throw std::runtime_error("Audio device stalled");
            SDL_Delay(5);
            continue;
        }
        auto pcm = produce();
        if (pcm.empty()) break;
        require(SDL_PutAudioStreamData(stream.get(), pcm.data(), int(pcm.size())));
        // Prime at least a quarter second before the device reads the first frame.
        if (!started && queued + pcm.size() >= prime) {
            require(SDL_ResumeAudioStreamDevice(stream.get()));
            started = true;
        }
        last_progress = SDL_GetTicks();
    }
    require(SDL_FlushAudioStream(stream.get()));
    if (!started) require(SDL_ResumeAudioStreamDevice(stream.get()));
    const auto deadline = SDL_GetTicks() + 5000;
    for (;;) {
        const int queued = SDL_GetAudioStreamQueued(stream.get());
        require(queued >= 0);
        if (!queued) break;
        if (SDL_GetTicks() >= deadline) throw std::runtime_error("Audio device stalled");
        SDL_Delay(5);
    }
    // Allow the device to play the final buffer after it leaves the stream.
    int frames{};
    require(SDL_GetAudioDeviceFormat(SDL_GetAudioStreamDevice(stream.get()), &spec, &frames));
    SDL_Delay((frames * 1000 + spec.freq - 1) / spec.freq);
    return 0;
}

int menu_click(const char* app) {
    legion::SampleBank bank;
    const auto slot = bank.load(app, "opclick.wav");
    legion::WaveOutput wave(app, legion::audio_options(app));
    // Script the original 125 ms timer and play the newly written effects region.
    const auto rate = wave.effects.rate;
    wave.update(rate * wave.stride / 8 + 1);
    wave.effects.menu_click(bank.at(slot).value(), wave.tick);
    std::vector<std::uint8_t> pcm;
    for (unsigned i = 2; i <= 5; ++i) {
        auto begin = wave.effects_cursor;
        wave.update(i * rate * wave.stride / 8 + 1);
        if (wave.effects_cursor < begin) {
            pcm.insert(pcm.end(), wave.ring.begin() + begin, wave.ring.end());
            begin = 0;
        }
        pcm.insert(pcm.end(), wave.ring.begin() + begin, wave.ring.begin() + wave.effects_cursor);
    }

    return audio_preview(rate, [&] { return std::exchange(pcm, {}); }, wave.effects.tables.format);
}

int xm_preview(const char* app, std::string_view path, bool smoke) {
    auto split = path.find('/');
    if (split == path.npos) throw std::runtime_error("Expected Anim/INTRO.XM or SFX/Title.xm");
    auto song = legion::load_xm(app, path.substr(0,split), path.substr(split+1));
    legion::XmTracker tracker(app, song, 44100);
    unsigned block = 0;
    bool finished = false;
    return audio_preview(tracker.rate, [&]() -> std::vector<std::uint8_t> {
        if (finished || !tracker.player.playing) return {};
        const auto order = tracker.order;
        auto pcm = tracker.render(block == 0 ? 1 : block == 1 ?
                                  tracker.tick_size * tracker.countdown - 1 : 16384);
        finished = (block >= 2 && order > tracker.order) || (smoke && block == 2);
        ++block;
        return pcm;
    });
}

std::pair<legion::Campaign, std::int16_t> campaign_id(std::string_view id) {
    if (id.size() < 2 || (id.front() != 'G' && id.front() != 'B'))
        throw std::runtime_error("Expected G1 through G15 or B1 through B15");
    const auto side = id.front() == 'G' ? legion::Campaign::good : legion::Campaign::bad;
    std::int16_t number{};
    const auto end = id.data() + id.size();
    const auto result = std::from_chars(id.data() + 1, end, number);
    if (result.ec != std::errc{} || result.ptr != end || number < 1 || number > 15)
        throw std::runtime_error("Expected campaign mission 1 through 15");
    return {side, number};
}

struct EffectPreview {
    unsigned slot;
    std::int16_t x, y;
};

template<class T>
T effect_number(std::string_view text) {
    T value{};
    auto end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end)
        throw std::runtime_error("Expected effect slot 0–77 and signed 16-bit coordinates");
    return value;
}

struct CountdownPreview {
    legion::GameTables tables;
    legion::PreparedMission mission{};
    legion::ObjectWorld world;
    legion::DrawList list;
    legion::DrawQueue queue;

    CountdownPreview(const char* app, legion::MissionMap& map, legion::CampaignState& state,
                     legion::MusicPlayback& audio)
        : tables(app), world{tables, map.layers, mission, state.random, audio, {}, {}} {
        legion::prepare_mission(map, state, mission);
        world.camera_x = 40;
        world.camera_y = 30;
        world.width = 20;
        world.height = 15;
        world.create(29, 1, 0x59f, 0x4c0);
        world.slots[0].set32(0x10, 0x59fffff);
    }

    void step(std::uint64_t timer) {
        // Scripted deltas for the preview. Draw dispatch advances the clock.
        static constexpr int deltas[] = {76, 1, 80, 743};
        world.update(timer < 12 ? deltas[timer - 8] : 3);
        list.count = 0;
        queue.count = 0;
        world.collect(list, queue, {}); // the preview has no radar and one player
        list.sort();
        world.draw(list, queue);
    }
};

int mission_music(const char* app, std::string_view id, std::string_view seed, bool smoke,
                  std::optional<EffectPreview> effect = {}, bool countdown = false) {
    const auto [side, number] = campaign_id(id);
    std::uint32_t state{};
    auto end = seed.data() + seed.size();
    auto result = std::from_chars(seed.data(), end, state);
    if (result.ec != std::errc{} || result.ptr != end)
        throw std::runtime_error("Expected an unsigned startup RNG state");
    legion::CampaignState campaign;
    campaign.random.seed(state);
    legion::CampaignMusic music(campaign.random);
    auto map = legion::load_mission_map(app, side, number);
    legion::MusicPlayback audio(app, music, map);
    if (!audio.active()) return 0;
    audio.start_mission(app);
    std::cout << id << " offset " << music.offset << " SFX/" << music.filename(app, map) << '\n';
    std::unique_ptr<CountdownPreview> preview;
    if (countdown) preview = std::make_unique<CountdownPreview>(app, map, campaign, audio);
    if (effect) std::cout << audio.mission_effects().slots.at(effect->slot).path << '\n';
    const auto& wave = audio.output();
    std::uint64_t timer = 0, position = 0;
    bool finished = false;
    return audio_preview(wave.effects.rate, [&]() -> std::vector<std::uint8_t> {
        if (finished) return {};
        auto end_frame = ++timer * wave.effects.rate / 8;
        auto pcm = audio.render(end_frame - position);
        position = end_frame;
        const auto order = wave.tracker->order;
        audio.timer();
        if (effect && timer == 8)
            audio.positional_effect(effect->slot, 40, 30, effect->x, effect->y);
        if (preview && timer >= 8) preview->step(timer);
        if (preview) {
            finished = timer == 64;
            if (finished && (preview->world.slots[0].i32(0) || audio.requested_order != 28))
                throw std::runtime_error("Countdown did not reach 0x45bc51");
        } else if (effect) finished = timer == 32;
        else finished = (timer > 1 && wave.tracker->order < order) || (smoke && timer == 8);
        return pcm;
    }, wave.effects.tables.format);
}

void briefing_preview(legion::Frame& frame, const char* app, std::string_view id) {
    const auto [side, number] = campaign_id(id);
    auto map = legion::load_mission_map(app, side, number);
    legion::CampaignState state;
    auto mission = std::make_unique<legion::PreparedMission>();
    legion::prepare_mission(map, state, *mission);
    const auto assets = legion::load_briefing_assets(app, side);
    legion::BriefingText body(legion::load_game_text(app), number);
    legion::Ws1 opening(app, side == legion::Campaign::good ? "LA" : "CA");
    while (opening.next(frame)) {}
    while (body.advance(frame, assets, mission->briefing)) {}
}

// Check the picture, the black bars and the mouse at several window sizes.
int resize_check(const char* app) {
    require(SDL_Init(SDL_INIT_VIDEO));
    struct Video {
        ~Video() { SDL_Quit(); }
    } video;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("7th Legion", 640, 480, legion_sdl::Screen::window_flags), SDL_DestroyWindow);
    require(window != nullptr);
    legion_sdl::Screen screen(window.get());
    auto frame = std::make_unique<legion::Frame>();
    legion::draw_logo(*frame, legion::load_logo(app));
    (*frame)[0] = 0xf800; // mark opposite corners
    (*frame)[640 * 480 - 1] = 0x001f;
    // Width, height, scale and the left and top bars.
    static constexpr int sizes[][5] = {{640, 480, 1, 0, 0}, {1280, 960, 2, 0, 0}, {1000, 480, 1, 180, 0},
                                       {640, 700, 1, 0, 110}, {2200, 1440, 3, 140, 0}, {640, 480, 1, 0, 0}};
    for (const auto& [width, height, scale, left, top] : sizes) {
        require(SDL_SetWindowSize(window.get(), width, height) && SDL_SyncWindow(window.get()));
        SDL_PumpEvents();
        const auto fail = [&](const char* what) {
            throw std::runtime_error(std::string(what) + " at " + std::to_string(width) + "x" + std::to_string(height));
        };
        screen.draw(*frame);
        // Without the letterbox, ReadPixels returns the whole output.
        int logical_width{}, logical_height{};
        SDL_RendererLogicalPresentation presentation{};
        require(SDL_GetRenderLogicalPresentation(screen.renderer(), &logical_width, &logical_height, &presentation));
        require(SDL_SetRenderLogicalPresentation(screen.renderer(), 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED));
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> raw(
            SDL_RenderReadPixels(screen.renderer(), nullptr), SDL_DestroySurface);
        require(raw != nullptr);
        require(SDL_SetRenderLogicalPresentation(screen.renderer(), logical_width, logical_height, presentation));
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_ConvertSurface(raw.get(), SDL_PIXELFORMAT_RGB565), SDL_DestroySurface);
        require(pixels != nullptr);
        if (pixels->w != width || pixels->h != height) fail("Unexpected output size");
        for (int y = 0; y < height; ++y) {
            const auto* row = reinterpret_cast<const std::uint16_t*>(
                static_cast<const std::uint8_t*>(pixels->pixels) + std::ptrdiff_t(y) * pixels->pitch);
            for (int x = 0; x < width; ++x) {
                const int gx = x - left, gy = y - top;
                const bool inside = gx >= 0 && gy >= 0 && gx < 640 * scale && gy < 480 * scale;
                // Compare block centers. The scaler may blend block edges.
                if (inside && (gx % scale != scale / 2 || gy % scale != scale / 2)) continue;
                if (row[x] != (inside ? (*frame)[gy / scale * 640 + gx / scale] : 0)) fail("Wrong pixel");
            }
        }
        const auto mouse = [&](int x, int y, int gx, int gy) {
            const auto [px, py] = screen.position(float(x), float(y));
            if (int(px) != gx || int(py) != gy) fail("Wrong mouse position");
        };
        mouse(left, top, 0, 0);
        mouse(left + 320 * scale, top + 182 * scale, 320, 182);
        mouse(left + 640 * scale - 1, top + 480 * scale - 1, 639, 479);
        mouse(-50, -50, 0, 0);
        mouse(width + 50, height + 50, 639, 479);
    }
    std::cout << "Matched the picture, borders and mouse at " << std::size(sizes) << " window sizes\n";
    return 0;
}

enum class Preview { logo, briefing, menu, title_menu, cinematic };

int preview(const char* app, bool smoke, Preview mode = Preview::logo, std::string_view id = {}) {
    auto frame = std::make_unique<legion::Frame>();
    const char* title;
    legion::Random random;
    std::optional<legion::MenuMovies> movies;
    std::optional<legion::Ws1> clip;
    if (mode == Preview::cinematic) {
        title = "7th Legion — Cinematic preview";
        clip.emplace(app, id, legion::Ws1::Mode::cinematic);
    } else if (mode == Preview::menu || mode == Preview::title_menu) {
        title = "7th Legion — Menu background preview (Space to advance)";
        random.seed(9);
    } else if (mode == Preview::logo) {
        title = "7th Legion — Logo preview";
        legion::draw_logo(*frame, legion::load_logo(app));
    } else {
        title = "7th Legion — Briefing text preview";
        briefing_preview(*frame, app, id);
    }
    require(SDL_Init(SDL_INIT_VIDEO));
    struct Video {
        ~Video() { SDL_Quit(); }
    } video;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow(title, 640, 480, 0), SDL_DestroyWindow);
    require(window != nullptr);
    auto present = [&] { legion_sdl::present(window.get(), *frame, smoke); };
    if (clip) {
        using Action = legion::Cinematic::Action;
        bool escape = false;
        std::uint32_t sample = 0;
        auto ticks = [&] {
            if (smoke) return ++sample * 100u;
            return static_cast<std::uint32_t>(SDL_GetTicks());
        };
        AudioStream audio(app, id, smoke);
        legion::Cinematic movie(ticks());
        while (movie.playing()) {
            SDL_Event event;
            for (int i = 0; i < 6; ++i) {
                if (!SDL_PollEvent(&event)) continue;
                if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
                    return 0;
                if ((event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) &&
                    event.key.scancode == SDL_SCANCODE_ESCAPE)
                    escape = event.type == SDL_EVENT_KEY_DOWN;
            }
            const auto action = movie.poll(*clip, *frame, escape, ticks);
            if (action == Action::cancel) break;
            if (action == Action::draw) present();
            audio.advance(action == Action::wait ? 0 : 100);
        }
        audio.finish();
        return 0;
    }
    std::optional<AudioStream> menu;
    if (mode == Preview::title_menu) {
        // Preview control only. The duration of the original display setup varies.
        menu.emplace(app, std::nullopt, smoke, AudioStream::Screen::title);
        legion::draw_logo(*frame, legion::load_logo(app));
        present();
        if (smoke) menu->advance(500);
        else for (;;) {
            menu->advance(0);
            SDL_Event event;
            if (!SDL_WaitEventTimeout(&event, 5)) continue;
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)) return 0;
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_SPACE) break;
            if (event.type == SDL_EVENT_WINDOW_EXPOSED) present();
        }
        menu->enter_menu(app);
        frame->fill(0);
    }
    if (mode == Preview::menu || mode == Preview::title_menu) {
        movies.emplace(app, random);
        movies->advance(*frame, random);
        if (!menu) menu.emplace(app, std::nullopt, smoke);
    }
    present();
    if (smoke && movies) {
        // Seed 9 replaces two slots together on update 80.
        for (unsigned i = 1; i <= 80; ++i) {
            menu->advance(50);
            if (i == 10 || i == 13) menu->click();
            if (i == 30 || i == 40) menu->centered_click();
            movies->advance(*frame, random);
            present();
        }
    }
    if (smoke) return 0;
    for (;;) {
        SDL_Event event;
        if (menu) {
            menu->advance(0);
            if (!SDL_WaitEventTimeout(&event, 5)) continue;
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT)
                menu->click();
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_RIGHT)
                menu->centered_click();
        } else require(SDL_WaitEvent(&event));
        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
            (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)) return 0;
        if (movies && event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_SPACE) {
            movies->advance(*frame, random);
            present();
        }
        if (event.type == SDL_EVENT_WINDOW_EXPOSED) present();
    }
}
}

int main(int argc, char** argv) try {
    // Print the installation folder a normal launch would use, without asking.
    if (argc >= 2 && std::string_view(argv[1]) == "--find-data") {
        const auto data = legion_sdl::find_game_data(argc - 1, argv + 1);
        if (!data) {
            std::cerr << "The 7th Legion game files were not found.\n";
            return 1;
        }
        std::cout << data->string() << '\n';
        return 0;
    }
    // A normal launch: no mode, only an optional installation folder.
    if (argc == 1 || (argc == 2 && *argv[1] != '-') || (argc == 3 && std::string_view(argv[1]) == "--data")) {
        auto data = legion_sdl::find_game_data(argc, argv);
        if (!data) data = legion_sdl::prompt_for_game_data_dir();
        if (!data) {
            std::cerr << "The 7th Legion game files were not found. Pass --data <path> or set LEGION_DATA.\n";
            return 1;
        }
        return legion_sdl::run_mission(*data, legion::Campaign::good, 1, false, -1, "start");
    }
    const std::string_view mode(argv[1]);
    if (argc == 4 && mode == "--smoke-launch")
        return legion_sdl::run_mission(argv[3], legion::Campaign::good, 1, true, -1, argv[2]);
    if (argc == 4 && (mode == "--load-slot" || mode == "--smoke-load")) {
        const std::string_view slot(argv[2]);
        if (slot.size() != 1 || slot.front() < '0' || slot.front() > '9')
            throw std::runtime_error("Expected a save slot from 0 through 9");
        return legion_sdl::run_mission(argv[3], legion::Campaign::good, 1, mode == "--smoke-load",
                                       std::int16_t(slot.front() - '0'));
    }
    if (argc == 4 && (mode == "--mission" || mode == "--smoke-mission")) {
        const auto [side, number] = campaign_id(argv[2]);
        return legion_sdl::run_mission(argv[3], side, number, mode == "--smoke-mission");
    }
    if (argc == 4 && (mode == "--xm" || mode == "--smoke-xm"))
        return xm_preview(argv[3], argv[2], mode == "--smoke-xm");
    if (argc == 3 && mode == "--mission-countdown")
        return mission_music(argv[2], "G1", "3", false, {}, true);
    if (argc == 6 && mode == "--mission-effect") {
        EffectPreview effect{effect_number<unsigned>(argv[2]), effect_number<std::int16_t>(argv[3]),
                             effect_number<std::int16_t>(argv[4])};
        if (effect.slot >= 78) throw std::runtime_error("Expected effect slot 0–77");
        return mission_music(argv[5], "G1", "3", false, effect);
    }
    if (argc == 5 && (mode == "--mission-music" || mode == "--smoke-mission-music"))
        return mission_music(argv[4], argv[2], argv[3], mode == "--smoke-mission-music");
    if (argc == 3 && mode == "--smoke-device") return observe_audio_device(argv[2]);
    if (argc == 3 && mode == "--smoke-resize") return resize_check(argv[2]);
    if (argc == 3 && mode == "--menu-click") return menu_click(argv[2]);
    if (argc == 3 && (mode == "--logo" || mode == "--smoke-window"))
        return preview(argv[2], mode == "--smoke-window");
    if (argc == 3 && (mode == "--title-menu" || mode == "--smoke-title-menu"))
        return preview(argv[2], mode == "--smoke-title-menu", Preview::title_menu);
    if (argc == 3 && (mode == "--menu-background" || mode == "--smoke-menu"))
        return preview(argv[2], mode == "--smoke-menu", Preview::menu);
    if (argc == 4 && (mode == "--briefing" || mode == "--smoke-briefing") && *argv[2])
        return preview(argv[3], mode == "--smoke-briefing", Preview::briefing, argv[2]);
    if (argc == 4 && (mode == "--cinematic" || mode == "--smoke-cinematic") && *argv[2])
        return preview(argv[3], mode == "--smoke-cinematic", Preview::cinematic, argv[2]);
    if (mode == "--verify-diff") return run_verification(argc - 2, argv + 2);
    std::cerr << "Usage: legion [[--data] APP | --find-data [[--data] APP] | --mission MISSION APP | --load-slot SLOT APP | --xm FOLDER/FILE APP | --mission-music MISSION STATE APP | --mission-effect SLOT X Y APP | --mission-countdown APP | --menu-click APP | --logo APP | --cinematic STEM APP | --menu-background APP | --title-menu APP | --briefing MISSION APP | --smoke-window APP | --verify-diff --list"
                 " | --verify-diff RNG_REFERENCE | --verify-diff MODE REFERENCE APP [STEM]]\n";
    return 2;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
