#pragma once
#include "game_text.hpp"
#include "menu_movies.hpp"
#include "mission_loop.hpp"
#include "mission_palette.hpp"
#include "objects.hpp"
#include "save_game.hpp"

namespace legion {
// Keep these globals across consecutive menus. In particular 0x475740
// leaves the input edges, animation phases and unused row bytes intact.
struct MenuSession : MenuControls {
    MenuSession(const std::filesystem::path&, GameText&, Random&, MissionInput&, MissionLoop&,
                LoadingDisplay&, GraphicMemory&);
    MenuSession(const MenuSession&) = delete;
    MenuSession& operator=(const MenuSession&) = delete;
    const std::filesystem::path app;
    GameText& text;
    Random& random;
    MissionInput& input;
    MissionLoop& log;
    LoadingDisplay& display;
    GraphicMemory& memory;
    MissionInput::Poll poll;
    std::function<void(unsigned)> sleep;
    std::function<void()> click;

    FontTables fonts;
    SpriteBank font, logo, vlogo, pointer;
    Palette hover{}, disabled{}, terrain_palette{}; // 0x5927b0
    GraphicHistory history{};
    Record<768> ops;
    std::optional<MenuMovies> movies;
    std::array<std::span<char>, 50> labels;
    Record<54> scan;
    Record<512> accepted;
    Record<256> original, scratch;
    std::array<std::array<char, 40>, 11> load_labels{};
    std::int32_t pen{};
    std::uint32_t blink{}, logo_frame{};
    std::uint16_t elapsed{}, previous{}, left{}, position{};
    std::int16_t under{}, selected{};
    std::uint8_t key{};

    std::span<std::uint8_t> load(std::string_view name, std::uint32_t& pointer);
    void begin(std::int16_t terrain);
    void clear();
    void close();
    void present();
    void flip();
    // 0x4758b0. 'address' names the source string from the caller.
    Record<960>* add(std::int16_t id, std::int16_t type, std::int16_t x, std::int16_t y,
                     std::int16_t w, std::int16_t h, std::span<char> label, std::uint32_t address);
    Record<960>* row(std::int16_t id);
    std::string_view label(std::int16_t id);
    std::int16_t update();

private:
    std::array<std::uint32_t, 9> banks{};
    void draw();
    std::int16_t edit(Record<960>& control);
    std::int16_t interact(std::int16_t x, std::int16_t y);
};

// 0x40e1d0 and 0x40e340. The caller owns the menu and invokes the file
// writer with the accepted label before closing it.
struct SlotDialog {
    MenuSession& menu;
    bool saving;
    std::array<bool, 11> opened{};
    std::array<std::array<char, 40>, 11> save_labels{};
    std::int16_t last{-1}, choice{-1};
    SlotDialog(MenuSession&, SaveFiles&, bool save, std::int16_t terrain);
    bool consume(std::int16_t result);
    bool advance() { return consume(menu.update()); }
    void accept(std::uint16_t& slot, const std::function<void(std::int16_t, std::string_view)>& save);
};
}
