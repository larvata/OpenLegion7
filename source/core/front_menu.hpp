#pragma once
#include "menu.hpp"
#include "siege.hpp"

namespace legion {
// Calls out to the active sound device and the installation's profile.
// The volume sliders write the live level bytes before persisting them.
struct MenuActions {
    std::function<void()> centered_click;
    std::function<void(const AudioOptions&)> reopen;
    std::function<void(unsigned, std::uint8_t)> volume;
    std::function<void(std::uint8_t, unsigned)> ramp;
    std::function<void(const SiegeSettings&)> persist;
    std::function<bool()> media;
    std::uint8_t music{}, sound{};
    std::uint32_t cpu{}; // 0x4d85d4 and 0x4d85d8, MMX and CMOV
};

class SoundDialog {
public:
    SoundDialog(MenuSession&, MenuActions&, SiegeSettings&, std::int16_t terrain, bool playing);
    bool advance();
private:
    MenuSession& menu;
    MenuActions& events;
    SiegeSettings& settings;
    void set(std::int16_t id, std::int16_t value);
    std::int16_t get(std::int16_t id);
};

class FrontMenu {
public:
    FrontMenu(MenuSession&, MenuActions&, SiegeSettings&, SaveFiles&, std::uint32_t& language,
              std::int16_t terrain);
    bool advance();
    std::uint16_t side{}, mission{1}, slot{0xffff}, quit{}, result{0x141};
    Palette allegiance{};
private:
    MenuSession& menu;
    MenuActions& events;
    SiegeSettings& settings;
    SaveFiles& files;
    std::uint32_t& language;
    std::int16_t terrain;
    enum class Screen { main, side, media, load, options } screen{};
    std::optional<SoundDialog> sound;
    std::optional<SlotDialog> load;
    SpriteBank legion, chosen;
    std::array<std::uint32_t, 4> side_banks{};
    std::array<char, 5> version{'1','.','0','0'};
    std::array<char, 4> processor{};
    std::array<char, 16> insert{};
    bool loading{};
    unsigned transition{};
    void main_screen();
    void sides();
    bool choose_side();
    bool check_media(bool accepted = false);
};
}
