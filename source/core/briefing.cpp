#include "briefing.hpp"
#include <algorithm>
#include <stdexcept>

legion::BriefingAssets legion::load_briefing_assets(const std::filesystem::path& app, Campaign side) {
    GraphicMemory memory;
    MissionPalette palette;
    return load_briefing_assets(app, side, memory, palette);
}

legion::BriefingAssets legion::load_briefing_assets(const std::filesystem::path& app, Campaign side,
                                                     GraphicMemory& memory, MissionPalette& palette) {
    BriefingAssets assets;
    assets.campaign = side;
    auto load = [&](const char* name) {
        return memory.bytes(palette.load_graphic(app, memory, false, name));
    };
    const auto font = load("newfont.bim");
    assets.font.bytes.assign(font.begin(), font.end());
    const auto col = load("newfont.col");
    if (col.size() != 768) throw std::runtime_error("Invalid NEWFONT.COL length");
    // 0x40e87b uses only the middle component. 0x497fa0 packs RGB565.
    auto tint = [side](unsigned v) -> std::uint16_t {
        return static_cast<std::uint16_t>(side == Campaign::good ? v << 5 : (v >> 1) << 11);
    };
    for (unsigned i = 0; i < 256; ++i) {
        const auto v = col[i * 3 + 1];
        assets.font.palette[i] = tint(v);
        assets.body[i] = tint((v >> 1) + (v >> 2));
        assets.highlight[i] = tint(v >> 1);
    }
    const auto crest = load(side == Campaign::good ? "leglog.bim" : "cholog.bim");
    assets.crest.bytes.assign(crest.begin(), crest.end());
    const auto colors = load(side == Campaign::good ? "leglog.col" : "cholog.col");
    if (colors.size() != 768) throw std::runtime_error("Invalid briefing crest palette");
    for (unsigned i = 0; i < 256; ++i)
        assets.crest.palette[i] = pack_rgb565(colors[3 * i], colors[3 * i + 1], colors[3 * i + 2]);

    assets.fonts = FontTables::load(app);
    return assets;
}

namespace {
// 0x494230, non-null palette branch with the briefing's offset of two.
int draw_text(legion::Frame& surface, const legion::BriefingAssets& assets,
              std::string_view text, const legion::Palette& colors, int x, int y) {
    return legion::draw_large_text(surface, assets.font, assets.fonts, text, colors, x, y, 2);
}
}

bool legion::BriefingText::advance(Frame& surface, const BriefingAssets& assets,
                                   const Briefing& lines) {
    const bool good = assets.campaign == Campaign::good;
    auto draw_crest = [&] {
        const int left = good ? 516 : 518;
        const int top = good ? 30 : 38;
        draw_gradient(surface, left, top, good ? 80 : 76, good ? 92 : 76, {}, {});
        assets.crest.draw(surface, static_cast<std::int16_t>(frame), left, top);
        frame = (frame + 1) & 63;
    };
    if (line > lines.size()) {
        if (!frame) return false;
        draw_crest();
        ++draws;
        return true;
    }
    const int x = good ? 20 : 55;
    const int y = line == 0 ? 80 : 120 + static_cast<int>(line - 1) * 20;
    const auto& colors = line == 0 ? assets.font.palette : assets.body;
    std::string_view text = heading;
    if (line != 0) {
        const auto& buffer = lines[line - 1];
        text = std::string_view(buffer.data(), std::find(buffer.begin(), buffer.end(), 0) - buffer.begin());
    }
    if (character < text.size()) {
        draw_crest();
        // 0x40edd4 temporarily terminates the prefix. Views leave the source intact.
        cursor = draw_text(surface, assets, text.substr(0, character), colors, x, y);
        cursor = draw_text(surface, assets, text.substr(character, 1), assets.highlight, cursor, y);
        ++character;
    } else {
        cursor = draw_text(surface, assets, text, colors, x, y);
        character = 0;
        ++line;
    }
    ++draws;
    return true;
}


// The closing WS1 is overlaid on every frame and once after 0x4790b0.
void legion::BriefingText::full_heading(Frame& surface, const BriefingAssets& assets) const {
    draw_text(surface, assets, heading, assets.font.palette, assets.campaign == Campaign::good ? 20 : 55, 80);
}

void legion::BriefingText::full_body(Frame& surface, const BriefingAssets& assets, const Briefing& lines) const {
    const bool good = assets.campaign == Campaign::good;
    for (int i = 0; i < 8; ++i) {
        const auto& row = lines[std::size_t(i)];
        const std::string_view text(row.data(), std::find(row.begin(), row.end(), 0) - row.begin());
        draw_text(surface, assets, text, assets.body, good ? 20 : 55, 120 + 20 * i);
    }
    const int left = good ? 516 : 518, top = good ? 30 : 38;
    draw_gradient(surface, left, top, good ? 80 : 76, good ? 92 : 76, {}, {});
    assets.crest.draw(surface, std::int16_t(frame), left, top);
}
