#pragma once
#include "front_menu.hpp"
#include "music_playback.hpp"

namespace legion {
// Initialization at 0x450de0 and device transitions through the menu handoff.
struct FrontStartup {
    static SiegeSettings initialize(const std::filesystem::path&, CampaignState&, std::uint32_t tick,
                                    const std::function<void(unsigned)>& sleep);
    MenuSession& menu;
    MenuActions& actions;
    SiegeSettings& settings;
    std::function<std::uint32_t()> ticks;
    enum class Audio { initial_device, intro, finish_intro, reopen_device, title, menu, fade, close };
    std::function<void(Audio)> audio;
    CampaignMusic enter();
    CampaignMusic enter_menu();
    void leave(bool quit);
    void credits();

    void intro();
private:
    void wait();
};
}
