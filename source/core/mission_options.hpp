#pragma once
#include "front_menu.hpp"
#include "mission_step.hpp"

namespace legion {
// 0x41c8ef and 0x43f7f0. One call to advance for each 0x476aa0,
// including the input drain before the menu accepts a selection.
class MissionOptions {
public:
    struct Game {
        MissionStart& state;
        MissionStep& step;
        MissionGraphics& graphics;
        std::int16_t terrain;
        std::uint32_t mode;
        std::function<void(std::int16_t, std::string_view)> save;
    };
    MissionOptions(MenuSession&, MenuActions&, SiegeSettings&, SaveFiles&, Game);
    bool advance();
private:
    MenuSession& menu;
    MenuActions& events;
    SiegeSettings& config;
    SaveFiles& files;
    Game game;
    std::uint16_t original_ticks;
    bool draining{};
    std::optional<SlotDialog> slots;
    std::optional<SoundDialog> sound;
    void fade(std::uint8_t level, bool wait = true);
    void clear();
    void begin();
    void finish();
};
}
