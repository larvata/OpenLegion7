#include "battle_cards.hpp"
#include "objects.hpp"
#include "panels.hpp"
#include <stdexcept>

namespace legion {
// 0x40f504 through the return from 0x467d80 at 0x40fbff.
void ObjectWorld::start_after_briefing(const std::filesystem::path& app, MissionStart& s,
                                       TableRandom& cursors, std::uint16_t flag_4aebe0,
                                       const MissionSettings& input, LoadingDisplay* display) {
    reset_after_briefing(s.reset, cursors, flag_4aebe0, display);
    const LoadingProgress progress{display, s.reset.progress_90a278};
    s.offsets.load(app, progress);
    s.field_6df0f8 = 1;
    s.field_7ffed0 = 0;
    s.field_80315e = s.field_507478;
    if (static_cast<std::int16_t>(s.field_803c40) > 1) {
        s.field_507478 = 1;
        s.field_80315e = 1;
        s.field_4afbe0 = 3;
    } else {
        s.field_4afbe0 = 3;
        s.field_507478 = 1;
        s.field_80315e = 1;
    }
    s.field_71b5f8 = input.field_507490;
    if (input.field_5474a0 == 1) s.field_71b5f8 = 0;

    progress(); // 0x40fa56

    // 0x40facd. Word and dword stores interleave in the original.
    s.field_7168ce = 0;
    s.field_71693e = 0;
    s.field_859528 = 0;
    s.field_85952a = 0;
    // 0x40faeb clears the count rebuilt by 0x421740, leaving
    // MAPCX, MAPCY, MAPCT and the prepared coordinate types intact.
    layers.coordinate_count = 0;
    s.field_716676 = 0;
    s.field_6dd270 = 0;
    s.field_7533c4 = 0;
    flag_6df3d4 = 0;
    s.field_83a3f2 = 0;
    s.field_4af678 = 0;
    s.field_668cce = 0;
    s.field_803160 = 3;
    s.field_852b14 = 0;
    s.field_762f62 = 0;
    s.field_85e776 = 0;
    s.field_773408 = 0;
    s.field_83a3f0 = 0;
    s.field_805a54 = 0;
    s.field_79fde4 = 0;
    s.field_83a402 = 798;
    s.field_6e5b38 = 178;
    s.field_804310 = 0xffff;
    s.field_83a400 = 0;
    s.field_7733b0 = 0;
    s.field_9d6300 = 0;
    s.field_77b762 = 0;
    s.field_8351d0 = 0;
    s.field_834fb0 = 0;
    s.field_716d64 = 0;
    s.field_7733fc = 0;
    s.field_7554b0 = 0;
    s.field_66d908 = 0;
    s.field_8042fc = 1;
    s.field_834f88 = input.field_507358;
    s.field_803c40 = input.field_4e7350;
    s.field_839330 = 1;
    s.field_83a344 = 0xffff;
    s.field_71b300 = 40;
    s.initialize_pool(input.difficulty, cursors.main);
}

// 0x40fbff..0x40ff3f
void ObjectWorld::clear_mission_records(MissionStart& s, LoadingDisplay* display) {
    s.field_4d857c = 0;
    if (display) display->advance(s.reset.progress_90a278);
    if (buildings.size() < 800 || units.size() < 180)
        throw std::runtime_error("Short mission tables at 0x40fc74");
    for (auto& building : buildings.first(800)) {
        building.set32(0, 0);
        building.set32(12, 0);
    }
    for (auto& unit : units.first(180)) {
        unit.set16(0, 0);
        unit.set16(0x65c, 0);
        unit.set16(0xd6, 0xffff);
        unit.set32(8, 0);
    }
    for (unsigned i = 0; i < s.field_716770.size(); ++i) {
        s.field_716770[i] = 0;
        s.field_835060[i] = 0;
    }
    for (auto& row : s.rows_6e75c0) row.set16(0, 0xffff);
    for (unsigned i = 0; i < s.grid_83a4d0.size(); ++i) {
        mission.grids.coordinate_types[i] = 0;
        s.grid_83a4d0[i] = 0;
    }
    if (display) display->advance(s.reset.progress_90a278);
    for (unsigned i = 0; i < s.grid_7f7e30.size(); ++i) {
        s.grid_7f7e30[i] = 0;
        s.grid_7fbe50[i] = 0;
        s.grid_78bdd0[i] = 0;
    }
    s.field_9098b0.fill(9999);
    if (display) display->advance(s.reset.progress_90a278);
}

// 0x4152b6..0x4156ca, single-player route. Clock values are the
// GetTickCount and CRT time(nullptr) results at 0x415586 and 0x415590.
void ObjectWorld::set_mission_variables(MissionStart& s, MissionGraphics& graphics,
                                        TableRandom& cursors, const MissionSettings& input,
                                        std::uint32_t field_719fa4, std::uint32_t tick_count,
                                        std::uint32_t epoch_seconds) {
    s.field_77b760 = 0;
    s.field_6dd17c = 0;
    graphics.palette.append_log("Setting Vars");
    auto& values = s.field_9e37c0;
    values[0] = 4;
    values[1] = 10;
    values[2] = 24;
    values[3] = 2;
    values[4] = 2;
    values[5] = 10;
    values[6] = 12;
    values[7] = 12;
    for (unsigned i = 8; i <= 11; ++i) values[i] = 4;
    values[13] = 4;
    values[14] = 12;
    values[20] = 2;
    values[50] = 8;
    values[99] = 6;
    values[101] = 30;
    values[127] = 12;
    for (auto& row : s.rows_6e75c0) row.set16(0, 0xffff);
    s.field_6df0f0 = 1;
    s.field_6df130 = s.field_6df132 = s.field_6df0f2 = 0;
    auto& next = graphics.palette.field_7ffe50;
    next = 0;
    const auto last = static_cast<std::int32_t>(graphics.tiles.last);
    for (unsigned x = 0; x < 128; ++x)
        for (unsigned y = 0; y < 128; ++y)
            s.grid_83e4e0.set16(2 * (128 * y + x), static_cast<std::uint16_t>(last));
    // Row 20 keeps the initial fill. The second band continues the counter.
    for (unsigned top : {0u, 21u}) {
        for (unsigned x = 0; x < 128; ++x) {
            for (unsigned y = top; y < top + 20; ++y) {
                s.grid_83e4e0.set16(2 * (128 * y + x), next);
                ++next;
                if (static_cast<std::int16_t>(next) > last)
                    next = static_cast<std::uint16_t>(last);
            }
        }
    }
    next = 0;
    if (static_cast<std::int16_t>(input.field_4e7350) <= 1 && field_719fa4 != 1) {
        s.field_668ccc = s.field_75ba10 = s.field_4aee00 = 1;
    } else {
        s.field_803c40 = input.field_4e7350;
        s.field_834f88 = input.field_507358;
        s.field_75ba10 = s.field_668ccc;
    }
    s.field_834f84 = (tick_count + epoch_seconds) & 0xfff;
    if (static_cast<std::int16_t>(s.field_803c40) > 1) {
        s.reset.field_4aede8 = 0;
        throw std::runtime_error("Unported 0x40c320 at 0x4155f0");
    }
    cursors.seed(s.field_834f84);
    if (buildings.size() < 800) throw std::runtime_error("Short building table at 0x415646");
    for (auto& building : buildings.first(800)) building.set32(0, 0);
    s.field_83a402 = 798;
    s.field_6e5b38 = 178;
    s.field_804310 = 0xffff;
    s.field_7fbe44 = 0xffffffff;
    s.field_75ba20.fill(0xffff);
}

// 0x4156cb. DIV at 0x415720 excludes the current word even at i == 1.
void ObjectWorld::shuffle_deck(TableCursor& main) {
    const unsigned passes = 99 + main.mask(15);
    for (unsigned pass = 0; pass < passes; ++pass) {
        for (unsigned i = 63; i > 0; --i) {
            const unsigned j = main.remainder(i);
            const auto saved = deck.u16(2 * i);
            deck.set16(2 * i, deck.u16(2 * j));
            deck.set16(2 * j, saved);
        }
    }
    field_4afadc = 0;
    field_4afad8 = 0;
}

// 0x415785..0x415d3d. Each hand occupies eight words, starting at row one.
ObjectWorld::DealScratch ObjectWorld::deal_cards(MissionStart& s, unsigned side,
                                                 unsigned mission_number, unsigned terrain,
                                                 std::uint32_t field_719fa4) {
    DealScratch scratch;
    const auto players = static_cast<std::int16_t>(s.field_803c40);
    const auto team_count = static_cast<std::int16_t>(s.field_834f88);
    const auto local = static_cast<std::int16_t>(s.field_668ccc);
    const bool campaign = players == 1 && field_719fa4 == 0;
    const unsigned preset = !campaign ? 0 :
        side == 0 && mission_number == 2 ? 1 :
        side == 0 && mission_number == 4 ? 2 :
        side == 1 && mission_number == 3 ? 3 : 0;
    auto hand = [&](int team, unsigned slot) -> std::uint16_t& {
        return s.field_75ba20.at(team * 8 + slot);
    };
    auto advance = [&] {
        if (++field_4afad8 >= 64) field_4afad8 = 0;
    };
    auto card_at = [&](unsigned index) {
        const auto card = deck.u16(index * 2);
        if (card >= 56) throw std::runtime_error("Invalid deck word at 0x4158b8");
        return card;
    };
    if (!preset) {
        for (unsigned slot = 0; slot < 3; ++slot) {
            for (int team = 1; team <= team_count; ++team) {
                if (campaign && side == 1 && mission_number == 2 && local == team) continue;
                auto& card = hand(team, slot);
                if (terrain == 3) {
                    if (team <= players) card = 24;
                    continue;
                }
                for (;;) {
                    const auto id = card_at(field_4afad8);
                    if (!tables.card_exclusions.u32(4 * id) &&
                        (!(tables.card_flags.bytes[12 * id] & 0x40) || team <= players))
                        break;
                    advance();
                }
                // 0x415905 repeats the exclusion test with a zero local.
                while (tables.card_exclusions.u32(4 * card_at(field_4afad8))) advance();
                card = card_at(field_4afad8);
                card = std::uint16_t(substitute_card(card, players));
                advance();
            }
        }
        for (int team = 1; team <= players; ++team) {
            auto& counts = scratch.counts;
            counts.fill(0);
            for (unsigned slot = 0; slot < 5; ++slot) {
                const auto card = hand(team, slot);
                if (card != 0xffff) ++counts.at(card);
            }
            scratch.candidate = 0;
            for (unsigned slot = 0; slot < 5; ++slot) {
                auto& card = hand(team, slot);
                if (card == 0xffff) continue;
                auto& count = counts.at(card);
                const auto limit = tables.card_limits.i16(2 * card);
                for (int tries = 0; tries < 20 && count > limit; ++tries) {
                    const auto other = card_at(scratch.candidate);
                    if (tables.card_limits.i16(2 * other) > counts[other]) {
                        // 0x415b00..0x415b0e writes the original count slot three times.
                        --count;
                        count = other;
                        ++count;
                    }
                    if (++scratch.candidate == 64) scratch.candidate = 0;
                }
                card = std::uint16_t(substitute_card(card, players));
            }
        }
    }
    field_4afadc = 0;
    if (preset) {
        field_4afadc = preset;
        for (unsigned slot = 0; slot < 3; ++slot)
            for (int team = 1; team <= team_count; ++team) hand(team, slot) = 0xffff;
        constexpr std::uint16_t hands[][5] = {
            {0, 4, 12, 34, 21}, {2, 28, 8, 14, 0}, {1, 22, 3, 4, 34}
        };
        for (unsigned slot = 0; slot < 5; ++slot) hand(local, slot) = hands[preset - 1][slot];
    }
    field_4afadc = 0;
    return scratch;
}

// 0x415d3e..0x415ea2. The two pointers are guest addresses of name buffers.
void ObjectWorld::set_team_defaults(MissionStart& s, std::int16_t difficulty, unsigned side,
                                    std::uint32_t field_719fa4) {
    flag_6df3d4 = 1;
    s.field_852b14 = 1;
    s.field_71b5e0.fill(0xffff);
    s.field_834f90 = 0;
    s.field_858514 = 0xffff;
    s.field_66d418 = 0xffff;
    s.field_78bd70 = 0xffff;
    s.field_6729b0 = 0;
    s.field_8464ee = 0;
    s.field_716674 = 0xffff;
    for (unsigned i = 0; i < 8; ++i) {
        s.field_803e60[i] = 0;
        s.field_803c50[i] = 0xffff;
        s.field_67fda0[i] = 0xffff;
        s.field_803170[i] = 0xffff;
        s.field_6cc860[i] = 0;
        s.field_7ffe90[i] = 0;
        s.field_668900[i] = s.field_8042fc;
        s.field_6e5c10[i] = 0xffff;
    }
    s.field_6ccad8 = 25000;
    s.difficulty_band = difficulty >= 7 ? 2 : difficulty <= 2 ? 0 : 1;
    s.field_ebp_24 = 1;
    if (s.field_803c40 == 1 && field_719fa4 == 0) {
        teams.set32(12, side ? 0x863b00 : 0x863ab0);
        teams.set32(16, side ? 0x863ab0 : 0x863b00);
        teams.bytes[1] = side ? 10 : 59;
        teams.bytes[2] = side ? 59 : 10;
    }
}

// 0x467d80. Addresses stored in the pool are 32-bit guest pointers.
void MissionStart::initialize_pool(std::int16_t difficulty, TableCursor& main) {
    field_87aa30 = 1;
    for (unsigned i = 0; i < rolls.size(); ++i) {
        field_666610[i] = 10;
        field_665660[i] = 0;
        field_8750d0[i] = 0;
        field_8781e0[i] = 0;
        field_8753d0[i] = static_cast<std::uint16_t>(10 * difficulty);
        field_6665f0[i] = 0;
        field_875160[i] = static_cast<std::uint16_t>(-field_8753d0[i]);
        field_5bb500[i] = (20 - difficulty) * 10 / 20;
        rolls[i].set32(0, 200 + main.remainder(100));
        rolls[i].set32(8, 10000 + main.remainder(20000));
        rolls[i].set32(4, 5 + main.remainder(5));
    }
    field_8750f0 = 0xffff;
    field_879cb0 = static_cast<std::uint16_t>(field_803c40 + 1);
    field_5bd156 = 0;
    for (auto& row : rows_666620) row.set32(8, 0); // 0x467e83 clears 0x666628

    head_665680 = 0x5bdbf0;
    for (unsigned i = 0; i < pool.size(); ++i) {
        auto& row = pool[i];
        row.set16(18, 0);
        row.set16(16, 0);
        row.set32(0, head_665680 + 100 * (i + 1));
        row.set32(4, 0);
        row.bytes[54] = 0;
        for (unsigned offset : {20u, 32u, 24u, 36u, 28u, 40u, 12u})
            row.set32(offset, 0);
        if (i + 1 == pool.size()) row.set32(0, 0);
    }
    for (auto& row : rows_5bbd40) {
        row.set16(0, 0);
        row.set16(4, 0);
        row.set16(2, 0);
        row.set32(16, 0);
        row.set32(12, 0);
        row.set32(8, 0);
        row.set32(28, 0xffffffff);
        row.set32(20, 0);
        row.set32(24, 0);
    }
}

// 0x46e387. The color recurrence visits Y first, then X. Edge shading
// traverses the array in storage order and observes earlier replacements.
void ObjectWorld::draw_radar_map(MissionStart& s, std::uint16_t terrain) {
    const auto& palette = tables.radar_colors;
    const auto ground = palette.u16(2 * terrain);
    const auto edge = palette.u16(32 + 2 * terrain);
    const auto shade = palette.u16(48 + 2 * terrain);
    auto tile = [&](int i) {
        return std::uint16_t(layers.t.at(2 * i) | (layers.t.at(2 * i + 1) << 8));
    };
    auto& colors = s.grid_7f7e30;
    auto seed = tile((0x774894 - 0x773450) / 2);
    for (int y = 0; y < 128; ++y) {
        for (int x = 0; x < 128; ++x) {
            const auto dst = 128 * x + y;
            const auto packed = mission.forward[dst];
            const int a = std::int16_t(packed >> 16), b = std::int16_t(packed);
            const int src = 128 * a + b;
            const auto land = layers.l.at(src);
            const auto t = tile(src);
            auto color = ground;
            s.grid_7fbe50[dst] = land ? layers.o[src] : 0;
            if (!land) {
                color = 182;
            } else {
                if ((terrain == 0 || terrain == 2) && t >= 2121 && t <= 2130)
                    color = (terrain == 0 ? 32 : 37) + (t & 3);
                if (std::int16_t(t) >= 3654 && a < 127 && b < 127 &&
                    tile(src + 128) >= 3654 && tile(src + 1) >= 3654)
                    color = edge;
            }
            if (land == 64) color = palette.u16(16 + 2 * terrain);
            if (color == ground)
                color += terrain == 2 ? seed & 1 : 3 - (seed & 3);
            colors[dst] = std::uint8_t(color);
            seed += t ^ (std::int16_t(color) - (x ^ y));
        }
    }
    for (int x = 1; x < 127; ++x) {
        for (int y = 1; y < 127; ++y) {
            const int i = x * 128 + y;
            if (colors[i] != 182) continue;
            if (colors[i + 128] > 190 || colors[i + 1] > 190 || colors[i + 129] > 190)
                colors[i] = std::uint8_t(edge);
            if (colors[i - 128] > 190 || colors[i - 1] > 190 || colors[i - 129] > 190)
                colors[i] = std::uint8_t(shade);
        }
    }
    s.field_668cce = 0;
}

// 0x416910..0x4169fd, after SetupMission.
void ObjectWorld::initialize_radar(MissionStart& s, MissionGraphics& graphics,
                                   const MissionSettings& input, const std::function<void()>& restore_slot) {
    if (input.field_5474a0 != 3) mission.variant = 0;
    if (restore_slot) restore_slot();
    graphics.palette.append_log("DrawRadarMap()");
    draw_radar_map(s, mission.terrain);
    if (mode_83e4d0 == 2) s.grid_85a760 = s.grid_6e0e80;
}

// 0x416c0f..0x416d81, normal return.
std::uint16_t ObjectWorld::finish_initialization(MissionStart& s, MissionGraphics& graphics,
                                                 const Record<16>& local_time, const std::function<void()>& restore_slot) {
    s.field_7533c6 = 0;
    field_6df3b0 = 0;
    s.field_6df138 = 0;
    s.field_5bbcda = 1;
    s.field_859580 = 0;
    s.time_a134e0 = local_time;
    s.field_6cc940.fill(0);
    s.field_75ba10 = s.field_668ccc;
    s.field_6682e0.fill(0);
    // 0x4948e0 returns immediately.
    s.field_7167e0 = s.field_6e5b3a = 0;
    s.field_75ed40 = 1;
    s.profile.field_8046e8 = static_cast<std::int32_t>(s.profile.field_8046f0) / 3;
    // 0x40c310 returns immediately.
    if (restore_slot) restore_slot();
    graphics.palette.append_log("InitGame() finished!");
    s.reset.field_4aede8 = 0;
    return 0;
}
}
