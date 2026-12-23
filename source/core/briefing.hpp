#pragma once
#include "mission.hpp"
#include "draw_list.hpp"
#include "game_text.hpp"
#include "sprite.hpp"
#include "mission_palette.hpp"
#include <string_view>

namespace legion {
struct BriefingAssets {
    Campaign campaign;
    SpriteBank font, crest;
    Palette body{}, highlight{};
    FontTables fonts;
};

BriefingAssets load_briefing_assets(const std::filesystem::path& app, Campaign side);
BriefingAssets load_briefing_assets(const std::filesystem::path& app, Campaign side,
                                    GraphicMemory& memory, MissionPalette& palette);

// Heading and body at 0x40eac4. Start on the caller's existing surface and
// advance one character or line completion per call.
struct BriefingText {
    explicit BriefingText(const GameText& text, std::int16_t mission)
        : heading(text.mission_heading(mission)) {}
    std::string heading;
    unsigned line = 0;
    unsigned character = 0;
    unsigned frame = 0;
    unsigned draws = 0;
    int cursor = 0;

    bool advance(Frame& surface, const BriefingAssets& assets, const Briefing& lines);
    void full_heading(Frame&, const BriefingAssets&) const;
    void full_body(Frame&, const BriefingAssets&, const Briefing&) const;
};
}
