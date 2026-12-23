#include "mission_window.hpp"
#include "mission_events.hpp"
#include "mission_runtime.hpp"
#include "mission_options.hpp"
#include "mission_flow.hpp"
#include "front_startup.hpp"
#include "files.hpp"
#include "front_audio.hpp"
#include "screen.hpp"
#include "surface.hpp"
#include "wait.hpp"
#include <array>
#include <chrono>
#include <ctime>
#include <iostream>
#include <optional>
#include <tuple>

namespace legion_sdl {
namespace {
struct WindowHost final : legion::MissionHost {
    SDL_Window* window;
    bool smoke;
    std::optional<Screen> screen; // scripted runs read back an unscaled surface
    LaunchObserver* dialog_observer{};
    std::uint32_t elapsed{}, presented{};
    legion::MissionRuntime* game{};
    std::function<void()> options;
    void show_options() override { options(); }
    WindowHost(SDL_Window* window, bool smoke) : window(window), smoke(smoke) {
        if (!smoke) screen.emplace(window);
    }

    std::uint32_t ticks() override {
        return smoke ? elapsed : std::uint32_t(SDL_GetTicks());
    }
    std::uint32_t frame_ticks() override {
        if (smoke) return elapsed += 50;
        SDL_Delay(1);
        return ticks();
    }
    std::uint32_t tick_count() override { return smoke ? 0x12345678 : ticks(); }
    std::uint32_t epoch() override { return smoke ? 0x347a1dca : std::uint32_t(std::time(nullptr)); }
    void window_sleep(std::uint32_t ms) override {
        if (smoke) elapsed += ms;
        else responsive_wait(ms);
    }
    void sleep(std::uint32_t ms) override {
        window_sleep(ms);
        if (!ms) poll();
    }
    legion::Record<16> local_time() override {
        const auto now = std::chrono::system_clock::now();
        const auto when = std::chrono::system_clock::to_time_t(now);
        const auto* t = std::localtime(&when);
        if (!t) throw std::runtime_error("Cannot read the local clock");
        const int ms = int(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000);
        auto fields = std::array{t->tm_year + 1900, t->tm_mon + 1, t->tm_wday, t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec, ms};
        if (smoke) fields = {1997, 10, 3, 1, 12, 34, 56, 789};
        legion::Record<16> record;
        for (unsigned i = 0; i < fields.size(); ++i) record.set16(2 * i, std::uint16_t(fields[i]));
        return record;
    }
    legion::LoadingDisplay::Point cursor() override {
        if (smoke) return {320, 240};
        float x, y;
        SDL_GetMouseState(&x, &y);
        std::tie(x, y) = screen->position(x, y);
        return {std::uint32_t(int(x)), std::uint32_t(int(y))};
    }
    void present(const legion::Frame& frame) override {
        if (screen) screen->present(frame);
        else legion_sdl::present(window, frame, smoke);
        ++presented;
        if (dialog_observer) dialog_observer->options_frame(*game);
    }
    void poll() override { poll_event(*game, screen ? &*screen : nullptr); }
};

// Drive the same SDL queue used by an interactive launch.
void key(SDL_Scancode code, bool down) {
    SDL_Event event{};
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.scancode = code;
    if (!SDL_PushEvent(&event)) throw std::runtime_error(SDL_GetError());
}

void mouse(int x, int y, bool down) {
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.x = float(x);
    event.motion.y = float(y);
    if (!SDL_PushEvent(&event)) throw std::runtime_error(SDL_GetError());
    event = {};
    event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.button = SDL_BUTTON_LEFT;
    if (!SDL_PushEvent(&event)) throw std::runtime_error(SDL_GetError());
}

void script_focus(WindowHost& host) {
    auto send = [](SDL_EventType type) {
        SDL_Event event{};
        event.type = type;
        if (!SDL_PushEvent(&event)) throw std::runtime_error(SDL_GetError());
    };
    send(SDL_EVENT_WINDOW_FOCUS_LOST);
    send(SDL_EVENT_WINDOW_MINIMIZED);
    auto& step = host.game->simulation;
    for (int i = 0; i < 50 && !step.inactive_4aea50; ++i) host.poll();
    if (step.active_4aea54 || !step.inactive_4aea50) throw std::runtime_error("Missed minimize event");
    send(SDL_EVENT_WINDOW_FOCUS_GAINED);
    send(SDL_EVENT_WINDOW_RESTORED);
}

void script_front(std::string_view route, unsigned step) {
    if (!step) key(SDL_SCANCODE_ESCAPE, false);
    if (step > 20) throw std::runtime_error("SDL front menu input was not accepted");
    if (route.starts_with("jive-")) {
        if (step <= 1)
            for (auto code : {SDL_SCANCODE_J, SDL_SCANCODE_I, SDL_SCANCODE_V, SDL_SCANCODE_E})
                key(code, !step);
        if (!step) return mouse(111, 199, false);
        --step;
        route.remove_prefix(5);
    }
    if (route == "quit") key(SDL_SCANCODE_ESCAPE, true);
    else if (route == "options") {
        if (step < 2) mouse(320, 266, !step);
        else if (step < 4) mouse(45, 164, step == 2);
        else if (step < 6) mouse(45, 190, step == 4);
        else if (step < 8) mouse(110, 274, step == 6);
        else if (step < 10) mouse(320, 447, step == 8);
        else key(SDL_SCANCODE_ESCAPE, true);
    } else if (route == "load") {
        if (step < 2) mouse(320, 208, !step);
        else if (step < 4) mouse(320, 355, step == 2);
    } else if (route == "good" || route == "bad" || route == "resume" || route == "restart" ||
               route == "reload" || route == "leave" || route == "exit" || route == "victory" ||
               route == "defeat" || route == "credits" || route == "focus") {
        if (step < 2) mouse(320, 182, !step);
        else if (step < 4) mouse(route == "bad" ? 537 : 103, 210, step == 2);
        else if (step == 4) mouse(320, 240, false);
    } else throw std::runtime_error("Unknown SDL menu test");
}

void attach_menu(legion::MissionRuntime& game, WindowHost& host, legion::MenuSession& menu,
                 legion::MenuActions& actions, std::optional<AudioStream>& stream) {
    const auto& app = game.app;
    menu.poll = [&] { host.poll(); };
    menu.sleep = [&](unsigned ms) {
        if (stream) stream->delay(ms);
        if (!stream || host.smoke) host.sleep(ms);
    };
    menu.click = [&] { if (stream) stream->click(); };
    actions.centered_click = [&] { if (stream) stream->centered_click(); };
    actions.reopen = [&](const auto& options) { if (stream) stream->reopen(app, options); };
    actions.volume = [&](unsigned channel, std::uint8_t level) { if (stream) stream->volume(channel, level); };
    actions.ramp = [&](std::uint8_t level, unsigned speed) { if (stream) stream->ramp(level, std::uint8_t(speed)); };
    actions.persist = [&](const auto& config) {
        legion::write_settings(app, config);
        if (host.dialog_observer) host.dialog_observer->settings_written(game);
    };
    actions.media = [&] {
        const auto directory = legion::lookup_file(app, "anim");
        return directory && legion::lookup_file(*directory, "anim01c.ws1");
    };
    actions.cpu = 3; // MMX and CMOV on the QEMU reference CPU.
}

bool launch(bool opening, legion::MissionRuntime& game, WindowHost& host, legion::SiegeSettings& settings,
            legion::SaveFiles& files, std::optional<legion::CampaignMusic>& music,
            std::int16_t& slot, std::string_view route, legion::MenuSession& menu,
            legion::MenuActions& actions, std::optional<AudioStream>& stream) {
    auto audio = [&](legion::FrontStartup::Audio stage) {
        play_front_audio(stage, game.audio, stream, game.app, settings.audio, host.smoke);
    };
    unsigned sample = 0;
    auto ticks = [&] {
        if (host.smoke && ++sample == 5) key(SDL_SCANCODE_ESCAPE, true);
        if (stream) stream->advance(host.smoke && sample > 1 ? 100 : 0);
        return host.smoke ? sample * 100u : host.ticks();
    };
    legion::FrontStartup startup{menu, actions, settings, ticks, audio};
    music.emplace(opening ? startup.enter() : startup.enter_menu());
    if (game.audio.active()) {
        const auto& levels = game.audio.output().tracker->volumes.ramps;
        actions.music = levels[0].current;
        actions.sound = levels[1].current;
    }
    game.clear_mission(); // 0x40d910
    legion::FrontMenu front(menu, actions, settings, files, game.campaign.language,
                            game.prepared.terrain);
    for (unsigned step = 0;; ++step) {
        if (host.smoke) script_front(route, step);
        if (!front.advance()) break;
        if (stream) stream->advance(50);
    }
    startup.leave(front.quit != 0);
    if (host.smoke) {
        if (sample != (opening ? 7u : 0u) || (opening && route == "quit" && host.presented != 16) ||
            (route == "options" && (settings.audio.rate != 22050 || settings.audio.type != 1)) ||
            ((route == "quit" || route == "options") != bool(front.quit)) ||
            (route == "load" && front.slot != 7) || (route == "good" && front.side != 0) ||
            (route == "bad" && front.side != 1))
            throw std::runtime_error("Unexpected SDL startup result after " +
                                     std::to_string(host.presented) + " surfaces");
        std::cout << "Read back " << host.presented << " startup and menu surfaces for " << route << '\n';
    }
    if (front.quit) return false;
    slot = std::int16_t(front.slot);
    game.options.side = front.side;
    game.options.number = std::int16_t(front.mission);
    game.options.language = game.campaign.language;
    game.simulation.globals.mission_8574f8 = front.mission;
    for (std::size_t i = 0; i < front.allegiance.size(); ++i)
        game.state.palette_9d5af0.set16(2 * i, front.allegiance[i]);
    return true;
}

using Flow = legion::MissionFlow;
Flow::Destination finish(legion::MissionRuntime& game, WindowHost& host, legion::MenuSession& menu,
                         legion::SiegeSettings& settings, std::optional<AudioStream>& stream) {
    auto& sound = game.audio;
    auto audio = [&](Flow::Request r) {
        Flow::playback(r, game, settings.audio, stream, host.smoke);
    };
    unsigned sample = 0;
    auto ticks = [&] {
        if (host.smoke && ++sample == 5) key(SDL_SCANCODE_ESCAPE, true);
        if (stream) stream->advance(host.smoke && sample > 1 ? 100 : 0);
        return host.smoke ? sample * 100u : host.ticks();
    };
    Flow flow{game, menu, settings, ticks, audio};
    flow.loaded = sound.loaded();
    return flow.finish();
}

void script_options(std::string_view route, unsigned i) {
    if (!i) return key(SDL_SCANCODE_ESCAPE, false);
    if (route == "resume") {
        if (i < 3) mouse(320, 190, i == 1);
        else if (i < 5) mouse(135, 245, i == 3);
        else if (i == 5) key(SDL_SCANCODE_A, true);
        else if (i == 6) {
            key(SDL_SCANCODE_A, false);
            key(SDL_SCANCODE_RETURN, true);
        } else if (i == 7) key(SDL_SCANCODE_RETURN, false);
        else if (i < 10) mouse(320, 163, i == 8);
        else if (i < 12) mouse(45, 164, i == 10);
        else if (i < 14) mouse(320, 447, i == 12);
        else if (i == 14) mouse(320, 240, false);
        else if (i < 17) mouse(320, 137, i == 15);
        else throw std::runtime_error("Mission options did not accept SDL input");
    } else if (i < 3) {
        mouse(320, route == "reload" ? 217 : route == "restart" ? 244 : route == "leave" ? 271 : 298, i == 1);
    } else if (route == "reload" && i < 5) mouse(320, 245, i == 3);
    else if (i >= 10) throw std::runtime_error("Mission transition did not accept SDL input");
}
}

int run_mission(const std::filesystem::path& app, legion::Campaign side, std::int16_t number,
                bool smoke, std::int16_t slot, std::string_view route, LaunchObserver* observer) {
    if (!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
    struct Video {
        ~Video() { SDL_Quit(); }
    } video;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("7th Legion", 640, 480, smoke ? 0 : Screen::window_flags), SDL_DestroyWindow);
    if (!window || !SDL_HideCursor()) throw std::runtime_error(SDL_GetError());
    WindowHost host(window.get(), smoke);
    legion::CampaignState campaign;
    auto settings = legion::FrontStartup::initialize(app, campaign, smoke ? 42 : host.tick_count(),
                                                     [&](unsigned ms) { host.sleep(ms); });
    std::optional<legion::CampaignMusic> music;
    auto game = std::make_unique<legion::MissionRuntime>(app, side, number, campaign, host);
    host.game = game.get();
    const auto point = host.cursor();
    game->state.input.raw_x = std::int16_t(point[0]);
    game->state.input.raw_y = std::int16_t(point[1]);
    try {
        legion::SlotDirectory files(app);
        std::optional<AudioStream> stream;
        legion::MenuActions actions;
        auto menu = std::make_unique<legion::MenuSession>(game->app, game->text, campaign.random,
                                                          game->state.input, game->loop, game->display, game->graphics.memory);
        attach_menu(*game, host, *menu, actions, stream);
        const bool loss = smoke && (route == "loss-good" || route == "loss-bad" ||
                                    route == "loss-jive-good" || route == "loss-jive-bad");
        if (loss) route.remove_prefix(5);
        if (route.empty()) music.emplace(campaign.random);
        else {
            const auto front = route == "resume-bad" ? std::string_view{"bad"} : route;
            if (!launch(true, *game, host, settings, files, music, slot, front, *menu, actions, stream)) return 0;
            if (route == "resume-bad") route = "resume";
        }
        if (observer) observer->selected(*game, music->offset);
        unsigned menu_frames = 0;
        host.options = [&] {
            host.dialog_observer = observer;
            const auto start = host.presented;
            actions.music = std::uint8_t(settings.audio.music);
            actions.sound = std::uint8_t(settings.audio.sound);
            legion::MissionOptions dialog(*menu, actions, settings, files,
                {game->state, game->simulation, game->graphics, game->map.terrain, game->options.mode,
                 [&](auto id, auto title) { game->save(files, id, title); }});
            for (unsigned i = 0;; ++i) {
                if (smoke) script_options(route, i);
                if (!dialog.advance()) break;
                stream->advance(50);
            }
            host.dialog_observer = nullptr;
            menu_frames += host.presented - start;
        };
        const bool transfer = route == "restart" || route == "reload" || route == "leave" || route == "exit";
        const bool outcome = route == "victory" || route == "defeat" || route == "credits";
        if (smoke && route == "credits") {
            game->options.number = 15;
            game->simulation.globals.mission_8574f8 = 15;
        }
        for (unsigned run = 0;; ++run) {
            menu_frames = 0;
            if (slot == -1) game->load(settings, &*music);
            else game->load_slot(files, slot, settings, &*music);
            game->start();
            stream.emplace(game->audio, smoke, observer ? observer->mission_audio : nullptr);
            const auto startup = host.presented;
            for (unsigned iteration = 0;; ++iteration) {
                if (smoke && !run && (route == "resume" || transfer) && iteration == 20)
                    key(SDL_SCANCODE_ESCAPE, true);
                if (smoke && !run && outcome && iteration == 19) {
                    // Enter the last tick of the win or loss notice.
                    game->state.field_9e2d84 = route == "defeat" ? 0xffffffff : 1;
                    game->simulation.field_4b56f8 = 480;
                }
                const bool focus = smoke && route == "focus" && iteration == 20;
                if (focus) script_focus(host);
                const bool active = game->advance();
                if (observer) observer->submitted(*game, run + 1, iteration + 1);
                if (focus && (game->display.inhibit_9e2570 || !game->simulation.active_4aea54 ||
                              game->simulation.inactive_4aea50 || game->simulation.field_71b5f4 != 1))
                    throw std::runtime_error("Incomplete display restore");
                stream->advance(50);
                if (loss && iteration >= 4799 && active) throw std::runtime_error("Missing natural defeat");
                if (smoke && iteration == 119 && (!loss || run)) {
                    if ((transfer || outcome) && !run) throw std::runtime_error("Missed mission transition");
                    if (route == "resume" && (!menu_frames || settings.audio.rate != 22050))
                        throw std::runtime_error("Mission menu settings did not take effect");
                    if (host.presented != startup + menu_frames + 120 || !active)
                        throw std::runtime_error("Incomplete mission display run");
                    std::cout << "Read back " << startup << " startup, " << menu_frames
                              << " options and 120 mission surfaces\n";
                    if (observer) observer->completed(*game);
                    stream->finish();
                    return 0;
                }
                if (!active) break;
            }
            const auto final_frame = host.presented;
            const auto destination = finish(*game, host, *menu, settings, stream);
            slot = std::int16_t(game->simulation.field_835034);
            if (smoke) {
                const auto expected = (route == "leave" || route == "credits") ? Flow::Destination::front :
                                      route == "exit" ? Flow::Destination::exit : Flow::Destination::mission;
                const unsigned flips = route == "credits" ? 18 : route == "victory" ? 10 : 5;
                if ((!transfer && !outcome && !loss) || run || (transfer && !menu_frames) ||
                    (loss && (game->state.field_9e2d84 != 0xffffffff || game->options.number != 1)) ||
                    destination != expected || slot != (route == "reload" ? 3 : -1) ||
                    host.presented != final_frame + flips ||
                    (outcome && game->options.number != (route == "credits" ? 16 : route == "victory" ? 2 : 1)))
                    throw std::runtime_error("Incorrect mission transition");
                std::cout << "Accepted " << route << " at " << host.presented << " surfaces\n";
            }
            if (destination == Flow::Destination::exit) {
                actions.persist(settings);
                legion::FrontStartup{*menu, actions, settings, {}, {}}.credits();
                return 0;
            }
            if (destination == Flow::Destination::front &&
                !launch(false, *game, host, settings, files, music, slot, smoke ? "quit" : "",
                        *menu, actions, stream)) return 0;
        }
    } catch (Closed&) {
        if (smoke) throw std::runtime_error("Window closed during smoke test");
    }
    return 0;
}
}
