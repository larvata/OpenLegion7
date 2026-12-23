#include "mission_flow.hpp"
#include "bitmap.hpp"
#include "cinematic.hpp"
#include "files.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
namespace {
std::string filename(const Record<40>& record) {
    auto end = std::find(record.bytes.begin(), record.bytes.end(), 0);
    if (end == record.bytes.end()) throw std::runtime_error("Unterminated cinematic name at 0x40e5b9");
    return {record.bytes.begin(), end};
}
}

// 0x40caf0. In indexed mode the successive private copies only reach
// 0x4948e0 (RET), but 0x494900 still advances the cursor and timer.
void MissionFlow::fade() {
    if (settings.depth == 1) return;
    for (unsigned i = 0; i < 32; ++i) {
        menu.sleep(16);
        menu.display.update_cursor();
    }
}

// 0x40e514. The mission index and local allegiance select separate
// fixed-width tables for WS1 and XM, even after the final victory.
void MissionFlow::play_movie() {
    const auto& s = game.state;
    const auto& step = game.simulation;
    const auto anim = find_file(game.app, "anim");
    if (!lookup_file(anim, "anim01c.ws1")) throw std::runtime_error("Media check failed at 0x40d7f0");
    movie_index = unsigned(std::clamp(int(std::int16_t(step.globals.mission_8574f8)) - 2, 0, 14));
    const auto table = s.team_rows.field_6df140.at(s.field_668ccc) ? 2 : 0;
    movie = filename(game.tables.movies[table][movie_index]);
    song = filename(game.tables.movies[table+1][movie_index]);
    if (!lookup_file(anim, movie)) return;
    const bool with_music = lookup_file(anim, song).has_value();
    const bool sound = step.sound_4d85a0 == 1;
    const bool enabled = step.sound_4c4620 == 1;
    if (sound) {
        if (enabled) {
            audio({Sound::close_device});
            audio({Sound::ramp, 0, 0});
        }
        if (with_music) {
            audio({Sound::load, 0, 0, song});
            loaded = true;
        }
    }
    {
        Ws1 clip(game.app, std::filesystem::path(movie).stem().string(), Ws1::Mode::cinematic);
        if (sound) {
            if (enabled) {
                audio({Sound::open, settings.audio.rate, settings.audio.type});
                audio({Sound::ramp, settings.audio.music, 0});
            }
            if (with_music) audio({Sound::start});
        }
        Cinematic player(ticks());
        while (player.playing()) {
            menu.input.read_left(menu.poll);
            const auto action = player.poll(clip, *menu.display.back, menu.input.keys_71b3e0[1], ticks);
            if (action == Cinematic::Action::cancel) break;
            if (action == Cinematic::Action::draw) menu.display.flip();
        }
    }
    if (sound && with_music) {
        if (enabled) audio({Sound::ramp, 0, 1});
        menu.sleep(1000);
        audio({Sound::stop});
        if (loaded) audio({Sound::unload});
        loaded = false;
    }
    menu.input.keys_71b3e0[1] = 0;
}

// 0x41d49f. The four campaign credit screens use BGM17 and wait for
// 400 intervals each. These requests also occur with UseSound zero.
void MissionFlow::credits() {
    audio({Sound::load, 0, 0, "SFX\\bgm17.xm"});
    audio({Sound::open, settings.audio.rate, settings.audio.type});
    audio({Sound::ramp, settings.audio.music, 0});
    audio({Sound::start});
    auto& escape = menu.input.keys_71b3e0[1];
    for (unsigned screen = 1; screen <= 4; ++screen) {
        escape = 0;
        while (menu.input.read_left(menu.poll)) {}
        menu.display.flip();
        BitmapDisplay{}.draw(*menu.display.back, BitmapDisplay::Screen(screen), game.app);
        menu.display.flip();
        for (int i = 0; !menu.input.read_left(menu.poll) && !escape && i < 400; ++i) {
            menu.sleep(16);
            menu.display.update_cursor();
        }
    }
    escape = 0;
    audio({Sound::ramp, 0, 1});
    menu.sleep(3000);
    audio({Sound::stop});
    audio({Sound::unload});
    audio({Sound::close});
}

MissionFlow::Destination MissionFlow::finish() {
    auto& s = game.state;
    auto& step = game.simulation;
    auto& display = menu.display;
    display.pointer_frame_4c4e74 = display.pointer_bank_4c4e70 = 0;
    s.field_75ed40 = 0;
    s.reset.field_4aede8 = 1;
    if (s.reset.field_9e2514) s.field_4aee00 = 0;
    end_tick = game.host.tick_count(); // 0x401020, no frame log
    end_time = game.host.epoch();
    if (step.sound_4d85a0 == 1) {
        if (step.sound_4c4620 == 1) audio({Sound::ramp, 0, 1});
        menu.sleep(1200);
        audio({Sound::stop});
        if (loaded) audio({Sound::unload});
        loaded = false;
        audio({Sound::close});
    }
    fade();
    for (int i = 0; i < 3; ++i) display.flip();
    if (s.field_803c40 == 1 && game.options.mode == 1 && step.field_4b95e4 != 666) fade();
    for (int i = 0; i < 3; ++i) display.flip();
    s.field_75ed40 = 0;
    // 0x408110 releases individual banks and resets the arena cursor.
    auto& g = game.graphics;
    step.palette_66cd44 = {};
    g.memory.release_all();
    g.palette.buffers_ready = false;
    game.loading = 1; // 0x41d3a3
    game.options.number = std::int16_t(step.globals.mission_8574f8);
    if (s.field_803c40 == 1 && s.field_9e2d84 == 1 && !game.options.mode) {
        s.profile.map_6cdf10 = std::uint16_t(campaign_map(game.app, Campaign(game.options.side), game.options.number));
        if (s.profile.map_6cdf10 == 999) {
            step.field_835034 = 0xffff;
            step.field_4b95e4 = 0;
            step.field_4b95e8 = 321;
            play_movie();
            credits();
        } else if (step.field_4b95e4 != 666 && step.field_835034 == 0xffff) play_movie();
    }
    game.loop.leave();
    if (step.field_4b95e4 == 666) return Destination::exit;
    if (s.field_803c40 > 1 || game.options.mode == 1)
        throw std::runtime_error("Unported multiplayer return at 0x4516ea");
    return step.field_4b95e8 == 123 ? Destination::mission : Destination::front;
}
}
