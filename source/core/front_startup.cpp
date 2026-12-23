#include "front_startup.hpp"
#include "bitmap.hpp"
#include "cinematic.hpp"
#include "files.hpp"

namespace legion {
namespace {
template<std::size_t N>
auto label(const char (&name)[N]) {
    return std::span(reinterpret_cast<const std::uint8_t*>(name), N);
}
constexpr char mode[] = "DDSetMode(640,480,16).";
}

// 0x450dee..0x451093. Keep the CRT seed, one-time wait and both
// weight loads ahead of the first 0x450cb0 text load.
SiegeSettings FrontStartup::initialize(const std::filesystem::path& app, CampaignState& campaign,
                                      std::uint32_t tick, const std::function<void(unsigned)>& sleep) {
    campaign.random.seed(tick);
    auto settings = read_settings(app);
    sleep(500); // 0x451026
    campaign.networks = std::make_unique<NetworkTables>(app);
    return settings;
}

// 0x494900, including its tail call to 0x450bf0.
void FrontStartup::wait() {
    menu.sleep(16);
    menu.display.update_cursor();
}

// 0x40e480(999, 0). The opening BMP is still in the back buffer.
// The original tests the WS1 before attempting to open its soundtrack.
void FrontStartup::intro() {
    auto& display = menu.display;
    const auto directory = lookup_file(menu.app, "anim");
    if (!directory || !lookup_file(*directory, "intro.ws1")) return;
    const bool music = settings.audio.use_sound == 1 && lookup_file(*directory, "intro.xm");
    if (music) audio(Audio::intro);
    Ws1 clip(menu.app, "intro", Ws1::Mode::cinematic);
    Cinematic movie(ticks());
    while (movie.playing()) {
        menu.input.read_left(menu.poll);
        const auto action = movie.poll(clip, *display.back, menu.input.keys_71b3e0[1], ticks);
        if (action == Cinematic::Action::cancel) break;
        if (action == Cinematic::Action::draw) display.flip();
    }
    if (music) audio(Audio::finish_intro);
    menu.input.keys_71b3e0[1] = 0;
}

CampaignMusic FrontStartup::enter() {
    auto& log = menu.log;
    auto& display = menu.display;
    if (settings.audio.use_sound == 1) audio(Audio::initial_device);
    while (menu.input.read_left(menu.poll)) {}
    menu.input.keys_71b3e0[1] = 0;
    log.record(label(mode));
    display.flip();
    BitmapDisplay{}.draw(*display.back, BitmapDisplay::Screen::opening, menu.app);
    display.flip();
    log.record(label(mode));
    display.flip();
    display.flip();
    intro();
    log.record(label("Game Loop - for(;;)"));
    return enter_menu();
}

// 0x451216 re-enters here after a campaign, without another opening.
CampaignMusic FrontStartup::enter_menu() {
    auto& log = menu.log;
    auto& display = menu.display;
    if (settings.audio.use_sound == 1) {
        audio(Audio::reopen_device); // 0x451246
        audio(Audio::reopen_device); // 0x451284
    }
    menu.memory.release_all(); // 0x451291
    if (settings.audio.use_sound == 1) {
        log.record(label("SL_LoadMusic(SFX\\title.xm);"));
        audio(Audio::title);
        log.record(label("SL_LoadMusic(SFX\\title.xm) - OK"));
    }
    log.record(label("ShowTitleScreen();"));
    // 0x40ccd0 clears twice with a single wait, without a title flip.
    log.enter(label("ShowTitleScreen()."));
    display.back->fill(0);
    wait();
    log.record(label(mode));
    log.record(label("CLSOSB()."));
    display.back->fill(0);
    if (settings.depth == 1) log.record(label(mode));
    else log.record(label("DDSetMode(640,480,8)."));
    log.leave();
    CampaignMusic music(menu.random);
    if (settings.audio.use_sound == 1) audio(Audio::menu);
    menu.sleep(500);
    return music;
}

// 0x45155a..0x4515e9. The exit path keeps the faded device open.
void FrontStartup::leave(bool quit) {
    if (settings.audio.use_sound == 1) audio(Audio::fade);
    menu.sleep(3000);
    menu.memory.release_all(); // 0x45157b
    if (quit) {
        actions.persist(settings);
        credits();
    } else if (settings.audio.use_sound == 1) {
        audio(Audio::close);
    }
}

// 0x451703. An initial button release precedes both flips.
void FrontStartup::credits() {
    auto& input = menu.input;
    auto& display = menu.display;
    input.keys_71b3e0[1] = 0;
    while (input.read_left(menu.poll)) {}
    display.flip();
    BitmapDisplay{}.draw(*display.back, BitmapDisplay::Screen::credits5, menu.app);
    display.flip();
    for (int i = 0; !input.read_left(menu.poll) && !input.keys_71b3e0[1] && i < 250; ++i)
        wait();
    input.keys_71b3e0[1] = 0;
}
}
