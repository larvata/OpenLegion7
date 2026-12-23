#include "front_menu.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
namespace {
void add_text(MenuSession& menu, int id, int type, int x, int y, int w, int h, unsigned n) {
    menu.add(id, type, x, y, w, h, menu.text.rows.at(n), 0x85ef60 + 80 * n);
}
}

// 0x475cd0 and 0x476010 also look up stale IDs in inactive controls.
void SoundDialog::set(std::int16_t id, std::int16_t value) {
    if (auto* r = menu.row(id)) {
        r->set16(0x14, value);
        menu.mark(id);
    }
}

std::int16_t SoundDialog::get(std::int16_t id) {
    if (auto* r = menu.row(id)) return r->i16(0x14);
    return 0;
}

// 0x40dce0. Several original setter calls have no registered control.
SoundDialog::SoundDialog(MenuSession& session, MenuActions& actions, SiegeSettings& config,
                         std::int16_t terrain, bool playing)
    : menu(session), events(actions), settings(config) {
    menu.begin(terrain);
    menu.reset(menu.display.field_8564ec);
    menu.clear();
    add_text(menu, 500, 4, 8, 120, 132, 22, 258);
    add_text(menu, 0, 7, 40, 160, 132, 22, 259);
    add_text(menu, 1, 7, 40, 187, 132, 22, 260);
    for (int i = 0; i < 2; ++i) {
        const auto id = std::int16_t(i + 6);
        add_text(menu, id, 1, 40, 268 + i * 27, 128, 16, 262 + i);
        auto* r = menu.row(id);
        r->set16(0x16, 0);
        r->set16(0x18, 128);
        menu.mark(id);
        set(id, i ? events.sound : events.music);
    }
    add_text(menu, 999, 0, -1, 440, 132, 22, 270);
    if (!playing) {
        set(12, 1);
        if (settings.resolution == 1) set(12, 0);
    }
    auto& audio = settings.audio;
    if (std::int32_t(audio.rate) <= 11000) {
        set(0, 2);
        audio.rate = 11000;
    } else if (audio.rate > 22050) {
        set(0, 0);
        audio.rate = 44000;
    } else {
        set(0, 1);
        audio.rate = 22050;
    }
    if (settings.detail >= 1 && settings.detail <= 3) set(10, 3 - settings.detail);
    set(11, settings.depth != 0);
    set(1, (audio.type & 2) != 0);
    set(2, (audio.type & 4) != 0);
    menu.mark(-1);
}

bool SoundDialog::advance() {
    const auto result = menu.update();
    const auto id = result == 1 || result == 2 ? menu.selected : -1;
    auto& audio = settings.audio;
    switch (id) {
    case 0:
        audio.rate = get(0) == 0 ? 44000 : get(0) == 1 ? 22050 : 11000;
        events.reopen(audio);
        break;
    case 1: case 2:
        audio.type = 1 | (get(1) ? 2 : 0) | (get(2) ? 4 : 0);
        events.reopen(audio);
        break;
    case 6:
        audio.music = events.music = std::uint8_t(get(6));
        events.volume(0, events.music);
        break;
    case 7:
        audio.sound = events.sound = std::uint8_t(get(7));
        events.volume(1, events.sound);
        break;
    case 10: settings.detail = get(10) == 0 ? 3 : get(10) == 2 ? 1 : 2; break;
    case 11: settings.depth = get(11) != 0; break;
    case 12: settings.resolution = get(12) == 0; break;
    case 16: settings.brightness = get(16); break;
    case 17: settings.brightness = 64; set(16, 64); break;
    }
    if (id != 999 && !menu.input.keys_71b3e0[1] && !menu.input.keys_71b3e0[0x1c]) return true;
    events.persist(settings);
    events.reopen(audio);
    menu.close();
    return false;
}

// 0x40d910. The initial 0x435580 clears the previous mission. The
// campaign caller constructs the next mission only after selection.
FrontMenu::FrontMenu(MenuSession& session, MenuActions& actions, SiegeSettings& config,
                     SaveFiles& slots, std::uint32_t& lang, std::int16_t map_terrain)
    : menu(session), events(actions), settings(config), files(slots), language(lang), terrain(map_terrain) {
    if (menu.display.back) menu.display.back->fill(0);
    main_screen();
}

void FrontMenu::main_screen() {
    screen = Screen::main;
    menu.begin(terrain);
    menu.reset(menu.display.field_8564ec);
    menu.clear();
    quit = 0;
    mission = 1;
    slot = 0xffff;
    result = 0x141;
    for (int i = 0; i < 5; ++i) {
        const int y = i == 4 ? 294 : 178 + i * 27;
        add_text(menu, i, 0, -1, y, 132, 22, i == 4 ? 256 : 250 + i);
    }
    if (!events.media()) {
        for (auto id : {0, 1}) {
            menu.row(id)->set16(0x10, 0);
            menu.mark(id);
        }
    }
    const auto w = text_width(menu.fonts, {reinterpret_cast<const std::uint8_t*>(version.data()), version.size()});
    menu.add(90, 4, 624 - w, 454, 70, 20, version, 0x4af628);
    if (events.cpu && events.cpu <= 3) {
        const char* name = events.cpu == 1 ? "MMX" : events.cpu == 2 ? "PRO" : "PII";
        std::copy_n(name, 4, processor.begin());
        menu.add(93, 4, 556, 430, 70, 20, processor, 0x4b6994 - 4 * events.cpu);
    }
    menu.mark(-1);
}

// 0x40d3a0. The row 401 label selects the mode in which 0x476aa0
// returns with the drawing surface locked for the two extra sprites.
void FrontMenu::sides() {
    screen = Screen::side;
    transition = 0;
    side = 0;
    // 0x40d3ae..0x40d3e2 reads the two BIMs before either palette.
    auto symbol = [&](SpriteBank& bank, const char* name, unsigned index) {
        const auto data = menu.load(name, side_banks[index]);
        bank.bytes.assign(data.begin(), data.end());
    };
    auto colors = [&](SpriteBank& bank, const char* name, unsigned index) {
        const auto col = menu.load(name, side_banks[index]);
        if (col.size() != 768) throw std::runtime_error("Invalid side palette at 0x40d3f5");
        for (unsigned i = 0; i < 256; ++i)
            bank.palette[i] = pack_rgb565(col[i*3], col[i*3+1], col[i*3+2]);
    };
    symbol(legion, "syml.bim", 0);
    symbol(chosen, "symc.bim", 1);
    colors(legion, "syml.col", 2);
    colors(chosen, "symc.col", 3);
    allegiance = legion.palette;
    menu.begin(terrain);
    menu.reset(menu.display.field_8564ec);
    menu.clear();
    add_text(menu, 0, 4, -1, 100, 132, 22, 401);
    menu.mark(-1);
}

bool FrontMenu::choose_side() {
    menu.update();
    constexpr int frames[] = {0, 0, 1, 2, 1, 0};
    const int frame = frames[transition];
    legion.draw(*menu.display.back, side == 0 ? frame : 0, 103, 183);
    chosen.draw(*menu.display.back, side == 1 ? frame : 0, 423, 183);
    menu.present();
    if (!transition) {
        auto& m = menu.input;
        auto x = std::int16_t(m.read_x(menu.poll));
        auto y = std::int16_t(m.read_y(menu.poll));
        const bool pressed = m.read_left(menu.poll);
        if (m.keys_71b3e0[1]) side = 999;
        else if (pressed && y >= 183 && y <= 297) {
            if (x >= 103 && x <= 217) side = 0;
            else if (x >= 423 && x <= 537) side = 1;
            else return true;
        } else return true;
    }
    if (transition == 1 && menu.click) menu.click();
    if (side != 999 && ++transition < 6) return true;
    menu.clear();
    menu.close();
    for (auto pointer : side_banks) menu.memory.release_address(pointer); // 0x40d7ac..0x40d7dc
    legion = {};
    chosen = {};
    if (side == 999) {
        side = 0;
        main_screen();
        return true;
    }
    if (events.centered_click) events.centered_click();
    return check_media();
}

// 0x40d7f0. It checks for anim01c.ws1 a second time before either path.
bool FrontMenu::check_media(bool accepted) {
    if (!accepted && !events.media()) {
        screen = Screen::media;
        menu.begin(terrain);
        menu.reset(menu.display.field_8564ec);
        menu.clear();
        std::copy_n("Insert CD ROM!", 15, insert.begin());
        menu.add(0, 4, -1, 180, 132, 22, insert, 0x4b6960);
        add_text(menu, 1, 0, -1, 220, 132, 22, 270);
        return true;
    }
    if (!loading) return false;
    screen = Screen::load;
    load.emplace(menu, files, false, terrain);
    return true;
}

bool FrontMenu::advance() {
    const auto& keys = menu.input.keys_71b3e0;
    switch (screen) {
    case Screen::side:
        return choose_side();
    case Screen::options:
        if (!sound->advance()) {
            sound.reset();
            main_screen();
        }
        return true;
    case Screen::media: {
        int id = menu.update() == 1 ? menu.selected : -1;
        if (keys[1]) id = 9;
        if (keys[0x1c]) id = 1;
        if (keys[0x19]) id = 8;
        if (id == -1) return true;
        menu.close();
        if (id == 1 || id == 8) return check_media(id == 8);
        main_screen();
        return true;
    }
    case Screen::load:
        if (load->advance()) return true;
        load->accept(slot, {});
        menu.close();
        load.reset();
        if (slot != 0xffff) return false;
        main_screen();
        return true;
    case Screen::main:
        break;
    }
    // 0x40db33..0x40dcd5. Enter is tested after Escape.
    int id = menu.update() == 1 ? menu.selected : -1;
    if (keys[1]) id = 4;
    if (keys[0x1c]) id = 0;
    if (menu.change_language(menu.app, keys, language, menu.text)) {
        menu.close();
        main_screen();
        return true;
    }
    if (id == -1) return true;
    menu.close();
    loading = id == 1;
    switch (id) {
    case 0:
        if (events.centered_click) events.centered_click();
        sides();
        return true;
    case 1: return check_media();
    case 2: throw std::runtime_error("Multiplayer is deferred at 0x40dc82");
    case 3:
        screen = Screen::options;
        sound.emplace(menu, events, settings, terrain, false);
        return true;
    case 4:
        quit = 1;
        return false;
    default: throw std::runtime_error("Unported menu choice at 0x40dc5d");
    }
}
}
