#include "objects.hpp"
#include "game_text.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
// 0x415ea3..0x4166c0. The loop visits both sentinel rows and all six team rows.
void ObjectWorld::initialize_teams(MissionStart& s, const GameText& text, TableCursor& main,
                                   std::int16_t map_difficulty, std::int16_t field_507480,
                                   std::uint16_t side, std::uint32_t field_719fa4) {
    auto& r = s.team_rows;
    const auto players = static_cast<std::int16_t>(s.field_803c40);
    const bool campaign = players == 1 && field_719fa4 == 0;
    for (int i = 0; i < 8; ++i) {
        // CRT sprintf("%s") leaves bytes after the terminator intact, including
        // the suffix of the first write when a shorter player name replaces it.
        auto write_name = [&](const auto& source) {
            const auto end = std::find(source.begin(), source.end(), 0);
            if (end == source.end()) throw std::runtime_error("Unterminated team name at 0x415f00");
            std::copy(source.begin(), end + 1, r.names[i].bytes.begin());
        };
        const unsigned offset = teams.u32(8 + 4 * i) - 0x85ef60;
        if (offset % 80 || offset / 80 >= text.rows.size())
            throw std::runtime_error("Unknown team name pointer at 0x415ef0");
        write_name(text.rows[offset / 80]);
        if (players > 1 && i > 0 && i <= players) write_name(r.player_names[i].bytes);
        if (field_719fa4 == 1 && i == 1) write_name(r.player_names[i].bytes);

        r.field_835260[i] = 0;
        r.field_7f7e00[i] = 0;
        r.field_70db60[i] = campaign && i == 2 && s.field_834f88 == 2 ? 5 : 0;
        r.field_6dd2a0[i] = 0;
        r.field_719f90[i] = 0;
        r.field_6dd180[i] = 0;
        r.field_8046d0[i] = 0;
        r.field_66d8f0[i] = 0;
        r.field_7534c0[i] = 1;
        const auto rolled = static_cast<std::int16_t>(map_difficulty + int(main.mask(3)) + 1);
        const int level = std::min<int>(rolled, 10);
        r.field_66d3b0[i] = level;
        r.field_7fbe30[i] = 128 + int(main.mask(31)) - level - level / 2 - 2 * map_difficulty;
        r.field_7f7df0[i] = 2 * main.mask(31) - i;
        r.field_834a00[i] = 25000;
        r.field_716d70[i] = 0xffff;
        r.field_716640[i] = 0xffff;
        r.field_716660[i] = 0xffff;
        r.field_70d860[i] = 0xffff;
        r.field_804320[i] = 0;
        r.field_834fa0[i] = 0;
        r.field_7533d0[i] = 0;
        r.field_7533e0[i] = 0;
        r.field_804700[i] = 0;
        r.field_85e7d0[i] = 0;
        r.field_71b330[i] = 0;
        r.field_803180[i] = 0;
        r.field_70db20[i] = 0;
        r.field_716d50[i] = 0;
        r.field_672d60[i] = 0;
        r.field_7ffe60[i] = 0;
        r.field_77b490[i] = 0;
        if (i >= 1 && i <= 6) {
            const auto draw = main.mask(7);
            if ((draw == 2 || draw == 3) && s.field_ebp_24 > 0) {
                r.field_6df3c0[i] = 2;
                --s.field_ebp_24;
            } else if (draw == 5 && s.difficulty_band > 0) {
                r.field_6df3c0[i] = 1;
                --s.difficulty_band;
            } else {
                r.field_6df3c0[i] = 0;
            }
        }
        if (campaign) r.field_6df140[i] = i <= players ? side : 1 - side;
        if (i > players && field_507480 > 0) {
            r.field_834a00[i] += 2000;
            r.field_834a00[i] += 2000 * level;
            if (map_difficulty > 5) r.field_834a00[i] += 1000 * (map_difficulty - 5);
        }
        for (int j = 0; j < 8; ++j) {
            // 0x41629a consumes a draw even when 0x4162d8 overrides the result.
            auto value = static_cast<std::int16_t>(level - 2 * map_difficulty + int(main.mask(3)));
            if (j <= players) value = static_cast<std::int16_t>(map_difficulty + level / 2 + 1);
            r.field_753440[8 * i + j] = std::clamp<int>(value, 0, 10);
        }
        r.field_70db50[i] = 0;
        r.field_8030f0[i] = 0xffff;
        r.field_803100[i] = 0xffff;
        r.field_859720[i] = 0;
    }

    // 0x416348. Eight rows of ten draws precede the five parallel 8x80 tables.
    for (auto& value : r.field_83a410) value = main.mask(255);
    for (unsigned i = 0; i < 640; ++i) {
        r.field_6724b0[i] = 0;
        r.field_834a80[i] = 0;
        r.field_6683f0[i] = 0;
        r.field_754fb0[i] = 0;
        r.field_852b20[i] = 0xffff;
    }
    r.field_66ccf2 = 0;
    r.field_6df700 = 0xffff;
    r.field_6df702 = 0xffff;
    r.field_66cda4 = 0xffff;
    r.field_66cda6 = 0xffff;
    r.field_835150 = 2;
    r.field_66ccf4 = 43;
    r.field_6dd208 = 0;
    s.field_7168ce = 57;
    s.field_71693e = 58;
    s.field_859528 = 57;
    s.field_85952a = 58;
    r.field_6df160.fill(0xffff);
    for (unsigned i = 0; i < 12; ++i) {
        r.field_67fde0[i] = 0;
        for (unsigned j = 0; j < 40; ++j) r.field_66cdd0[40 * i + j] = 0xffff;
        for (unsigned j = 0; j < 8; ++j) r.field_6cc880[12 * j + i] = 0;
    }
    for (unsigned i = 0; i < 8; ++i) {
        r.field_66cd30[i] = 2;
        r.field_6dd280[i] = 43;
        r.field_6dd2c0[i] = 0;
        r.field_7ffec0[i] = 57;
        r.field_7ffeb0[i] = 58;
        r.field_66cd90[i] = 0;
        r.field_668cd0[i] = 0;
        r.field_7733c0[i] = 0xffff;
        r.field_7733e0[i] = 0xffff;
        r.field_67fe00[i] = 0;
        r.field_6dd240[i] = 0;
    }
    // 0x4165d3 touches only the first ten columns and each record's first word.
    for (unsigned i = 0; i < 10; ++i) {
        for (unsigned j = 0; j < 6; ++j) r.field_853050[j * 40 + i] = 0;
        for (unsigned j = 0; j < 6; ++j) r.field_6df3e0[j * 50 + i] = 0;
        r.field_75baa0[i].set16(0, 0);
    }
    s.field_6ccad8 += 500 * map_difficulty;
    for (int i = 1; i <= players; ++i) r.field_834a00.at(i) = s.field_6ccad8;
    if (players == 1) {
        s.field_75ba10 = 1;
        s.field_668ccc = 1;
    }
}
}
