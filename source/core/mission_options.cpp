#include "mission_options.hpp"
#include <algorithm>
#include <utility>

namespace legion {
namespace {
template<std::size_t N>
void record(MissionLoop& loop, const char (&line)[N]) {
    loop.record({reinterpret_cast<const std::uint8_t*>(line), N});
}
}

// 0x41c91d samples at five-pixel intervals. GetPixel (0x494a20) in
// this executable returns zero for every coordinate.
MissionOptions::MissionOptions(MenuSession& session, MenuActions& actions, SiegeSettings& settings,
                               SaveFiles& data, Game active)
    : menu(session), events(actions), config(settings), files(data), game(std::move(active)),
      original_ticks(std::uint16_t(menu.display.field_8564ec)) {
    auto& s = game.state;
    auto colors = game.graphics.memory.bytes(game.graphics.palette.palette_block);
    auto pixel = colors[s.field_aa2820.bytes[0] * 3];
    if (pixel == 1 || pixel == 0x9f) ++pixel;
    game.step.preview_8319f0.bytes.fill(pixel);
    if (config.depth != 1) {
        // 0x40caf0 fades a private copy. The palette port 0x4948e0
        // is a RET, but the 32 calls to 0x494900 each sleep and poll.
        for (int i = 0; i < 32; ++i) {
            menu.sleep(16);
            menu.display.update_cursor();
        }
    }
    config.speed = s.field_507478 = std::uint16_t(4 - s.field_4afbe0);
    fade(0);
    clear();
    menu.sleep(1000);
    begin();
}

void MissionOptions::fade(std::uint8_t level, bool wait) {
    if (game.step.sound_4c4620 != 1) return;
    events.ramp(level, 2);
    if (wait) menu.sleep(1000);
}

// 0x43f838 and 0x43fc06. Both flips precede their clears.
void MissionOptions::clear() {
    for (int i = 0; i < 2; ++i) {
        menu.display.flip(&game.graphics);
        menu.sleep(16);
        menu.display.update_cursor();
        if (menu.display.back) menu.display.back->fill(0);
    }
}

void MissionOptions::begin() {
    menu.begin(game.terrain);
    menu.clear();
    constexpr std::int16_t ids[]{0, 6, 1, 2, 3, 4, 5};
    for (unsigned i = 0; i < 7; ++i) {
        const auto id = ids[i];
        if ((id == 1 || id == 2 || id == 3 || id == 5) && game.state.field_803c40 != 1) continue;
        if ((id == 2 || id == 3) && game.mode) continue;
        menu.add(id, 0, -1, std::int16_t(130 + 27*i), 200, 16, menu.text.rows.at(294+i), 0x864b40 + 80*i);
    }
    menu.mark(-1);
    fade(std::uint8_t(config.audio.music));
    draining = true;
}

bool MissionOptions::advance() {
    auto& s = game.state;
    auto& p = game.step;
    if (sound) {
        if (sound->advance()) return true;
        sound.reset();
        p.music_507368 = std::int16_t(config.audio.music);
        begin();
        return true;
    }
    int id;
    if (slots) {
        if (slots->advance()) return true;
        slots->accept(p.field_835034, game.save);
        const bool saved = slots->saving;
        menu.close();
        slots.reset();
        if (saved || p.field_835034 == 0xffff) {
            begin();
            return true;
        }
        id = 2;
    } else {
        const auto result = menu.update();
        if (draining) {
            draining = menu.input.read_left(menu.poll) != 0;
            return true;
        }
        if (result != 1 || menu.selected == -1) return true;
        id = menu.selected;
        switch (id) {
        case 8: { // 0x43fa91, no corresponding control in 1.00
            const auto* row = menu.row(8);
            auto speed = std::int16_t((row ? row->i16(0x14) : 0) - 2);
            if (speed <= 0) --speed;
            config.speed = s.field_507478 = std::uint16_t(speed);
            return true;
        }
        case 6:
            menu.close();
            sound.emplace(menu, events, config, game.terrain, true);
            return true;
        case 1: case 2:
            if (id == 2) p.field_835034 = 0xffff;
            menu.close();
            slots.emplace(menu, files, id == 1, game.terrain);
            return true;
        }
    }
    if (id == 2 || id == 3) {
        if (id == 3) p.field_835034 = 0xffff;
        p.field_4b95e8 = 123;
        p.field_4b95e4 = s.field_6e5a60 = 0;
    } else if (id == 4 || id == 5) {
        if (id == 5 || s.field_803c40 == 1) s.field_6e5a60 = 0;
        p.field_835034 = 0xffff;
        if (id == 4) {
            p.field_4b95e4 = 0;
            p.field_4b95e8 = 321;
        } else p.field_4b95e4 = 666;
        ++s.reset.counters_40f5f6[8].at(s.field_668ccc);
    }
    finish();
    return false;
}

void MissionOptions::finish() {
    auto& s = game.state;
    auto& g = game.graphics;
    auto& pal = g.palette;
    fade(0);
    menu.close();
    clear();
    s.field_77b760 = 2;
    events.persist(config);
    fade(std::uint8_t(config.audio.music), false);
    // 0x494a50 returns one. The alternate resolution bypasses the log.
    if (config.resolution == 1) g.screen.field_4d8578 = 1;
    else if (config.depth == 1) record(menu.log, "DDSetMode(640,480,16). After options");
    else record(menu.log, "DDSetMode(640,480,8). After options");

    pal.restore(menu.app, g.memory, game.terrain, game.step.globals.mission_8574f8);
    s.field_4afbe0 = 3;
    s.field_77b760 = 2;
    menu.display.field_8564ec = std::uint32_t(std::int16_t(original_ticks));
    config.speed = s.field_507478 = 1;
}
}
