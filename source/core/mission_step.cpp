#include "battle_cards.hpp"
#include "mission_step.hpp"
#include "player_controls.hpp"
#include "unit_update.hpp"
#include "fixed.hpp"
#include "music_playback.hpp"
#include "crt_format.hpp"
#include "fire.hpp"
#include <algorithm>
#include <cstdio>
#include <optional>
#include <stdexcept>
#include <string>

namespace legion {
namespace {
template<unsigned Size>
unsigned slot(const Record<Size>&, std::int32_t byte_offset) {
    if (byte_offset < 0 || unsigned(byte_offset) + 4 > Size)
        throw std::runtime_error("Frame table index outside the modelled table");
    return unsigned(byte_offset);
}

void record(MissionLoop& loop, const char* text) {
    std::size_t length = 0;
    while (text[length]) ++length;
    loop.record({reinterpret_cast<const std::uint8_t*>(text), length + 1});
}

} // namespace

// 0x4011a0. Only the single-player path is ported.
void mark_frame(MissionStart& s) {
    auto& c = s.commands;
    if (s.field_803c40 != 1) throw std::runtime_error("Unported multiplayer frame send at 0x4011e1");
    const std::int32_t index = (std::int16_t(s.field_668ccc) + std::int16_t(c.field_83a3f6) * 8) * 4;
    c.field_a54c00.set32(slot(c.field_a54c00, index), 1);
    c.field_a539f0.set32(slot(c.field_a539f0, index), 0xffffffff);
}

namespace {
// 0x401d30, the frame wait.
void begin_frame(MissionStart& s, const ObjectWorld& world, const TableRandom& cursors,
                 MissionStep& step, StepEvents& events) {
    auto& c = s.commands;
    // 0x4aea58 is only ever cleared, by 0x4010d0 at mission start.
    if (c.field_4aea58) throw std::runtime_error("Unported debug frame log at 0x401d45");
    const auto frame = std::int16_t(c.field_67fd94);
    // 0x401de3 hashes the state on every 32nd frame.
    const auto checksum = frame & 0x1f ? 0
        : state_checksum(step.checksum, s, world, cursors.main, step.globals);
    c.field_a55e00.set32(slot(c.field_a55e00, frame * 4), checksum);

    const auto players = std::int32_t(std::int16_t(s.field_803c40));
    const auto local = std::int32_t(std::int16_t(s.field_668ccc));
    const auto use = std::int32_t(std::int16_t(c.field_83a3f6));
    const auto start = events.ticks();
    std::int32_t countdown = 0, polls = 0, missing = 0;
    for (;;) {
        if (++polls >= 20) {
            auto elapsed = std::int32_t(events.ticks() - start);
            if (elapsed < 0) elapsed = -elapsed;
            if (elapsed > 40000) {
                missing = 999;
                break;
            }
            polls = 0;
            throw std::runtime_error("Unported input batch at 0x401e4a");
        }
        missing = 0;
        for (std::int32_t player = 1; player <= players; ++player) {
            if (player == local) continue;
            if (s.reset.counters_40f5f6[8].at(player)) continue;
            if (c.field_a54c00.u32(slot(c.field_a54c00, use * 32 + 4 * player))) continue;
            missing = player;
        }
        if (missing && !countdown) {
            countdown = 0x41;
            c.field_a239d8 = std::uint32_t(missing);
            c.field_a239dc = std::uint32_t(use);
            c.field_a239d4 = 0;
            if (local == missing) throw std::runtime_error("Unported message at 0x405060");
        }
        if (countdown > 0) --countdown;
        if (!missing) break;
        mark_frame(s);
    }
    if (missing) throw std::runtime_error("Unported message at 0x405060");

    for (std::int32_t player = 1; player <= players; ++player)
        c.field_a54c00.set32(slot(c.field_a54c00, use * 32 + 4 * player), 0);
    for (std::int32_t player = 1; player <= players; ++player)
        for (unsigned row = 0; row < 48; ++row)
            c.field_a239f0.set32(slot(c.field_a239f0, use * 0x600 + 4 * player + row * 32), 0);

    step.frame_4ad440 = -1;
    for (std::int32_t player = 1; player <= players; ++player) {
        if (player == local) continue;
        const auto own = c.field_a55e00.u32(slot(c.field_a55e00, use * 4));
        const auto theirs = c.field_a56010.u32(slot(c.field_a56010, (player + use * 8) * 4));
        if (theirs != own) {
            step.frame_4ad440 = use;
            step.crc_a239e8 = own;
            step.crc_a54bf4 = theirs;
        }
    }
}
}

namespace {
bool prepare_player(StepContext&);
}

void run_step(StepContext& context, std::uint32_t draw) {
    const bool update = step_to_player(context, draw);
    finish_step(context, update);
}

bool step_to_player(StepContext& context, std::uint32_t draw) {
    begin_step(context);
    economy_pass(context);
    alert_pass(context);
    input_pass(context);
    message_pass(context);
    scroll_map(context);
    radar_pass(context);
    objective_pass(context);
    update_pass(context);
    draw_pass(context, draw);
    panel_pass(context);
    return !context.palette.field_7ffe50 && prepare_player(context);
}

// 0x417076..0x417214. A minimized window can outlast a focus change.
void wait_for_display(MissionStart& s, MissionStep& step, MissionLoop& loop, LoadingDisplay& display,
                      MissionPalette& palette, StepEvents& events, std::int16_t terrain) {
    while (!step.active_4aea54 || step.inactive_4aea50) {
        display.inhibit_9e2570 = 1;
        events.sleep(0);
    }
    if (display.inhibit_9e2570 != 1) return;
    if (!step.app || !step.graphics_memory) throw std::runtime_error("Missing palette at 0x4170a2");
    palette.restore(*step.app, *step.graphics_memory, terrain, step.globals.mission_8574f8);
    s.field_4afbe0 = 3;
    s.field_507478 = 1;
    loop.baseline = events.ticks();
    s.field_6df0f8 = 1;
    step.field_71b5f4 = 1;
    display.inhibit_9e2570 = 0;
    display.field_8564ec = 0;
}

void begin_step(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    step.key_operand = loop.step_stack;
    display.update_cursor(); // 0x416fec
    s.field_6df0f8 = std::uint16_t(s.field_4afbe0);
    step.field_71b5f4 = display.field_8564ec;
    display.field_8564ec = 0;
    step.field_4b5664 = 0;
    s.commands.field_90a26c = 3;
    step.lights_9e0c10[0].set32(0, 0xffffffff);
    --step.field_4afbe8;
    // 0x41703e counts down positive effect delays by the frame time.
    for (std::int32_t i = 0; i < std::int16_t(sounds.count); ++i) {
        auto& delay = s.field_6cc940.at(unsigned(i));
        if (std::int32_t(delay) <= 0) continue;
        delay -= std::uint32_t(std::int32_t(std::int16_t(s.field_6df0f8)));
        if (std::int32_t(delay) < 0) delay = 0;
    }
    wait_for_display(s, step, loop, display, palette, events, world.mission.terrain);

    mark_frame(s); // 0x417214
    record(loop, "UpDateQBuffers().");
    record(loop, "UnQBlit().");
    record(loop, "UnQPlot().");
    step.field_a820e4 = 0;
    step.field_a820dc = 1;
    mark_frame(s);
    record(loop, "BeginCurrentFrame().");
    begin_frame(s, world, cursors, step, events); // 0x417319
}

// 0x41731e..0x41781c
void economy_pass(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& p = s.profile;
    auto& rows = s.team_rows;
    auto& kills = s.reset.counters_40f5c0[2];  // 0x994980
    auto& income = s.reset.counters_40f5c0[4]; // 0x9094e0
    auto& message = step.message;
    const auto players = std::int32_t(std::int16_t(s.field_803c40));
    const auto local = std::int32_t(std::int16_t(s.field_668ccc));
    p.field_8046e8 += std::uint32_t(std::int32_t(std::int16_t(s.field_6df0f8)));
    if (std::int32_t(p.field_8046e8) <= std::int32_t(p.field_8046f0)) return;
    p.field_8046e8 -= p.field_8046f0;

    auto row = [&](unsigned index) {
        if (index >= text.rows.size()) throw std::runtime_error("Game text row outside the table");
        const auto& r = text.rows[index];
        return std::span(reinterpret_cast<const std::uint8_t*>(r.data()), r.size());
    };
    for (std::int32_t team = 0; team < 8; ++team) {
        auto allotment = (rows.field_835260[team] * 4 + 20) * 375;
        if (std::int32_t(rows.field_834a00[team]) >= 50000) allotment = 0;
        // 0x417397: rows above the player count are paid; human rows only
        // under a positive tech level.
        if (std::int32_t(p.tech_level) > 0 || team > players) {
            rows.field_834a00[team] += allotment;
            income[team] += allotment;
            if (local == team) {
                const auto format = row(0);
                const CrtArg args[]{allotment, kills[team]};
                crt_sprintf(message.scratch_4dc128.bytes,
                            {reinterpret_cast<const char*>(format.data()), crt_strlen(format)}, args);
                const auto power_up = row(278);
                // 0x4173ed: a showing power-up message is kept.
                if (s.field_83a3f0 != 1 ||
                    !crt_strncmp(message.scratch_4dc128.bytes, power_up, 8) ||
                    crt_strncmp(message.text_66d1a0.bytes, power_up, 8)) {
                    s.field_83a3f0 = 1;
                    message.timer_834f80 = 0;
                    const auto length = crt_strlen(message.scratch_4dc128.bytes);
                    std::copy_n(message.scratch_4dc128.bytes.begin(), length + 1,
                                message.text_66d1a0.bytes.begin());
                    message.length_8350e0 = std::uint16_t(length);
                    message.duration_859526 = std::uint16_t(length * 2 + 400);
                }
            }
        }
        step.ebp_10 = std::max(0, std::int32_t(15u - kills[team]));
        kills[team] = 0;
    }

    // 0x4174a2: cards are dealt on every second allotment.
    ++world.field_4afadc;
    const bool campaign = players == 1 && options.mode == 0;
    const auto mission = step.globals.mission_8574f8;
    if (options.side == 0 && mission == 2 && campaign) world.field_4afadc = 0;
    if (options.side == 0 && mission == 4 && campaign) world.field_4afadc = 0;
    if (options.side == 1 && mission == 3 && campaign) world.field_4afadc = 0;
    if (world.field_4afadc != 2 || world.mission.terrain == 3) return;
    world.field_4afadc = 0;

    auto card_at = [&](std::uint32_t index) {
        const auto card = std::int32_t(world.deck.i16(2 * index));
        if (card < 0 || card >= 56) throw std::runtime_error("Invalid deck word at 0x4175f0");
        return card;
    };
    auto minimum = [&](std::int32_t card) { return std::int32_t(world.tables.card_exclusions.u32(4 * unsigned(card))); };
    auto limit = [&](std::int32_t card) { return std::int32_t(world.tables.card_limits.i16(2 * unsigned(card))); };
    auto hand = [&](std::int32_t team, unsigned slot) -> std::uint16_t& {
        return s.field_75ba20.at(unsigned(team) * 8 + slot);
    };
    auto advance = [&] {
        if (std::int32_t(++world.field_4afad8) >= 64) world.field_4afad8 = 0;
    };
    const auto teams = std::int32_t(std::int16_t(s.field_834f88));
    for (std::int32_t team = 1; team <= teams; ++team) {
        if (options.side == 1 && mission == 2 && local == team && options.mode == 0 && players == 1)
            continue;
        // 0x4175ca fills the first empty slot only.
        for (unsigned slot = 0; slot < 5; ++slot) {
            auto& card = hand(team, slot);
            if (card != 0xffff) continue;
            const auto tech = std::int32_t(rows.field_835260[unsigned(team)]);
            if (minimum(card_at(world.field_4afad8)) > tech) {
                do advance();
                while (minimum(card_at(world.field_4afad8)) > tech);
            }
            card = std::uint16_t(card_at(world.field_4afad8));
            card = std::uint16_t(substitute_card(card, players));
            advance();
            break;
        }
    }

    // 0x4176e9 thins duplicates beyond each card's limit.
    for (std::int32_t team = 1; team <= teams; ++team) {
        std::array<std::int32_t, 80> counts{}; // EBP-0x228
        auto count = [&](std::int32_t card) -> std::int32_t& {
            if (card < 0 || card >= 80) throw std::runtime_error("Card count outside EBP-0x228");
            return counts[unsigned(card)];
        };
        for (unsigned slot = 0; slot < 5; ++slot)
            if (hand(team, slot) != 0xffff) ++count(std::int16_t(hand(team, slot)));
        std::uint32_t candidate = 0; // EBP-0x4
        step.key_operand = 0;
        step.ebp_14 = 0; // 0x4177fd after the last of the five slots
        for (unsigned slot = 0; slot < 5; ++slot) {
            step.ebp_10 = 0;
            auto& card = hand(team, slot);
            if (card == 0xffff) continue;
            const auto id = std::int32_t(std::int16_t(card));
            const auto most = limit(id);
            for (int tries = 0; most < count(id);) {
                step.ebp_10 = ++tries;
                const auto other = card_at(candidate);
                // 0x417795 overwrites the count of the held card; the hand is unchanged.
                if (limit(other) > count(other)) count(id) = other + 1;
                if (++candidate >= 64) candidate = 0;
                step.key_operand = std::int32_t(candidate);
                if (tries >= 50) break;
            }
            if (players == 1) {
                if (card == 15) card = 4;
                if (card == 17) card = 32;
                if (card == 18) card = 3;
                if (card == 15) card = 4;
            }
        }
    }
}

constexpr std::uint32_t game_text_base = 0x85ef60; // GameText row 0

std::span<const std::uint8_t> text_row(const GameText& text, unsigned index) {
    if (index >= text.rows.size()) throw std::runtime_error("Game text row outside the table");
    const auto& r = text.rows[index];
    return {reinterpret_cast<const std::uint8_t*>(r.data()), r.size()};
}

std::string_view format_row(const GameText& text, unsigned index) {
    const auto row = text_row(text, index);
    return {reinterpret_cast<const char*>(row.data()), crt_strlen(row)};
}

// Name pointer at 0x4bb7cc + 0x204 * type. Foundation uses a literal
// at 0x4b9e3c instead of GameText row 84.
CrtArg building_name(const GameText& text, std::uint32_t type) {
    static constexpr std::array<std::uint8_t, 11> foundation{'F', 'o', 'u', 'n', 'd', 'a', 't', 'i', 'o', 'n', 0};
    if (type == 1) return CrtArg(std::span<const std::uint8_t>(foundation));
    if (type < 23) return CrtArg(text_row(text, 83 + type));
    if (type == 23) return CrtArg::null_pointer();
    throw std::runtime_error("Building type outside 0x4bb7cc");
}

// 0x46f640, and 0x46f720 when the caller supplies a frequency.
void play_sample(StepContext& c, unsigned index, std::uint8_t level, std::uint32_t frequency) {
    if (!c.step.sound_4d85a0 || c.step.sound_4c4620 != 1) return;
    c.world.audio.play_handle(c.samples.at(index), c.sounds.channels.at(index), level, frequency,
                              frequency == 0xffffffff ? 64 : 32);
}

void alert_pass(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& a = step.alerts;
    if (--a.field_773400 < 0) a.field_773400 = 0;
    if (a.field_7ffee0 > 0) --a.field_7ffee0;
    if (a.field_773400 > 150 && !a.field_7ffee0) {
        if (step.sound_4d85a0 && step.sound_4c4620 == 1)
            world.audio.play_handle(a.sample_85964c, a.field_71a08c, 64); // 0x417866
        a.field_773400 = 0;
        a.field_7ffee0 = 3000;
    }

    const auto teams = std::int32_t(std::int16_t(s.field_834f88));
    for (std::int32_t team = 1; team <= teams; ++team) {
        auto& level = a.field_719fb0.at(unsigned(team));
        auto& cooldown = a.field_859560.at(unsigned(team));
        if (--level < 0) level = 0;
        if (cooldown > 0) --cooldown;
        if (level <= 150 || cooldown) continue;
        // 0x4178fb: rows 1 to 4 by bits 1-2 of 0x6df3b0, with the rank
        // string from the pointer table at 0x4baf08 (rows 205 to 210).
        const auto rank = s.team_rows.field_835260[unsigned(team)];
        static constexpr std::array<std::uint32_t, 12> ranks{
            205, 206, 207, 208, 209, 210, 210, 210, 0, 0, 0, 0};
        if (rank >= ranks.size()) throw std::runtime_error("Rank pointer outside 0x4baf08");
        const auto name = std::span<const std::uint8_t>(s.team_rows.names.at(unsigned(team)).bytes);
        const CrtArg args[]{ranks[rank] ? CrtArg(text_row(text, ranks[rank])) : CrtArg::null_pointer(),
                            CrtArg(name)};
        crt_sprintf(a.scratch_90a9d0.bytes, format_row(text, 1 + ((world.field_6df3b0 & 6) >> 1)), args);
        // 0x417971 copies with strcpy, then cuts the line at 45 bytes.
        const auto length = crt_strlen(a.scratch_90a9d0.bytes);
        const auto line = (a.write_92ab58 << 8) & 0xffffffff;
        if (line + length + 1 > a.ring_90a5c0.bytes.size() || line + 0x2e > a.ring_90a5c0.bytes.size())
            throw std::runtime_error("Report line outside 0x90a5c0");
        std::copy_n(a.scratch_90a9d0.bytes.begin(), length + 1, a.ring_90a5c0.bytes.begin() + line);
        a.ring_90a5c0.bytes[line + 0x2d] = 0;
        a.write_92ab58 = (a.write_92ab58 + 1) & 3;
        if (a.write_92ab58 == a.read_9d5a44) a.read_9d5a44 = (a.read_9d5a44 + 1) & 3;
        level = 0;
        cooldown = 3000;
        a.text_909500 = game_text_base + 80 * (236 + (world.field_6df3b0 & 3)); // 0x4afbf0
    }

    mark_frame(s); // 0x417a23
    a.field_7733f8 += std::uint32_t(std::int32_t(std::int16_t(s.field_6df0f8)));
    if (a.field_8464ec && a.field_7733f8 > 3600 && std::int16_t(a.field_8464ec) < 900) {
        a.field_8464ec = 0;
        a.field_7733f8 = 0;
    }

    // 0x417a66 seeds the flame's bottom row (0x8528f0) from 0x8042d0, then
    // jitters bytes 14 to 19 of 0x8042d0 within 250..255.
    auto& colours = s.reset.field_8042d0;
    std::copy(colours.bytes.begin(), colours.bytes.end(), step.fire_852510.bytes.begin() + 992);
    for (unsigned i = 14; i < 20; ++i) {
        auto value = std::int32_t(colours.bytes[i]) + std::int32_t(cursors.effects.mask(3)) - 1;
        if (value < 250) value = 250;
        if (value > 255) value = 255;
        colours.bytes[i] = std::uint8_t(value);
    }
}

void input_pass(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    animate_fire(step.fire_852510.bytes, 32, 32, cursors.effects); // 0x417aeb
    for (unsigned i = 0; i < 1024; ++i)
        step.fire_716940.bytes[i] = s.offsets.lookup_9d5ef0.bytes[step.fire_852510.bytes[i]];

    // REP MOVSD ends at 0x852910, then DEC DI runs to zero.
    step.visible_edi = 0x850000;
    step.visible_ebx = step.fire_852510.bytes.back(); // XOR EBX then MOV BL at 0x417b04
    // 0x417b15 counts down a full redraw. 0x4948e0 is a bare RET.
    if (s.field_77b760) {
        record(loop, "TotalRedraw!.");
        if (s.field_77b760 == 2 && display.back) display.back->fill(0); // 0x493060
        if (!--s.field_77b760) {
            world.flag_6df3d4 = 1;
            s.field_803160 = 3;
            s.field_83a3f2 = 1;
            s.field_83a400 = 3;
            s.field_7733b0 = 3;
        }
    }

    record(loop, "Getting input.");
    auto& m = s.input;
    m.previous_key_763390 = m.field_67fdbc;
    m.previous_left = m.left;
    m.previous_right_8056c0 = m.right;
    m.previous_x = m.x;
    m.previous_y = m.y;
    auto poll = [&] { events.poll(); };
    m.x = m.read_x(poll);
    m.y = m.read_y(poll);
    m.left = m.read_left(poll);
    m.right = m.read_right(poll);
    m.pressed = m.left && !m.previous_left;
    m.field_716632 = m.modifier_shift();
    m.field_803154 = m.modifier_control();

    // 0x417ca4 takes the first held key other than shift and control.
    if (std::int16_t(m.field_67fdbc) != -5) step.key_operand = std::int16_t(m.field_67fdbc);
    m.field_67fdbc = 0xffff;
    for (unsigned code = 0; code < 256; ++code) {
        if (code == 0x2a || code == 0x1d || code == 0x36 || code == 0x9d) continue;
        if (m.keys_71b3e0[code]) {
            m.field_67fdbc = std::uint16_t(code);
            break;
        }
    }
    // A repeated key reads as -5.
    if (!step.key_operand) throw std::runtime_error("Unwritten EBP-4 read at 0x417d05");
    if (std::int16_t(m.field_67fdbc) == *step.key_operand) m.field_67fdbc = 0xfffb;
    if (s.field_834fb0) {
        m.field_70e354 = m.field_67fdbc;
        m.field_67fdbc = 0xffff;
    }
}

namespace {
// Handlers of 0x445930's jump table (0x4461ec, 0x4461a8) for message types 1..101.
std::uint32_t message_handler(std::uint8_t type) {
    switch (type) {
    case 1: return 0x4459f8;
    case 2: return 0x445a2a;
    case 3: case 4: return 0x4460ea;
    case 5: return 0x445af4;
    case 6: return 0x445b1f;
    case 7: return 0x445b65;
    case 8: return 0x445bab;
    case 9: return 0x445bd0;
    case 10: return 0x445c1a;
    case 11: return 0x445c3f;
    case 13: return 0x445cdc;
    case 14: return 0x445d11;
    case 20: return 0x445d83;
    case 50: return 0x445da4;
    case 99: return 0x445dd8;
    case 101: return 0x445fff;
    default: return 0x4459e6; // logs "NetError: Unknown Packet Type." through 0x405060
    }
}

// 0x424c20 during the simulation, including the command 2 branch.
std::uint16_t create_unit_in_step(StepContext& c, std::uint16_t type, std::int16_t team,
                                  std::int16_t x, std::int16_t y, std::int32_t cost) {
    return c.world.create_unit(c.s, type, team, x, y, cost, c.options.mode, c.text, &c);
}

// 0x445930 runs the received messages of turn 0x83a3f6. Each entry at
// 0x79fdf0 + 44 * (64 * turn + i) holds a type byte, a player byte and a
// team word. Players and teams are visited in order, so the entries run
// in that order rather than in queue order.
void vehicle_orders(StepContext& context, std::int16_t unit, std::int16_t order, std::int16_t a, std::int16_t b,
                    std::int16_t x, std::int16_t y);

void queue_order(StepContext& context, std::int16_t unit, std::int16_t order, std::int16_t a, std::int16_t b,
                 std::int16_t x, std::int16_t y);

// ObjectWorld keeps its own copies of 0x804310, the camera
// 0x7168ce/0x71693e and the view 0x85e76a/0x85e768/0x80315c/0x7166a4.
// Copy them in for the original routines it ports and write the high
// index back afterwards.
class ObjectView {
public:
    ObjectView(MissionStart& start, ObjectWorld& objects, const MissionScreen& screen)
        : s(start), world(objects) {
        world.last = std::int16_t(s.field_804310);
        world.camera_x = std::int16_t(s.field_7168ce);
        world.camera_y = std::int16_t(s.field_71693e);
        world.origin_x = std::int16_t(screen.field_85e76a);
        world.origin_y = std::int16_t(screen.field_85e768);
        world.width = std::int16_t(screen.field_80315c);
        world.height = std::int16_t(screen.field_7166a4);
    }
    ~ObjectView() { s.field_804310 = std::uint16_t(world.last); }
    ObjectView(const ObjectView&) = delete;
    ObjectView& operator=(const ObjectView&) = delete;

private:
    MissionStart& s;
    ObjectWorld& world;
};

void post_message(MissionStart&, MessageLine&, const GameText&, std::span<const std::uint8_t>, std::int16_t);
void add_report(StepContext&, std::span<const std::uint8_t>);

// 0x445dd8. The incoming turn runs with 0x71667c clear. Both destruction
// routines can change the last occupied index while the loop is running.
void receive_status(StepContext& context, int action, int team, int quit) {
    auto& s = context.s;
    auto& step = context.step;
    auto& w = context.world;
    auto leave = [&] {
        s.field_6e5a60 = 0;
        step.field_835034 = 0xffff;
        step.field_4b95e8 = 321;
    };
    if (action == 1) {
        step.field_4b95e4 = 0;
        leave();
    }
    if (action != 2 && action != 3) return;
    ObjectView view(s, w, context.screen);
    for (int i = 0; i <= std::int16_t(s.field_6e5b38); ++i) {
        if (std::size_t(i) >= w.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x445e2b");
        const auto& u = w.units[i];
        if (u.i16(0) && u.i16(0xc) && u.i16(0) == team) destroy_unit(context, std::int16_t(i));
    }
    for (int i = 0; i <= std::int16_t(s.field_83a402); ++i) {
        if (std::size_t(i) >= w.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x445e6b");
        const auto& b = w.buildings[i];
        if (b.i32(0) && b.i32(8) && b.i32(0) == team) destroy_building(context, std::int16_t(i));
    }
    s.team_rows.field_804700.at(team) = 0;
    s.team_rows.field_85e7d0.at(team) = 0;
    if (action != 3) return;
    auto& timers = s.reset.counters_40f5f6[8];
    if (!timers.at(team)) {
        ++timers[team];
        const CrtArg args[]{CrtArg(s.team_rows.names.at(team).bytes)};
        crt_sprintf(step.scratch_4dbd28.bytes, "(%s has quit.)", args);
        post_message(s, step.message, context.text, step.scratch_4dbd28.bytes, 800);
    }
    if (quit && (s.field_4aee00 != 1 || std::int32_t(timers.at(s.field_668ccc)) > 5)) leave();
}

} // namespace

void execute_messages(StepContext& context) {
    auto& s = context.s;
    auto& c = s.commands;
    auto& queue = c.field_79fdf0;
    s.reset.field_71667c = 0;
    auto count = [&] { return std::int32_t(std::int16_t(c.field_66d910.u16(2 * unsigned(std::int16_t(c.field_83a3f6))))); };
    if (std::int16_t(s.field_803c40) >= 1) {
        for (std::int32_t player = 1; player <= std::int16_t(s.field_803c40); ++player)
            for (std::int32_t team = 0; team < 8; ++team)
                for (std::int32_t i = 0; i < count(); ++i) {
                    const std::int32_t index = 44 * (std::int16_t(c.field_83a3f6) * 64 + i);
                    if (index < 0 || unsigned(index) + 44 > queue.bytes.size())
                        throw std::runtime_error("Message index outside the modelled queue at 0x445999");
                    auto* entry = queue.bytes.data() + index;
                    if (entry[1] != player || std::int16_t(entry[2] | entry[3] << 8) != team) continue;
                    if (!entry[0] || entry[0] == 0x7f) continue;
                    const auto handler = message_handler(entry[0]);
                    const auto word = [&](unsigned at) { return std::int16_t(entry[at] | entry[at + 1] << 8); };
                    if (handler == 0x445b1f) {
                        // Type 6: VehicleOrders(unit +0xe, order +4, a +6, b +8, x +0xa, y +0xc).
                        if (word(0xe) != -1)
                            vehicle_orders(context, word(0xe), word(4), word(6), word(8), word(0xa), word(0xc));
                    } else if (handler == 0x445a2a) {
                        // Type 2 (command 2 of 0x424c20): the reserved row to 0x4b5650;
                        // team 0x2707 becomes a power-up object (0x429de0), type 0x29a
                        // sets 0x9d5a20, any other unit is created with the sender's
                        // cash and 0x4b5bb0..0x4b5bb8.
                        s.field_4b5650 = word(0x1a);
                        const auto team = word(6);
                        auto dword = [&](unsigned at) {
                            return std::uint32_t(entry[at] | entry[at + 1] << 8 | entry[at + 2] << 16 | std::uint32_t(entry[at + 3]) << 24);
                        };
                        if (team == 0x2707) {
                            ObjectView view(s, context.world, context.screen);
                            context.world.create(0x1b, 1, word(8), word(0xa), -1, word(4));
                        } else if (word(4) == 0x29a) {
                            context.world.field_9d5a20.at(std::size_t(team)) = 1;
                        } else {
                            // 0x445a80: the sender's cash and 0x4b5bb0.. then 0x424c20 (0x71667c
                            // is 0 here, so it creates the unit at once).
                            if (team > 0 && team <= 6) s.team_rows.field_834a00[std::size_t(team)] = dword(0x10);
                            s.field_4b5bb0 = word(0x14);
                            s.field_4b5bb4 = word(0x16);
                            s.field_4b5bb8 = std::uint32_t(std::int32_t(word(0x18)));
                            context.world.create_unit(s, std::uint16_t(word(4)), team, word(8), word(0xa),
                                                      std::int32_t(dword(0xc)), context.options.mode, context.text, &context);
                            s.field_4b5bb0 = -1;
                            s.field_4b5bb4 = -1;
                            s.field_4b5bb8 = 0;
                        }
                    } else if (handler == 0x4459f8) {
                        // Type 1: the slot to 0x4b5654, then 0x421d40(type, team, x, y).
                        s.field_4b5654 = word(0xc);
                        order_building(context, word(4), word(6), word(8), word(0xa));
                    } else if (handler == 0x445af4) {
                        // Type 5: BuildingOrders(building, order, time, type, flag).
                        building_orders(context, word(4), word(6), word(8), word(0xa), word(0xc));
                    } else if (handler == 0x445b65) {
                        // Type 7: 0x423f70 with the same fields.
                        if (word(0xe) != -1)
                            queue_order(context, word(0xe), word(4), word(6), word(8), word(0xa), word(0xc));
                    } else if (handler == 0x445bab || handler == 0x445bd0 || handler == 0x445c1a) {
                        const auto id = word(4);
                        if (unsigned(id) >= context.world.buildings.size())
                            throw std::runtime_error("Building outside 0x805df0 at 0x445bab");
                        auto& b = context.world.buildings[id];
                        b.set32(handler == 0x445bab ? 0x5c : 0x68, std::uint32_t(std::int32_t(word(6))));
                        if (handler == 0x445bd0 && !word(6)) b.set32(0xa4, 0xffffffff);
                    } else if (handler == 0x445c3f) {
                        ObjectView view(s, context.world, context.screen);
                        if (word(4) >= 900 && word(6) != -1) {
                            const int team = word(6) >> 12, slot = word(4) >> 12;
                            apply_card(context, word(6) & 0xfff, (word(4) & 0xfff) - 900, team);
                            std::fill_n(entry + 4, 4, 0xff);
                            s.field_75ba20.at(team * 8 + slot) = 0xffff;
                        }
                        if (word(4) != -1) destroy_building(context, word(4));
                        if (word(6) != -1) destroy_unit(context, word(6));
                    } else if (handler == 0x445cdc) {
                        if (word(6) != -1) set_unit_state(context, word(6), word(4));
                    } else if (handler == 0x445d11) {
                        // Type 14 runs the damage routine for its side effects before
                        // overwriting the result with the sender's predicted health.
                        ObjectView view(s, context.world, context.screen);
                        auto value = [&](int offset) {
                            return std::uint16_t(word(offset)) | (std::uint32_t(word(offset + 2)) << 16);
                        };
                        receive_damage(context, word(4), word(6), value(8), value(12));
                    } else if (handler == 0x445d83) {
                        s.field_4afbe0 = 3;
                        s.field_507478 = s.field_80315e = 1;
                    } else if (handler == 0x445da4) {
                        if (word(4) == 1 || word(8) == 1) s.field_6e5b38 = std::uint16_t(word(6));
                    } else if (handler == 0x445dd8) {
                        receive_status(context, word(4), word(6), word(8));
                    } else if (handler == 0x445fff) {
                        const auto& name = s.team_rows.names.at(entry[33]);
                        const CrtArg args[]{CrtArg(name.bytes), CrtArg(std::span(entry + 4, 40))};
                        auto& line = context.step.scratch_4dbd28.bytes;
                        crt_sprintf(line, "%s:%s", args);
                        line[50] = 0;
                        post_status(s, line, 500);
                        add_report(context, line);
                    } else if (handler != 0x4460ea)
                        throw std::runtime_error("Unported message type " + std::to_string(entry[0])
                                                 + " at 0x" + [&] {
                                                       char text[16];
                                                       std::snprintf(text, sizeof text, "%x", handler);
                                                       return std::string(text);
                                                   }());
                    entry[0] = 0;
                    entry[1] = 0xc8;
                }
    }
    c.field_66d910.set16(2 * unsigned(std::int16_t(c.field_83a3f6)), 0);
    if (std::int16_t(s.field_803c40) <= 1) c.field_83a3f6 = 0;
    c.field_9d63b0.set32(4 * unsigned(std::int16_t(c.field_83a3f6)), 0);
    if (std::int16_t(s.field_803c40) > 1) c.field_83a3f6 = (c.field_83a3f6 + 1) & 0x7f;
}

void message_pass(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    s.field_7168ce = s.field_859528;
    s.field_71693e = s.field_85952a;
    record(loop, "ExecMessageQueue().");
    s.reset.field_71667c = 0;
    record(loop, "ExecMessageQueue().");
    execute_messages(context);
    mark_frame(s);
    s.reset.field_71667c = 1;

    // 0x417dce. Action 1 writes only its first word. The other actions
    // include the local team and a flag. No handler reads bytes 6..37.
    auto status = [&](unsigned action, bool timeout = false) {
        auto& order = step.status_order;
        order.set16(0, std::uint16_t(action));
        if (action != 1) {
            order.set16(2, s.field_668ccc);
            order.set16(4, s.field_4aee00 == 1);
        }
        const auto before = s.commands.field_66ccf0;
        push_command(s.commands, order, 99, "Command ring outside 0x671a20 at 0x417e36");
        if (before != s.commands.field_66ccf0) {
            // 0x417e2a, 0x417ef4 and 0x417fb0 use EBX for the offset.
            // The timeout copy at 0x41809a only writes BL.
            if (!timeout) step.visible_ebx = before * 21u;
            step.visible_ebx = (step.visible_ebx & ~255u) | order.bytes.back();
        }
    };
    if (std::int16_t(s.field_803c40) > 1 || options.mode == 1) {
        if (s.field_9e2d84 == 1 && step.field_4b56f8 > 480) status(1);
        if (s.field_9e2d84 == 0xffffffff && step.field_4b56f8 <= 30 && step.field_4b56f8 > 0) status(2);
        if (s.reset.counters_40f5f6[8].at(s.field_668ccc)) status(3);
    }

    // 0x418003 runs the local team's time-out counter 0x90a210 once started.
    auto& c = s.commands;
    auto& counter = s.reset.counters_40f5f6.at(9).at(std::size_t(std::int16_t(s.field_668ccc)));
    if (std::int32_t(counter) > 0) {
        counter += c.field_90a26c;
        if (std::int32_t(counter) > 0x6270) {
            counter = 0x6270;
            // Message 99/2 removes the team at 0x445e1b. The queue holds 64
            // entries of 42 bytes; nothing is posted when the write index
            // plus two equals the read index.
            status(2, true);
        }
    }
    record(loop, "ScrollMap().");
}

void scroll_map(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, v, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& m = s.input;
    auto& keys = m.keys_71b3e0;
    // A scroll sets 0x4b570c, which 0x41d1ff clears after presenting, so
    // only the first ScrollMap of a frame moves the view.
    std::int16_t edge = 2, key = 1; // ECX and EDX
    if (loop.field_4b570c == 1) edge = key = 0;
    auto x = [&] { return std::int16_t(s.field_859528); };
    auto y = [&] { return std::int16_t(s.field_85952a); };
    auto width = std::int16_t(v.field_80315c), height = std::int16_t(v.field_7166a4);
    auto moved = [&] {
        world.flag_6df3d4 = 1;
        loop.field_4b570c = 1;
    };
    auto lower = [](std::uint16_t& value, std::int16_t by) {
        value = std::uint16_t(value - by);
        if (std::int16_t(value) < 0) value = 0;
    };
    auto raise = [](std::uint16_t& value, std::int16_t by, std::int16_t extent) {
        value = std::uint16_t(value + by);
        if (128 - extent < std::int16_t(value)) value = std::uint16_t(128 - extent);
    };

    // 0x41d76a: following a unit stops when it is gone or not the local team's.
    auto follow = s.field_668cce;
    if (follow == 1) {
        if (std::int16_t(s.field_78bd70) == -1) {
            s.field_83a3f2 = 1;
            follow = 0;
        } else {
            if (s.field_78bd70 >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x41d76a");
            const auto& unit = world.units[s.field_78bd70];
            const auto team = unit.u16(0);
            if (!team && !unit.u16(0xc)) {
                s.field_83a3f2 = 1;
                follow = 0;
            }
            s.field_668cce = follow;
            if (team != s.field_668ccc) {
                s.field_83a3f2 = 1;
                follow = 0;
            }
        }
    }
    const auto pressed = m.field_67fdbc, previous = m.previous_key_763390;
    s.field_668cce = follow;
    if (pressed == 0x17 && previous != 0x17 && world.mission.terrain != 3) {
        s.field_668cce = follow == 2 ? 0 : 2;
        s.field_83a3f2 = 1;
        keys[0x17] = 0;
    }
    if (pressed == 0xf && previous != 0xf) {
        keys[0xf] = 0;
        world.flag_6df3d4 = 1;
        v.field_71a2d8 = v.field_71a2d8 == 0;
        s.field_83a3f2 = 1;
    }

    // 0x41d861: arrow keys.
    if (keys[0xc8]) {
        lower(s.field_85952a, key);
        moved();
    }
    if (keys[0xd0]) {
        raise(s.field_85952a, key, height);
        moved();
    }
    if (keys[0xcb]) {
        lower(s.field_859528, key);
        moved();
    }
    if (keys[0xcd]) {
        raise(s.field_859528, key, width);
        moved();
    }

    // 0x41d94f: the radar centres the view on a click or a drag.
    auto centre = [&](std::uint32_t packed) {
        s.field_859528 = std::uint16_t(std::int16_t(packed >> 16) - width / 2);
        s.field_85952a = std::uint16_t(std::int16_t(packed) - height / 2);
        if (128 - width < x()) s.field_859528 = std::uint16_t(128 - width);
        if (128 - height < y()) s.field_85952a = std::uint16_t(128 - height);
        if (x() < 0) s.field_859528 = 0;
        if (y() < 0) s.field_85952a = 0;
        world.flag_6df3d4 = 1;
        s.field_85e776 = 1;
    };
    auto radar = [&] {
        const auto dx = std::int32_t(std::int16_t(m.x)) - std::int16_t(v.field_66cdc8);
        const auto dy = std::int32_t(std::int16_t(m.y)) - std::int16_t(v.field_66d194);
        const auto index = dx * 128 + dy;
        if (index < 0 || std::size_t(index) >= world.mission.forward.size())
            throw std::runtime_error("Radar index outside 0x7633a0 at 0x41dafd");
        return world.mission.forward[std::size_t(index)];
    };
    bool drag = true;
    if (v.field_71a2d8) {
        const auto dx = std::int32_t(std::int16_t(m.x)) - std::int16_t(v.field_66cdc8);
        const auto dy = std::int32_t(std::int16_t(m.y)) - std::int16_t(v.field_66d194);
        if (dx >= 0 && dy >= 0 && dx < 128 && dy < 128) {
            if (!m.left) drag = false;
            else if (!m.previous_left && !s.field_77b762) centre(radar());
        }
    }
    if (drag && m.left && s.field_85e776 && !s.field_77b762 && v.field_71a2d8) {
        centre(radar());
        m.left = 0;
        m.previous_left = 0;
        m.pressed = 0;
    }

    // 0x41dbc8: the screen edges.
    if (!m.x) {
        lower(s.field_859528, edge);
        moved();
    }
    if (!m.y) {
        lower(s.field_85952a, edge);
        moved();
    }
    if (std::int16_t(v.field_85e774) - 1 <= std::int16_t(m.y)) {
        raise(s.field_85952a, edge, height);
        moved();
    }
    if (std::int16_t(v.field_762f60) - 1 <= std::int16_t(m.x)) {
        raise(s.field_859528, edge, width);
        moved();
    }
    if (!m.left) s.field_85e776 = 0;

    // 0x41dcdb: Home jumps to 0x6df700 and remembers the view; End returns.
    auto& rows = s.team_rows;
    if (pressed == 0xc7 && std::int16_t(rows.field_6df700) != -1) {
        const auto dx = std::int32_t(x()) - std::int16_t(rows.field_6df700);
        const auto dy = std::int32_t(y()) - std::int16_t(rows.field_6df702);
        if (dx * dx + dy * dy > 500) rows.field_66cda4 = 0xffff;
        if (std::int16_t(rows.field_66cda4) == -1) {
            rows.field_66cda4 = s.field_859528;
            rows.field_66cda6 = s.field_85952a;
        }
        s.field_859528 = std::uint16_t(rows.field_6df700 - 7);
        s.field_85952a = std::uint16_t(rows.field_6df702 - 6);
        if (x() < 0) s.field_859528 = 0;
        if (y() < 0) s.field_85952a = 0;
        if (!(128 - width > x())) s.field_859528 = std::uint16_t(0x7f - width);
        if (!(128 - height > y())) s.field_85952a = std::uint16_t(0x7f - height);
        world.flag_6df3d4 = 1;
    }
    if (pressed == 0xcf && std::int16_t(rows.field_66cda4) != -1) {
        world.flag_6df3d4 = 1;
        s.field_859528 = rows.field_66cda4;
        rows.field_66cda4 = 0xffff;
        s.field_85952a = rows.field_66cda6;
    }

    // 0x41de31 queues the map at the position copied before the scroll.
    s.field_852b14 = 0;
    const bool redraw = world.flag_6df3d4 != 0;
    queue.map(std::uint32_t(tiles.bank), 0x773450, std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e));
    if (redraw) world.flag_6df3d4 = 0;
    s.field_852b14 = 1;
}

namespace {
void enter(MissionLoop& loop, const char* text) {
    std::size_t length = 0;
    while (text[length]) ++length;
    loop.enter({reinterpret_cast<const std::uint8_t*>(text), length + 1});
}

} // namespace

// 0x41e0e0 redraws the radar into 0x6e0e80 (all cells) and 0x85a760
// (as the player sees it) when 0x83a3f2 is positive. A fault inside
// reaches the SEH handler at 0x41e8c7, which is not ported.
void redraw_radar(MissionStart& s, ObjectWorld& world, MissionLoop& loop, const MissionPalette& palette) {
    enter(loop, "ReDrawRadar()");
    const auto& visible = world.mission.grids.grid_66da10;
    const auto& marks = world.tables.radar_unit_marks;
    auto& all = s.grid_6e0e80;
    auto& seen = s.grid_85a760;
    auto rand = [&] { return std::int16_t(world.random.draw()); };
    const bool jammed = std::int32_t(s.field_4af678) > 0;
    if (std::int16_t(s.field_83a3f2) > 0) {
        if (s.field_668cce == 1 && std::int16_t(s.field_78bd70) == -1) s.field_668cce = 0;
        if (s.field_668cce == 1) {
            // Ten pixels per radar cell around the followed unit.
            if (s.field_78bd70 >= world.units.size())
                throw std::runtime_error("Invalid followed unit at 0x41e0e0");
            const auto& followed = world.units[s.field_78bd70];
            const auto cx = std::int16_t(std::int32_t(followed.u32(0x18)) >> 16);
            const auto cy = std::int16_t(std::int32_t(followed.u32(0x1c)) >> 16);
            const auto ox = std::int16_t(cx - 0x280), oy = std::int16_t(cy - 0x280);
            for (std::int16_t i = 0; i < 128; ++i)
                for (std::int16_t j = 0; j < 128; ++j) {
                    auto a = std::int16_t((i * 10 + oy) >> 5);
                    auto b = std::int16_t((j * 10 + ox) >> 5);
                    if (jammed) {
                        a = std::int16_t(((rand() & 7) + a) & 0x7f);
                        b = std::int16_t(((rand() & 7) + b) & 0x7f);
                    }
                    std::uint8_t colour = 0x8c;
                    if (b >= 0 && b < 128 && a >= 0 && a < 128) {
                        const auto kind = s.grid_8352f0[std::size_t(b * 128 + a)];
                        colour = kind > 5 ? 0x4d : !kind ? 0x53 : kind == 3 ? 0x25 : 0x9f;
                    }
                    all[std::size_t(i * 128 + j)] = seen[std::size_t(i * 128 + j)] = colour;
                }
            for (std::int32_t k = 0; k <= std::int16_t(s.field_6e5b38); ++k) {
                const auto& unit = world.units[std::size_t(k)];
                if (!unit.u16(0) || !unit.u16(0xc)) continue;
                auto ux = std::int16_t(std::int32_t(unit.u32(0x18)) >> 16);
                auto uy = std::int16_t(std::int32_t(unit.u32(0x1c)) >> 16);
                if (world.mode_83e4d0 != 2) {
                    const auto index = std::int32_t(std::int16_t(uy) >> 5) + 4 * std::int32_t(std::int16_t(ux & 0xffe0));
                    if (index < 0 || std::size_t(index) >= visible.size())
                        throw std::runtime_error("Visibility index outside 0x66da10 at 0x41e381");
                    if (!(visible[std::size_t(index)] & 1)) continue;
                }
                if (jammed) {
                    uy = std::int16_t(((rand() & 7) + uy) & 0x7f);
                    ux = std::int16_t(((rand() & 7) + ux) & 0x7f);
                }
                ux = std::int16_t(ux - cx);
                uy = std::int16_t(uy - cy);
                if (ux < -0x280 || ux >= 0x280 || uy < -0x280 || uy >= 0x280) continue;
                ux = std::int16_t(ux / 10 + 63);
                uy = std::int16_t(uy / 10 + 63);
                ux = std::clamp<std::int16_t>(ux, 0, 0x7f);
                uy = std::clamp<std::int16_t>(uy, 0, 0x7f);
                const auto divisor = std::int32_t(std::int16_t(unit.u16(0x14)));
                const auto speed = std::int32_t(unit.u32(0x10) << 3) >> 16;
                if (!divisor) throw std::runtime_error("Unported divide fault at 0x41e479");
                const auto eighth = speed / divisor;
                const bool own = unit.u16(0) == s.field_668ccc;
                for (std::int16_t dx = 0; dx < 3; ++dx)
                    for (std::int16_t dy = 0; dy < 3; ++dy) {
                        const auto shape = marks.bytes[std::size_t((own ? 16 : 32) + 3 * dy + dx)];
                        if (ux + dx >= 128 || uy + dy >= 128 || !shape) continue;
                        if (eighth < 0 || eighth >= 16)
                            throw std::runtime_error("Speed colour outside 0x4b5b10 at 0x41e50b");
                        const auto colour = marks.bytes[std::size_t(eighth)];
                        const auto cell = std::size_t((uy + dy) * 128 + ux + dx);
                        all[cell] = seen[cell] = colour;
                    }
            }
        } else {
            if (s.field_668cce != 0 && s.field_668cce != 2)
                throw std::runtime_error("Stale radar colour for mode " + std::to_string(s.field_668cce) + " at 0x41e72a");
            std::uint16_t colour = 0; // EBP-0x1a
            for (std::int16_t r = 0; r < 128; ++r)
                for (std::int16_t c = 0; c < 128; ++c) {
                    const auto packed = world.mission.forward[std::size_t(c * 128 + r)];
                    const auto hi = std::int32_t(std::int16_t(packed >> 16));
                    const auto lo = std::int32_t(packed & 0xfff);
                    auto sight = [&] {
                        const auto index = hi * 128 + lo;
                        if (index < 0 || std::size_t(index) >= visible.size())
                            throw std::runtime_error("Visibility index outside 0x66da10 at 0x41e687");
                        return visible[std::size_t(index)];
                    };
                    const auto cell = std::size_t(r * 128 + c);
                    if (s.field_668cce == 2) {
                        // 0x41e5ee sums the other teams' influence.
                        std::uint16_t sum = 0;
                        for (std::int16_t team = 1; team <= 6; ++team) {
                            if (team == std::int16_t(s.field_668ccc)) continue;
                            const auto index = ((std::int16_t(c / 2) + team * 64) << 6) + std::int16_t(r / 2);
                            sum = std::uint16_t(sum + s.field_78fde0.u16(2 * unsigned(index)));
                        }
                        if (std::int16_t(sum) > 18) sum = 18;
                        colour = std::uint16_t(19 - sum);
                        all[cell] = std::uint8_t(colour);
                        seen[cell] = (sight() & 1) || world.mode_83e4d0 == 2 ? std::uint8_t(colour) : 0x9f;
                        continue;
                    }
                    const auto source = std::size_t(c * 128 + r);
                    const std::uint16_t base = s.grid_7f7e30[source];
                    colour = base;
                    if (const auto mark = s.grid_78bdd0[source]; mark && (sight() & 1)) {
                        if (mark >= world.teams.bytes.size())
                            throw std::runtime_error("Mark colour outside 0x4b0ca0 at 0x41e70a");
                        colour = world.teams.bytes[mark];
                    }
                    if (world.mode_83e4d0 == 2) colour = base;
                    all[cell] = std::uint8_t(colour);
                    const auto v = sight();
                    if ((v & 1) && v != 5) seen[cell] = std::uint8_t(colour);
                    else if (!v) seen[cell] = 0x9f;
                    else seen[cell] = palette.shades[55].bytes[colour & 0xff]; // 0x759fd0
                    if (world.mode_83e4d0 == 2) seen[cell] = std::uint8_t(colour);
                }
            if (jammed) {
                // 0x41e7c1 copies each row, rotated, onto a random row through 0xaa2820.
                for (std::int16_t row = 0; row < 128; ++row) {
                    const auto target = std::int16_t(rand() & 0x7f);
                    const auto shift = std::int16_t(rand() & 0x3f);
                    for (std::int16_t col = 0; col < 128; ++col)
                        seen[std::size_t(target * 128 + col)] =
                            s.field_aa2820.bytes[seen[std::size_t(row * 128 + ((shift + col) & 0x7f))]];
                }
            }
        }
        --s.field_83a3f2;
    } else {
        s.field_83a3f2 = std::uint16_t(s.field_83a3f2 - s.field_6df0f8);
        if (std::int16_t(s.field_83a3f2) < -120) s.field_83a3f2 = 1;
        if (s.field_668cce == 1 && std::int16_t(s.field_83a3f2) < -5) s.field_83a3f2 = 1;
    }
    loop.leave();
}

void radar_pass(StepContext& context) {
    auto& loop = context.loop;
    record(loop, "UpDateReDraws().");
    record(loop, "UpDateMapAnim()");
    // 0x41ea90 is a bare RET.
    record(loop, "ReDrawRadar().");
    redraw_radar(context.s, context.world, context.loop, context.palette);
}

void objective_pass(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& p = s.profile;
    auto& kind = p.trigger_type;    // 0x70d880, TriggerType1-3
    auto& effect = p.trigger_effect; // 0x70d830
    const auto local = s.field_668ccc;
    auto units = [&] { return std::int32_t(std::int16_t(s.field_6e5b38)); };
    auto unit = [&](std::int32_t k) -> Unit& { return world.units[std::size_t(k)]; };
    // 0x4181bd: only the first trigger with a nonzero type is examined.
    unsigned i = 0;
    while (i < 3 && !kind[i]) ++i;
    if (i < 3) {
        switch (kind[i]) {
        case 1: { // a unit of team 99 remains
            bool found = false;
            for (std::int32_t k = 0; k <= units(); ++k)
                if (unit(k).u16(0) == 0x63) {
                    found = true;
                    break;
                }
            if (!found) kind[i] = 0;
            break;
        }
        case 3: { // the last local unit stands in the TriggerVal rectangle
            const auto value = p.trigger_val[i];
            const auto left = std::int32_t(value >> 24), top = std::int32_t(value >> 16 & 0xff);
            const auto right = std::int32_t(value >> 8 & 0xff), bottom = std::int32_t(value & 0xff);
            std::int32_t state = 0; // EBP-4
            if (units() >= 0) {
                step.visible_edi = 1; // 0x418284
                step.visible_ebx = 2; // 0x418289
            }
            for (std::int32_t k = 0; k <= units(); ++k) {
                const auto& u = unit(k);
                if (u.u16(0) != local) continue;
                state = 1;
                const auto x = std::int32_t(u.u32(0x18)) >> 21, y = std::int32_t(u.u32(0x1c)) >> 21;
                step.ebp_14 = x;
                step.ebp_10 = y;
                if (left <= x && right >= x && top <= y && bottom >= y) state = 2;
            }
            if (state == 2) kind[i] = 0;
            break;
        }
        case 4: // TriggerData goes to the local hand's first two cards
            kind[i] = 0;
            s.field_75ba20[8 * local] = s.field_75ba20[8 * local + 1] = std::uint16_t(p.trigger_data[i]);
            effect[i] = 0;
            break;
        case 5: // a local unit whose type has a zero word +0x1c
            if (units() >= 0) step.visible_edi = std::uint32_t(units()) * 0x6d0; // 0x41835c
            for (std::int32_t k = 0; k <= units(); ++k) {
                auto& u = unit(k);
                step.visible_ebx = std::uint32_t(k) * 9; // 0x418353
                if (u.u16(0) != local) continue;
                const auto type = std::int16_t(u.u16(2));
                step.visible_ebx = std::uint32_t(type) * 3; // 0x41837a
                if (type < 0 || std::size_t(type) >= world.tables.units.size())
                    throw std::runtime_error("Unit type outside 0x4c0858 at 0x41837d");
                if (world.tables.units[std::size_t(type)].u16(0x1c)) continue;
                kind[i] = 0;
                u.set32(0x688, u.u32(0x688) | 8);
            }
            effect[i] = 0;
            break;
        default:
            break;
        }
        if (!kind[i]) {
            if (effect[i] == 4) {
                // 0x4183dc: up to six reinforcements from row TriggerData of 0x4b5668.
                static constexpr std::array<std::int32_t, 36> reinforcements{
                    33, 34, 38, 34, 36, 33, 33, 34, 38, 34, 37, 33, 6, 6, 8, 8, 14, 14,
                    7, 7, 9, 9, 15, 15, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
                auto x = s.profile.x[1], y = s.profile.y[1];
                auto next = [&] {
                    x += 2;
                    if (std::int32_t(x) >= 128 || std::int32_t(x) > std::int32_t(s.profile.x[1] + 10)) {
                        x = s.profile.x[1];
                        ++y;
                    }
                };
                for (unsigned k = 0; k < 6; ++k) {
                    const auto index = std::uint64_t(p.trigger_data[i]) * 6 + k;
                    if (index >= reinforcements.size())
                        throw std::runtime_error("Reinforcement row outside 0x4b5668 at 0x418404");
                    if (reinforcements[index] == -1) continue;
                    for (;;) {
                        const auto at = (x << 7) + y;
                        if (at >= s.grid_8352f0.size()) throw std::runtime_error("Reinforcement outside 0x8352f0 at 0x418426");
                        if (s.grid_8352f0[at] == 1 && !world.mission.grids.coordinate_types[at]) break;
                        next();
                    }
                    step.visible_ebx = (x << 7) & ~255u; // 0x41842e succeeded with BL zero
                    create_unit_in_step(context, std::uint16_t(reinforcements[index]), std::int16_t(s.field_668ccc),
                                        std::int16_t(x << 5), std::int16_t(y << 5), 0);
                    next();
                }
                step.ebp_14 = std::int32_t(x);
                step.ebp_10 = std::int32_t(y);
                const auto announcement = text_row(text, 5); // 0x85f0f0
                const auto power_up = text_row(text, 278);   // 0x864640
                auto& message = step.message;
                if (s.field_83a3f0 != 1 || !crt_strncmp(announcement, power_up, 8) ||
                    crt_strncmp(message.text_66d1a0.bytes, power_up, 8)) {
                    s.field_83a3f0 = 1;
                    message.timer_834f80 = 0;
                    const auto length = crt_strlen(announcement);
                    std::copy_n(announcement.begin(), length + 1, message.text_66d1a0.bytes.begin());
                    message.length_8350e0 = std::uint16_t(length);
                    message.duration_859526 = std::uint16_t(length * 2 + 400);
                }
                auto& a = step.alerts;
                const auto length = crt_strlen(announcement);
                const auto line = (a.write_92ab58 << 8) & 0xffffffff;
                if (line + length + 1 > a.ring_90a5c0.bytes.size() || line + 0x2e > a.ring_90a5c0.bytes.size())
                    throw std::runtime_error("Report line outside 0x90a5c0");
                std::copy_n(announcement.begin(), length + 1, a.ring_90a5c0.bytes.begin() + line);
                step.visible_edi = std::uint32_t(0x90a5c0 + line + length + 1); // 0x418592
                a.ring_90a5c0.bytes[line + 0x2d] = 0;
                a.write_92ab58 = (a.write_92ab58 + 1) & 3;
                if (a.write_92ab58 == a.read_9d5a44) a.read_9d5a44 = (a.read_9d5a44 + 1) & 3;
                a.text_909500 = game_text_base + 80 * (236 + (world.field_6df3b0 & 3)); // 0x4afbf0
            } else if (effect[i] == 7) {
                s.field_9e2d84 = 1;
            }
        }
    }

    // 0x4185e9 turns visible cells (1) into remembered ones (5), one
    // sixteenth of the map per frame chosen by 0x6df3b0.
    if (world.mode_83e4d0 != 2) {
        auto& seen = world.mission.grids.grid_66da10;
        const auto column = (world.field_6df3b0 & 0xc) >> 2;
        step.ebp_14 = 128 + (world.field_6df3b0 & 3);
        step.visible_ebx = std::uint32_t(*step.ebp_14); // 0x418623
        step.ebp_10 = 128 + column;
        for (std::uint32_t cell = (world.field_6df3b0 & 3) << 7; cell < 0x4000; cell += 0x200)
            for (std::uint32_t c = column; c < 0x80; c += 4)
                if (seen[cell + c] == 1) seen[cell + c] = 5;
    }
    mark_frame(s); // 0x41866a
}

namespace {
// Copies a NUL-terminated row like strncpy, padding with zeros.
template <unsigned N>
void copy_padded(Record<N>& out, std::span<const std::uint8_t> text, std::size_t limit) {
    const auto length = std::min(crt_strlen(text), limit);
    std::copy_n(text.begin(), length, out.bytes.begin());
    std::fill(out.bytes.begin() + std::ptrdiff_t(length), out.bytes.begin() + std::ptrdiff_t(limit), 0);
}

} // namespace

// 0x41fa90: the status line, shown for a duration in frames.
void post_status(MissionStart& s, std::span<const std::uint8_t> text, std::int16_t duration) {
    s.field_773408 = 1;
    copy_padded(s.field_6df1b0, text, 500);
    s.field_4b5b40 = 15;
    s.field_805a54 = std::uint16_t(duration);
    s.field_4b5b3c = std::uint32_t(std::int32_t(duration));
    if (duration > 5) {
        s.field_79fde4 = 0;
    } else {
        s.field_4b5b40 = 0;
        s.field_79fde4 = 9999;
    }
}

namespace {
// 0x41fcd0: the message line. A showing power-up message is kept unless
// another one replaces it.
void post_message(MissionStart& s, MessageLine& line, const GameText& text,
                  std::span<const std::uint8_t> message, std::int16_t base) {
    if (s.field_83a3f0 == 1) {
        const auto power_up = text_row(text, 278);
        if (crt_strncmp(message, power_up, 8) && !crt_strncmp(line.text_66d1a0.bytes, power_up, 8))
            return;
    }
    s.field_83a3f0 = 1;
    line.timer_834f80 = 0;
    const auto length = crt_strlen(message);
    std::copy_n(message.begin(), length + 1, line.text_66d1a0.bytes.begin());
    line.length_8350e0 = std::uint16_t(length);
    line.duration_859526 = std::uint16_t(base + 2 * std::int16_t(length));
}

std::span<const std::uint8_t> literal(const char* text) {
    std::size_t length = 0;
    while (text[length]) ++length;
    return {reinterpret_cast<const std::uint8_t*>(text), length + 1};
}

// 0x41e900 with its call trace entry.
void redraw_area(MissionLoop& loop, ObjectWorld& world, std::int32_t x, std::int32_t y,
                 std::int32_t w, std::int32_t h) {
    // ObjectWorld records ReDrawArea in the call trace it is attached to.
    if (world.calls != &loop) throw std::logic_error("ReDrawArea without the mission call trace");
    world.mark_rectangle(std::int16_t(x), std::int16_t(y), std::int16_t(w), std::int16_t(h));
}

void set_tile(ObjectWorld& world, std::int32_t cell, std::int32_t value) {
    world.layers.t.at(std::size_t(2 * cell)) = std::uint8_t(value);
    world.layers.t.at(std::size_t(2 * cell + 1)) = std::uint8_t(value >> 8);
}

// 0x4586d5 and 0x4588a1: one footprint of tiles, numbered along X and
// advancing 10 per row (20 inside 0xbf9..0xd42 and for type 15).
void lay_tiles(MissionLoop& loop, ObjectWorld& world, const Building& b, std::int32_t first,
               std::int32_t type15_first) {
    const auto x = b.i32(0x18), y = b.i32(0x1c), w = b.i32(0x20), h = b.i32(0x24);
    redraw_area(loop, world, x, y, w, h);
    for (std::int32_t row = y; row < y + h; ++row) {
        const auto k = row - y;
        std::int32_t n = first >= 0xbf9 && first <= 0xd42 ? first + 20 * k : first + 10 * k;
        if (b.i32(4) == 15) n = type15_first + 20 * k;
        for (std::int32_t col = x; col < x + w; ++col) set_tile(world, col * 128 + row, n++);
    }
}

[[noreturn]] void unported_callback(std::uint32_t address, std::uint32_t site) {
    char message[80];
    std::snprintf(message, sizeof message, "Unported building update 0x%06x at 0x%06x", unsigned(address),
                  unsigned(site));
    throw std::runtime_error(message);
}

// 0x45b280. Reconnect the nine cells around a finished wall. The
// center and neighbours use the terrain class, including other teams.
void reconnect_walls(StepContext& c, const Building& b) {
    constexpr std::uint16_t tiles[] = {
        0x485, 0x47a, 0x485, 0x470, 0x485, 0x472, 0x485, 0x48e,
        0x47a, 0x47a, 0x484, 0x471, 0x486, 0x47b, 0x485, 0x48e};
    const int x0 = b.i16(0x18), y0 = b.i16(0x1c);
    const auto& grid = c.s.grid_8352f0;
    for (int x = x0 - 1; x <= x0 + 1; ++x) {
        for (int y = y0 - 1; y <= y0 + 1; ++y) {
            if (x < 0 || y < 0 || x > 128 || y > 128) continue;
            const auto cell = std::size_t(x * 128 + y);
            if (cell >= grid.size()) throw std::runtime_error("Unknown wall cell at 0x45b36a");
            if (grid[cell] != 4) continue;
            unsigned mask = 0;
            if (x && grid[cell - 128] == 4) mask |= 4;
            if (y && grid[cell - 1] == 4) mask |= 8;
            if (x < 127 && grid[cell + 128] == 4) mask |= 2;
            if (y < 127 && grid[cell + 1] == 4) mask |= 1;
            const auto side = c.s.team_rows.field_6df140.at(std::size_t(b.i16(0)));
            set_tile(c.world, std::int32_t(cell), tiles[mask] + (side == 1 ? 0xc2d : 0));
            redraw_area(c.loop, c.world, x, y, 1, 1);
        }
    }
}

} // namespace

// 0x4245c0. First try the forty offsets from the middle of the bottom
// edge. Only the wider search uses the unit's collision radius.
std::uint32_t production_exit(const StepContext& c, const Building& b, int radius) {
    const auto& s = c.s;
    const auto& table = c.world.tables;
    const auto& occupied = c.world.mission.grids.coordinate_types;
    const auto mid = std::int16_t(b.i16(0x18) + (b.i32(0x20) >> 1));
    const auto bottom = std::int16_t(b.i16(0x1c) + b.i16(0x24));
    auto pack = [](int x, int y) {
        return (std::uint32_t(y) << 16) | std::uint32_t(std::int32_t(std::int16_t(x)));
    };
    for (unsigned i = 0; i < 80; i += 2) {
        const int x = mid + table.destination_x.i16(i);
        const int y = bottom + table.destination_y.i16(i);
        const auto cell = std::size_t(128 * x + y);
        if (cell >= occupied.size()) throw std::runtime_error("Exit outside 0x8352f0 at 0x42463e");
        if (s.grid_8352f0[cell] == 1 && !occupied[cell]) return pack(x * 32, y * 32);
    }
    const auto t = b.u16(0);
    const int left = std::int16_t(s.field_773440.at(t)), right = std::int16_t(s.field_77b460.at(t));
    const int top = std::int16_t(s.field_77b470.at(t)), last = std::int16_t(s.field_77b480.at(t));
    auto open = [&](int x, int y) {
        auto cell = std::size_t(128 * (std::int16_t(x) >> 5) + (std::int16_t(y) >> 5));
        if (cell >= occupied.size()) throw std::runtime_error("Exit outside 0x8352f0 at 0x4248ac");
        return s.grid_8352f0[cell] >= 1 && s.grid_8352f0[cell] <= 2 && !occupied[cell];
    };
    // The OR at 0x424715 sends all four nearest-edge results to the
    // default arm. The first wrap resets to zero, then sides 1, 2 and 3.
    for (int pass = 1; pass <= 5; ++pass) {
        int x0 = b.i16(0x18) - 3, y0 = bottom;
        int dx = 16, dy = 0, row = 16;
        switch (pass) {
        case 2: x0 -= pass + 4; y0 = top; row = -16; break;
        case 3: x0 += pass + 4; y0 = last; dx = -16; break;
        case 4: x0 = left; y0 -= pass + 4; dx = 0; dy = 16; row = -16; break;
        case 5: x0 = right; y0 += pass + 4; dx = 0; dy = -16; break;
        }
        x0 = std::int16_t(x0 * 32 + 8);
        y0 = std::int16_t(y0 * 32 + 8);
        int margin = 160 + 32 * pass;
        int x = x0, y = y0;
        for (;;) {
            if ((x & ~31) >= 96 && (x & ~31) <= 4000 && (y & ~31) >= 96 && (y & ~31) <= 4000 &&
                open(x, y) && open(x - radius, y) && open(x + radius, y) &&
                open(x, y - radius) && open(x, y + radius))
                return pack(x, y);
            x = std::int16_t(x + dx);
            y = std::int16_t(y + dy);
            if (dx) {
                if (x >= left * 32 - margin && x <= right * 32 + margin) continue;
                y0 = std::int16_t(y0 + row);
            } else {
                if (y >= top * 32 - margin && y <= last * 32 + margin) continue;
                x0 = std::int16_t(x0 + row);
            }
            margin = std::int16_t(margin + 32);
            x = x0;
            y = y0;
            if (x < 0 || x >= 4096 || y < 0 || y >= 4096) break;
        }
    }
    return 0;
}

namespace {
// 0x459b58..0x45a3af, action 2 of the factory callback. Cash for
// ordinary vehicles changes on command receipt, upgrades pay here.
void produce_unit(StepContext& c, std::int16_t index, Building& b, std::uint32_t delta) {
    auto& s = c.s;
    const int type = b.i32(0xa4);
    if (type == -1) {
        b.set32(0x68, 0);
        return;
    }
    const auto team = b.u32(0);
    const bool local = team == s.field_668ccc;
    auto& rows = s.team_rows;
    auto& cash = rows.field_834a00.at(team);
    const auto& rule = c.world.tables.units.at(std::size_t(type));
    const auto cost = rule.i32(12);
    if (std::int32_t(cash) < cost) {
        if (local) post_status(s, text_row(c.text, 45), 120);
        b.set32(0x68, 0x388);
        return;
    }
    if (!s.field_7733fe || !(c.world.field_6df3b0 & 7)) b.set32(0x6c, b.u32(0x6c) - delta);
    if (b.i32(0x6c) > 0) return;
    auto pay = [&](std::uint32_t price) {
        b.set32(0x68, 0);
        b.set32(0xa4, 0xffffffff);
        cash -= price;
        if (local) s.field_83a400 = 3;
    };
    if (type == 26) return pay(cost);
    if (type >= 27 && type <= 32) {
        const std::array levels = {&rows.field_70db60, &rows.field_6dd2a0, &rows.field_719f90,
                          &rows.field_6dd180, &rows.field_8046d0, &rows.field_66d8f0};
        auto& level = levels[type - 27]->at(team);
        if (std::int16_t(level) < 5) {
            if (std::int16_t(level) < 0) throw std::runtime_error("Negative upgrade at 0x459c73");
            pay(std::uint32_t(cost) << level); // 0x4b97c8 = 1, 2, 4, 8, 16
            ++level;
            if (local) post_message(s, c.step.message, c.text, text_row(c.text, 46 + type - 27), 300);
            return;
        }
    }
    if (type == 12) {
        Building* silo = nullptr;
        for (int i = 0; i <= std::int16_t(s.field_83a402); ++i) {
            if (std::size_t(i) >= c.world.buildings.size()) throw std::runtime_error("Silo outside 0x805df0 at 0x459ff7");
            auto& candidate = c.world.buildings[std::size_t(i)];
            if (candidate.u32(4) == 16 && candidate.u32(0) == team && !candidate.u32(0xa0)) silo = &candidate;
        }
        if (!silo) return;
        silo->set32(0xa0, 1);
        ++rows.field_71b330[team];
        pay(cost);
        if (local) post_status(s, literal("Missile Ready"), 80);
        return;
    }
    const auto point = production_exit(c, b, rule.i16(4));
    if (!point) {
        b.set32(0x68, 0);
        if (local) post_status(s, text_row(c.text, 55), 120);
        return;
    }
    const auto x = std::int16_t(point), y = std::int16_t(point >> 16);
    if (b.i32(4) == 11) {
        if (type >= 39 && type <= 41)
            create_unit_in_step(c, type == 39 ? 12 : type - 39, 0x2707, x, y, cost);
        cash -= std::uint32_t(cost);
        b.set32(0xa4, 0xffffffff);
    } else {
        s.field_4b5bb0 = b.i32(0xac);
        s.field_4b5bb4 = b.i32(0xb0);
        s.field_4b5bb8 = b.u32(0xa8);
        create_unit_in_step(c, std::uint16_t(type), std::int16_t(team), x, y, cost);
        s.field_4b5bb0 = s.field_4b5bb4 = -1;
        s.field_4b5bb8 = 0;
    }
    b.set32(0x68, 0);
    redraw_area(c.loop, c.world, b.i32(0x18), b.i32(0x1c), b.i32(0x20), b.i32(0x24));
    if (local) {
        s.field_83a400 = 3;
        // The installed row 54 has no conversion. 0x45a237 still passes
        // the address of the name pointer, including for index -1.
        const auto name = b.i32(0xa4) == -1 ? literal("") : std::span<const std::uint8_t>(rule.bytes).subspan(48);
        const CrtArg args[]{CrtArg(name)};
        crt_sprintf(c.step.scratch_4e0b98.bytes, format_row(c.text, 54), args);
        post_status(s, c.step.scratch_4e0b98.bytes, 80);
        if (b.i32(0xa4) == 19) play_sample(c, 51);
        play_sample(c, 25);
    }
    b.set32(0xa8, b.u32(0xa8) - 1);
    if (b.i32(0xa8) <= 0) {
        for (unsigned at : {0xa4, 0xac, 0xb0}) b.set32(at, 0xffffffff);
    } else if (local || (std::int16_t(s.field_803c40) < b.i32(0) && s.field_4aee00 == 1)) {
        building_orders(c, index, 2, b.i16(0x70), b.i16(0xa4), b.i16(0xa8));
        if (b.i32(0xac) != -1) building_orders(c, index, 999, 999, b.i16(0xac), b.i16(0xb0));
    }
}

} // namespace

// The callbacks stored at building +0x94 from table +0x28.
void building_callback(StepContext& context, std::int32_t index, std::uint32_t site) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& b = world.buildings[std::size_t(index)];
    const auto delta = std::uint32_t(std::int32_t(std::int16_t(s.field_6df0f8)));
    const auto action = b.i32(0x68);
    const auto local = b.i32(0) == std::int16_t(s.field_668ccc);
    auto completed = [&] {
        if (action != 1) return false;
        b.set32(0x6c, b.u32(0x6c) - delta);
        if (b.i32(0x6c) > 0) return false;
        b.set32(0x68, 0);
        return true;
    };
    auto notify = [&](unsigned row) {
        if (!local) return;
        s.field_83a400 = 3;
        if (row == 44) {
            const CrtArg args[]{building_name(text, b.u32(4))};
            crt_sprintf(step.scratch_4e0b98.bytes, format_row(text, row), args);
            post_status(s, step.scratch_4e0b98.bytes, 0x50);
        } else {
            post_status(s, text_row(text, row), 0x50);
        }
        play_sample(context, 22);
    };
    auto announce = [&](const char* line) {
        if (!local) return;
        s.field_83a400 = 3;
        post_status(s, literal(line), 80);
        play_sample(context, 22);
    };
    auto animate = [&](int last, unsigned period = 8) {
        b.set32(0x30, b.u32(0x30) - delta);
        if (b.i32(0x30) > 0) return false;
        b.set32(0x30, b.u32(0x30) + period);
        b.set32(0x2c, b.u32(0x2c) + 1);
        if (b.i32(0x2c) > last) b.set32(0x2c, 0);
        return true;
    };
    auto frame = [&](std::uint32_t bank, int dx = 0, int dy = 0) {
        b.set32(0x3c, bank);
        b.set32(0x44, b.u32(0x2c));
        b.set32(0x48, (b.u32(0x18) << 5) + dx);
        b.set32(0x4c, (b.u32(0x1c) << 5) + dy);
    };
    const int x = b.i32(0x18), y = b.i32(0x1c);
    const int sx = x - std::int16_t(s.field_7168ce), sy = y - std::int16_t(s.field_71693e);
    auto visible = [&](int dx) {
        return sx + dx >= -1 && sy >= -1 && sx + dx < std::int16_t(screen.field_80315c) &&
               sy < std::int16_t(screen.field_7166a4);
    };
    switch (b.u32(0x94)) {
    case 0x458a10:
        if (completed()) notify(41);
        return;
    case 0x458a90: // Lay a mine, then remove the temporary structure.
        if (completed()) {
            set_tile(world, 128 * x + y, local ? 0x3e6 : 0x3e5);
            if (local) s.field_83a400 = 3;
            s.grid_8352f0.at(128 * x + y) = 1;
            redraw_area(loop, world, x, y, 1, 1);
            remove_building(context, std::int16_t(index));
        }
        return;
    case 0x458b40: { // 0x458b7e, service every eighth unit in the footprint.
        if (completed()) notify(41);
        if (action != 0) return;
        auto& rows = s.team_rows;
        const auto team = b.u32(0);
        if (std::int16_t(rows.field_763380.at(team)) > std::int16_t(rows.field_6683d0.at(team))) return;
        const bool vehicle = b.i16(4) == 12;
        if (!vehicle && b.i16(4) != 8) return;
        const int last = std::int16_t(s.field_6e5b38);
        for (int i = int(world.field_6df3b0 & 7); i <= last; i += 8) {
            if (std::size_t(i) >= world.units.size())
                throw std::runtime_error("Repair unit outside table at 0x458bcc");
            auto& u = world.units[std::size_t(i)];
            if (!u.i16(0) || !u.i16(0xc) || u.i16(0) != b.i32(0)) continue;
            const auto x = u.i32(0x18) >> 21, y = u.i32(0x1c) >> 21;
            if (x < b.i32(0x18) || y < b.i32(0x1c) ||
                x >= std::int32_t(b.u32(0x18) + b.u32(0x20)) ||
                y >= std::int32_t(b.u32(0x1c) + b.u32(0x24) + !vehicle)) continue;
            const auto& rule = world.tables.units.at(u.u16(2));
            if (bool(rule.u16(0x1c)) != vehicle || (!vehicle && u.i16(0x656) >= 900)) continue;
            auto& cash = rows.field_834a00[team & 7];
            const auto limit = std::int32_t(unsigned(u.u16(0x14)) << 16);
            if (u.i32(0x10) >= limit || std::int32_t(cash) < (vehicle ? 10 : 1)) continue;
            // The debit can exceed the available credits, even on the last point.
            u.set32(0x10, u.u32(0x10) + (vehicle ? 30u : 24u) * 65536);
            if (u.i16(0x62) == 2 || u.i16(0x62) == 3) u.set16(0x62, 0);
            cash -= vehicle ? 30 : 4;
            if (u.i32(0x10) > limit) u.set32(0x10, limit);
        }
        return;
    }
    case 0x458e10: // Power plant
        if (action == 0) {
            if (!s.field_7733fe && (animate(7) || s.field_852b14)) {
                b.set32(0x44, b.u32(0x2c));
                b.set32(0x48, b.u32(0x18) << 5);
                b.set32(0x4c, b.u32(0x1c) << 5);
            }
            b.set32(0x3c, 0);
            if (!s.field_7733fe) return;
            b.set32(0x6c, b.u32(0x6c) - delta);
            if (b.i32(0x6c) < 0) {
                world.create(1, 1, std::int16_t(b.u32(0x18) << 5),
                             std::int16_t((b.u32(0x1c) + 1) << 5), std::int16_t(index), -1);
                b.set32(0x6c, cursors.effects.mask(127) + 230);
            }
        } else if (completed()) {
            notify(42);
            b.set32(0x6c, cursors.effects.mask(31) << 3);
        }
        return;
    case 0x458fc0: { // Ore mine
        if (completed()) announce("Mine Construction Complete");
        if (action) return;
        const bool changed = animate(15, b.i32(0xa4) ? 6 : 8) || s.field_852b14;
        b.set32(0x3c, 0);
        if (b.i32(0x58) / 3 > (b.i32(0x54) >> 16)) return;
        if (changed && !s.team_rows.field_6df140.at(b.u32(0)))
            frame(std::uint32_t(panels.mineanim), 38, -4);
        const int capacity = world.tables.buildings[3].i16(0x1e);
        if (b.i32(0xa0) >= capacity) {
            b.set32(0xa4, 0);
            if (visible(0)) {
                // 0x493080 is a bare RET.
                const int offset = b.i32(0x10) == 1 ? 32 : 0;
                queue.animation(std::uint32_t(panels.powa), 0, std::int16_t(screen.field_85e76a + sx * 32 + 14 + offset),
                                std::int16_t(screen.field_85e768 + sy * 32 + 68 + offset));
                redraw_area(loop, world, x, y + 2, 3, 2);
            }
            return;
        }
        if ((s.field_8351d0 ^ index) & 3) return;
        // 0x4591bc tests AL a second time. The (+x,-y) quadrant is
        // never searched. Both signs must fit even to try the first.
        int cell = -1;
        for (int dx = 0; dx < 4 && cell < 0; ++dx) {
            for (int dy = 0; dy < 4 && cell < 0; ++dy) {
                if (x + dx >= 128 || y + 1 + dy >= 128 || x - dx <= 0 || y + 1 - dy <= 0) continue;
                for (auto pos : {128 * (x + dx) + y + 1 + dy, 128 * (x - dx) + y + 1 - dy,
                                 128 * (x - dx) + y + 1 + dy}) {
                    if (world.layers.o.at(pos)) {
                        cell = pos;
                        break;
                    }
                }
            }
        }
        if (cell == -1) {
            b.set32(0x54, std::uint32_t(-9999));
            return;
        }
        b.set32(0xa4, 1);
        const auto amount = b.u32(4) * delta * 4;
        b.set32(0xa0, b.u32(0xa0) + amount);
        b.set32(0xa8, b.u32(0xa8) + amount);
        if (b.i32(0xa8) >= 80) {
            b.set32(0xa8, b.u32(0xa8) - 80);
            const auto inverse = world.mission.inverse.at(cell);
            const auto dst = std::int16_t(inverse >> 16) * 128 + std::int16_t(inverse);
            s.grid_7fbe50.at(dst) = --world.layers.o.at(cell);
        }
        if (b.i32(0xa0) >= capacity) redraw_area(loop, world, x, y, b.i32(0x20), b.i32(0x24));
        return;
    }
    case 0x459480: { // Refinery
        if (completed()) {
            b.set32(0x6c, 0);
            announce("Refinery Construction Complete");
            const auto pos = production_exit(context, b, world.tables.units[1].i16(4));
            if (pos) create_unit_in_step(context, 1, b.i16(0), std::int16_t(pos), std::int16_t(pos >> 16), 0);
        }
        if (action) return;
        if (b.i32(0x6c) > 0) {
            b.set32(0x6c, b.u32(0x6c) - step.field_71b5f4);
            if (b.i32(0x6c) <= 0) {
                redraw_area(loop, world, x + 2, y, 2, 2);
                b.set32(0x6c, std::uint32_t(-182));
            } else if (visible(2)) {
                const int px = (sx + 2) * 32 + 3, py = sy * 32 + 8;
                step.field_9d59f0 = std::uint16_t((px - py) * 14);
                auto& tail = world.field_9d5a20[8];
                tail = std::int32_t((std::uint32_t(tail) & 0xffff0000u) | std::uint16_t((px + py) * 7));
            }
        }
        // The negative phase advances even on the tick of the sign change.
        if (b.i32(0x6c) < 0) {
            b.set32(0x6c, b.u32(0x6c) + step.field_71b5f4);
            if (b.i32(0x6c) >= 0) b.set32(0x6c, 0);
        }
        b.set32(0x3c, 0);
        if (b.i32(0xa0) > 0 && !b.i32(0xa4) && (animate(7) || s.field_852b14)) frame(0);
        b.set32(0xa4, 1);
        if (b.i32(0xa0) <= 0) return;
        if (s.field_7733fe && ((std::int16_t(s.field_8351d0) + index) & 63) >=
            std::max(8, 45 - (std::int16_t(s.field_7733fe) >> 1))) return;
        b.set32(0xa4, 0);
        b.set32(0xa0, b.u32(0xa0) - 2 * delta);
        if (b.i32(0xa0) < 0) b.set32(0xa0, 0);
        if (!b.i32(0xa0)) redraw_area(loop, world, x, y, b.i32(0x20), b.i32(0x24));
        s.team_rows.field_834a00.at(b.u32(0)) += 4 * delta;
        return;
    }
    case 0x459840: // Base
        if (action == 0) {
            if (animate(29))
                redraw_area(loop, world, b.i32(0x18), b.i16(0x1c) - 1, 2, 2);
            b.set32(0x3c, 0);
        } else if (completed()) notify(43);
        return;
    case 0x459940: // Foundation
        if (completed()) b.set32(0x6c, 0);
        if (action) return;
        s.grid_8352f0.at(x * 128 + y) = 1;
        b.set32(0x6c, b.u32(0x6c) + 1);
        if (b.i32(0x6c) <= 3) return;
        // 0x45b1e0 includes the coordinate 128.
        for (int i = x - 1; i <= x + 1; ++i) {
            for (int j = y - 1; j <= y + 1; ++j) {
                if (i < 0 || j < 0 || i > 128 || j > 128) continue;
                const auto cell = i * 128 + j;
                if (terrain_byte(context, cell, "Unknown foundation cell at 0x45b235") != 2) continue;
                set_tile(world, cell, 0);
                redraw_area(loop, world, i, j, 1, 1);
            }
        }
        remove_building(context, std::int16_t(index));
        return;
    case 0x4599e0:
        if (completed()) {
            reconnect_walls(context, b);
            redraw_area(loop, world, b.i32(0x18), b.i32(0x1c), b.i32(0x20), b.i32(0x24));
            if (local) s.field_83a400 = 3;
        }
        return;
    case 0x459a80:
        if (completed()) notify(44);
        else if (action == 2) produce_unit(context, std::int16_t(index), b, delta);
        else if (action == 0x388) {
            auto cost = world.tables.units.at(b.u32(0xa4)).i32(0xc);
            if (cost <= std::int32_t(s.team_rows.field_834a00.at(b.u32(0)))) b.set32(0x68, 2);
        }
        return;
    case 0x45a3f0:
        if (completed()) notify(56);
        if (!action) {
            if (b.i32(0xa0) != 1) b.set32(0x3c, 0);
            else if (animate(31) || s.field_852b14) frame(0);
        }
        return;
    case 0x45b0c0:
        if (completed()) announce("Shield Construction Complete");
        if (!action) {
            const auto limit = std::int32_t(b.u32(0x58) << 16);
            if (b.i32(0x54) < limit)
                b.set32(0x54, std::uint32_t(std::min(limit, std::int32_t(b.u32(0x54) + 0x100))));
        } else if (action == 5) {
            world.create(17, b.i16(0), std::int16_t(x * 32 + 16), std::int16_t(y * 32 + 16), -1, -1);
            b.set32(0x54, b.u32(0x54) - 0x1c00);
        }
        return;
    case 0x45a520:
        if (action == 0) return update_emplacement(context, index);
        if (action != 1) return;
        b.set32(0x8c, 0xffffffff);
        if (completed()) {
            if (!b.i32(0x10) && b.i32(4) == 10) {
                constexpr int first[] = {0x3ae, 0x3b0, 0x3c4, 0x3b2}; // 0x4b9d08
                unsigned tile = 0;
                for (int y = 0; y < b.i32(0x24); ++y)
                    for (int x = 0; x < b.i32(0x20); ++x)
                        set_tile(world, (b.i32(0x18) + x) * 128 + b.i32(0x1c) + y, first[tile++ & 3]);
            }
            redraw_area(loop, world, b.i16(0x18) - 1, b.i16(0x1c) - 1, b.i16(0x20) + 1, b.i16(0x24) + 1);
            notify(57);
        }
        return;
    default: unported_callback(b.u32(0x94), site);
    }
}

// Shared dependency scans at 0x458294 and 0x44358a.
void unlock_production(MissionStart& s, const GameTables& tables, int owner, int type) {
    auto& r = s.team_rows;
    auto word = [](const Record<80 * 80 * 2>& m, std::int32_t i) { return m.u16(std::size_t(2 * i)); };
    for (std::int32_t j = 0; j < 23; ++j) {
        if (const auto m = word(tables.depend, type * 80 + j))
            r.field_754fb0.at(std::size_t(owner * 80 + j)) = s.profile.buildings[std::size_t(j)] & m;
    }
    for (std::int32_t j = 0; j < 44; ++j) {
        if (const auto m = word(tables.vdepend, type * 80 + j))
            r.field_6683f0.at(std::size_t(owner * 80 + j)) = s.profile.vehicles[std::size_t(j)] & m;
    }
}

void update_buildings(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& r = s.team_rows;
    auto& rules = world.tables.buildings;
    auto count = [&] { return std::int32_t(std::int16_t(s.field_83a402)); };
    auto building = [&](std::int32_t i) -> Building& {
        if (i < 0 || std::size_t(i) >= world.buildings.size())
            throw std::runtime_error("Building index outside the table at 0x457bf0");
        return world.buildings[std::size_t(i)];
    };
    enter(loop, "UpDateBuildings().");
    if (count() < 0) return loop.leave();
    s.field_85e778 = s.field_78fdd4 = 0;
    for (unsigned t = 0; t < 8; ++t) {
        r.field_763380[t] = r.field_6683d0[t] = 0;
        r.field_754f80[t] = r.field_66d3d0[t] = 0;
        r.field_834fa0[t] = 0;
    }
    // 0x457cc0: power totals. Mines being dug count 25 more.
    bool digging = false;
    const auto last = count();
    for (std::int32_t i = 0; i <= last; ++i) {
        auto& b = building(i);
        if (!b.i32(0) || !b.i32(8)) continue;
        const auto type = b.i32(4), team = b.i32(0);
        const auto& rule = rules.at(std::size_t(type));
        if (s.field_6df138 && std::int16_t(s.field_668ccc) == team)
            b.set32(0x54, std::uint32_t(std::int32_t(rule.i16(8))) << 16);
        if (b.i32(0x68) == 1) continue;
        const auto local = std::int32_t(std::int16_t(s.field_668ccc));
        const auto shield = std::int16_t(r.field_70db60.at(std::size_t(team)));
        auto extra = [&](std::uint16_t produced) {
            return std::uint16_t(std::int16_t(std::int16_t(produced) / 2) * shield);
        };
        if (team == local) {
            s.field_85e778 += rule.u16(0x18);
            s.field_78fdd4 += rule.u16(0x1a);
            if (shield > 0) s.field_78fdd4 += extra(rule.u16(0x1a));
        }
        r.field_763380.at(std::size_t(team)) += rule.u16(0x18);
        r.field_6683d0.at(std::size_t(team)) += rule.u16(0x1a);
        if (shield > 0) r.field_6683d0.at(std::size_t(team)) += extra(rule.u16(0x1a));
        if (b.i32(4) == 0x11 && b.i32(0x68) == 5) {
            if (team == local) s.field_85e778 += 25;
            r.field_763380.at(std::size_t(team)) += 25;
            digging = true;
        }
        if (type == 9) ++r.field_834fa0.at(std::size_t(team));
    }
    {
        const auto local = std::size_t(std::int16_t(s.field_668ccc));
        if (std::int16_t(r.field_763380.at(local)) > std::int16_t(r.field_6683d0.at(local)) &&
            std::int16_t(s.field_803c40) >= 1 && !(world.field_6df3b0 & 0x100))
            post_message(s, step.message, text, text_row(text, 39), 0xb4);
    }
    // 0x457eb5: a mine being dug reveals buildings and units within 128.
    if (digging) {
        for (std::int32_t i = 0; i <= count(); ++i) {
            const auto& a = building(i);
            if (!a.i32(0) || !a.i32(8) || a.i32(4) != 0x11 || a.i32(0x68) != 5) continue;
            const auto cx = std::int16_t(a.i32(0x18) * 32 + 16), cy = std::int16_t(a.i32(0x1c) * 32 + 16);
            for (std::int32_t j = 0; j <= count(); ++j) {
                auto& c = building(j);
                if (!c.i32(0) || !c.i32(8) || c.i32(0xb4)) continue;
                const auto px = c.i32(0x18) * 32 + c.i32(0x20) * 32 / 2;
                const auto py = c.i32(0x1c) * 32 + c.i32(0x24) * 32 / 2;
                if (distance(std::int16_t(px), std::int16_t(py), cx, cy) <= 0x80) c.set32(0xb4, 1);
            }
            for (std::int32_t j = 0; j <= std::int16_t(s.field_6e5b38); ++j) {
                if (std::size_t(j) >= world.units.size())
                    throw std::runtime_error("Unit index outside the table at 0x45800a");
                auto& u = world.units[std::size_t(j)];
                if (!u.i16(0) || !u.i16(0xc) || u.i16(0x650)) continue;
                if (distance(std::int16_t(u.i32(0x18) >> 16), std::int16_t(u.i32(0x1c) >> 16), cx, cy) <= 0x80)
                    u.set16(0x650, 1);
            }
        }
    }
    // 0x4580b0: callbacks, repair, destruction and damage tiles.
    for (std::int32_t i = 0; i <= count(); ++i) {
        auto& b = building(i);
        if (b.i32(0xc) > 0 && !b.i32(0)) b.set32(0xc, b.u32(0xc) - 1);
        const auto team = b.i32(0);
        if (!team || !b.i32(8)) continue;
        s.field_7733fe = 0;
        {
            const auto used = r.field_763380.at(std::size_t(team)), made = r.field_6683d0.at(std::size_t(team));
            if (std::int16_t(used) > std::int16_t(made)) s.field_7733fe = std::uint16_t(used - made);
        }
        if (const auto timer = b.u32(0xdc)) {
            const auto kind = std::int32_t(timer) >> 16;
            auto left = std::int32_t(timer & 0xffff) - 1;
            if (left < 0) left = 0;
            b.set32(0xdc, std::uint32_t(kind) << 16 | std::uint32_t(left));
            if (!left) b.set32(0xdc, 0);
            if (kind == 2) {
                if (b.i32(0x68) == 2 && b.u32(0x94)) building_callback(context, i, 0x4581dd);
            } else if (kind == 3 && !(world.field_6df3b0 & 1)) {
                continue;
            }
        }
        const bool building_up = b.i32(0x68) == 1;
        record(loop, "(*Buildings[i].update)(i)");
        if (!b.i32(0) || !b.i32(8) || !b.u32(0x94)) continue;
        building_callback(context, i, 0x458275);
        if (building_up && b.i32(0x68) != 1) {
            // 0x458294: a finished building unlocks what it enables.
            const auto owner = b.i32(0), type = b.i32(4);
            const auto k = std::size_t(owner * 80 + type);
            if (++r.field_834a80.at(k) && r.field_852b20.at(k) == 0xffff) r.field_852b20.at(k) = std::uint16_t(i);
            unlock_production(s, world.tables, owner, type);
        }
        if (b.i32(0x54) <= 0) b.set32(0x5c, 0);
        if (b.i32(4) == 0x11 || b.i32(4) == 6) b.set32(0x5c, 0);
        if (b.i32(0x5c)) {
            // 0x458446: repair, three times as fast under a repair card.
            const auto dt = std::uint32_t(std::int32_t(std::int16_t(s.field_6df0f8)));
            const auto owner = std::size_t(b.i32(0));
            b.set32(0x60, b.u32(0x60) - dt);
            if (std::int32_t(s.reset.counters_40f5f6[1].at(owner)) > 0) {
                b.set32(0x60, b.u32(0x60) - dt);
                b.set32(0x60, b.u32(0x60) - dt);
            }
            if (b.i32(0x60) > 18) b.set32(0x60, 18);
            if (b.i32(0x60) <= 0) {
                b.set32(0x60, b.u32(0x60) + 18);
                if (std::int32_t(r.field_834a00.at(owner)) >= 10) {
                    // The step is the HQ's hit points / 375, whatever the type.
                    const auto step_hp = std::int16_t(rules.at(0).i16(8) / 375);
                    b.set32(0x54, b.u32(0x54) + (std::uint32_t(std::int32_t(step_hp)) << 16));
                    b.set32(0x5c, b.u32(0x5c) + 1);
                    const auto full = b.u32(0x58) << 16;
                    if (b.i32(0x54) >= std::int32_t(full)) {
                        b.set32(0x54, full);
                        b.set32(0x5c, 0);
                    } else {
                        r.field_834a00.at(owner) -= 10;
                    }
                } else {
                    b.set32(0x5c, 0);
                    if (std::int16_t(s.field_75ba10) == b.i32(0)) post_status(s, text_row(text, 40), 0x78);
                }
            }
        }
        if (b.i32(0x54) <= 0) {
            b.set32(0x54, 0);
            if (b.i32(0x9c) <= 0) {
                if (std::int16_t(s.field_66d418) == i) screen.field_4c1dac = 1;
                if (b.i32(0) == std::int16_t(s.field_668ccc)) {
                    if (b.i32(4) == 3) {
                        post_message(s, step.message, text, literal("Mine Depleted."), 0xb4);
                        play_sample(context, 7);
                    } else if (b.i32(4) != 6) {
                        play_sample(context, 1);
                    }
                }
            }
            if (b.i32(8)) destroy_building(context, std::int16_t(i));
        }
        if (b.i32(0) && b.i32(4) != 6) {
            const auto type = b.i32(4), side = b.i32(0x10);
            const auto& rule = rules.at(std::size_t(type));
            const auto damaged = rule.i16(std::size_t(0x1c8 + 2 * side));
            const auto half = b.i32(0x58) / 2;
            if ((b.i32(0x54) >> 16) < half && (b.i32(0x64) >> 16) >= half && damaged)
                lay_tiles(loop, world, b, damaged, damaged);
            if ((b.i32(0x54) >> 16) >= half && (b.i32(0x64) >> 16) < half && damaged)
                lay_tiles(loop, world, b, rule.i16(std::size_t(0x38 + 200 * side)), damaged);
        }
        b.set32(0x64, b.u32(0x54));
    }
    loop.leave();
}

namespace {
// 0x41fff0: copy a line into the report ring, cut at 45 bytes.
void add_report(AlertState& a, const ObjectWorld& world, std::span<const std::uint8_t> line_text) {
    const auto length = crt_strlen(line_text);
    const auto line = (a.write_92ab58 << 8) & 0xffffffff;
    if (line + length + 1 > a.ring_90a5c0.bytes.size() || line + 0x2e > a.ring_90a5c0.bytes.size())
        throw std::runtime_error("Report line outside 0x90a5c0");
    std::copy_n(line_text.begin(), length + 1, a.ring_90a5c0.bytes.begin() + line);
    a.ring_90a5c0.bytes[line + 0x2d] = 0;
    a.write_92ab58 = (a.write_92ab58 + 1) & 3;
    if (a.write_92ab58 == a.read_9d5a44) a.read_9d5a44 = (a.read_9d5a44 + 1) & 3;
    a.text_909500 = game_text_base + 80 * (236 + (world.field_6df3b0 & 3)); // 0x4afbf0
}

// 0x452ba3 and 0x452bba test both side cells of a wide vehicle.
// Only the centre was bounds checked. Preserve a claim in the
// adjacent editor table for later units, orders and macro loads.
std::uint8_t& occupancy_cell(const StepContext& c, std::int32_t cell, const char* site) {
    auto& grid = c.world.mission.grids.coordinate_types;
    if (std::size_t(cell) < grid.size()) return grid[cell];
    auto& editor = c.step.editor;
    auto& tiles = editor.macro_tiles.bytes;
    auto& heights = editor.macro_height.bytes;
    auto& macros = editor.macro_land.bytes;
    const auto address = 0x6d3920u + std::uint32_t(cell);
    if (address - 0x6ce130u < tiles.size()) return tiles[address - 0x6ce130u];
    if (address - 0x6d3914u < editor.field_6d3914.bytes.size()) return editor.field_6d3914.bytes[address - 0x6d3914u];
    if (address - 0x6d7920u < heights.size()) return heights[address - 0x6d7920u];
    if (address - 0x6d7984u < editor.field_6d7984.bytes.size()) return editor.field_6d7984.bytes[address - 0x6d7984u];
    if (address - 0x6d7990u < macros.size()) return macros[address - 0x6d7990u];
    const auto offset = address - 0x6e75c0u;
    auto& s = c.s;
    if (offset / 0x2ef4 < s.rows_6e75c0.size())
        return s.rows_6e75c0[offset / 0x2ef4].bytes[offset % 0x2ef4];
    throw std::runtime_error(site);
}

// Unit callbacks stored at +0xc8 from unit table +0x3c.
void unit_callback(StepContext& context, std::int32_t index) {
    auto& world = context.world;
    auto& u = world.units[std::size_t(index)];
    switch (u.u32(0xc8)) {
    case 0x452f30: case 0x457740:
        return update_carrier(context, std::int16_t(index));
    case 0x4573a0:
        if (u.i16(0x62) == 20) {
            // 0x4573c5 clears only this mobile base's ground marks,
            // including on failure of the placement call at 0x45746b.
            const int x = u.i32(0x18) >> 21, y = u.i32(0x1c) >> 21;
            for (int a = std::max(x - 6, 0); a <= std::min(x + 6, 127); ++a) {
                for (int b = std::max(y - 6, 0); b <= std::min(y + 6, 127); ++b) {
                    auto& cell = world.mission.grids.coordinate_types[std::size_t(a * 128 + b)];
                    if (cell == index + 1) cell = 0;
                }
            }
            if (order_building(context, 0, u.i16(0), std::int16_t(x - 2), std::int16_t(y - 1)) != -1)
                return remove_unit(context, std::int16_t(index));
            u.set16(0x62, 0);
            return;
        }
        if (!u.i16(0) || !u.i16(0xc)) return;
        [[fallthrough]];
    case 0x456d60: case 0x456d70: case 0x456d80:
    case 0x4574d0: case 0x4574e0: case 0x4574f0: case 0x457500: case 0x457510:
    case 0x457b10: case 0x457b20: case 0x457b30: case 0x457bb0:
    case 0x457530: case 0x457540: case 0x457550: case 0x457560:
    case 0x457620: case 0x457610:
    case 0x456e80:
    case 0x454d20:
        update_ground_unit(context, std::int16_t(index));
        return;
    case 0x452f10: // types 12, 26-32 and 39-41
        u.set32(0x64c, 0);
        u.set32(0x648, 0);
        return;
    case 0x457a70: case 0x457a80: case 0x457a90: case 0x457aa0: case 0x457ab0:
    case 0x457ac0: case 0x457ad0: case 0x457ae0: case 0x457af0: case 0x457b00:
    case 0x457520: // type 11
        return;
    default: {
        char message[80];
        std::snprintf(message, sizeof message, "Unported unit update 0x%06x at 0x4525bf", unsigned(u.u32(0xc8)));
        throw std::runtime_error(message);
    }
    }
}
}

void update_vehicles(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& r = s.team_rows;
    auto& grids = world.mission.grids;
    auto& vents = world.mission.objects;
    const auto dt = std::int16_t(s.field_6df0f8);
    auto unit_at = [&](std::int32_t i) -> Unit& {
        if (i < 0 || std::size_t(i) >= world.units.size())
            throw std::runtime_error("Unit index outside the table at 0x451c6b");
        return world.units[std::size_t(i)];
    };
    enter(loop, "UpDateVehicles().");
    r.field_804320.fill(0);
    const auto vent_count = std::int32_t(vents.indoor_count);
    if (vent_count > 100) throw std::runtime_error("Vent count outside the local table at 0x451b9c");
    std::array<std::int32_t, 100> near{}; // EBP-0x2b8
    if (!s.field_6df0f2) {
        s.field_79dde0.bytes.fill(0);
        ++s.field_6df0f2;
    }
    if (std::int16_t(s.field_6e5b38) < 0) return loop.leave();
    bool alarmed = false; // EBP-0x1c
    for (unsigned t = 0; t < 8; ++t) {
        for (unsigned row : {2u, 4u, 5u}) { // 0x9094c0, 0x92ab00, 0x90a240
            auto& c = s.reset.counters_40f5f6[row][t];
            if (std::int32_t(--c) < 0) c = 0;
        }
    }
    for (std::int32_t i = 0; i <= std::int16_t(s.field_6e5b38); ++i) {
        auto& u = unit_at(i);
        if (u.i32(8) > 0 && !u.i16(0)) u.set32(8, u.u32(8) - 1);
        if (!u.i16(0) || !u.i16(0xc)) continue;
        const std::int16_t team = u.i16(0) >= 90 ? 7 : u.i16(0);
        const auto type = u.i16(2);
        const auto carrying = u.u16(0x94);
        const auto& rule = world.tables.units.at(std::size_t(type));
        if (u.i16(0x66e) > 0) u.set16(0x66e, std::uint16_t(u.u16(0x66e) - dt));
        if (u.i16(0x66e) < 0) u.set16(0x66e, 0);
        if ((u.bytes[0x688] & 0x10) && !u.i32(0x2c) && !u.i32(0x30)) ++s.reset.counters_40f5f6[2].at(std::size_t(team));
        if (u.bytes[0x688] & 8) u.set16(0x654, 0);
        if (!rule.u16(0x1c)) {
            if (u.i16(0x6e) == 5) u.set16(0x6e, 4);
            if (u.i16(0x6e) == 8) u.set16(0x6e, 7);
        }
        // 0x451d79: 32 timed states, each with a word counter at +0x68c.
        for (unsigned bit = 0; bit < 32; ++bit) {
            const auto mask = 1u << bit;
            if ((u.u32(0x688) & mask) != mask) continue;
            const auto timer = std::int16_t(u.u16(0x68c + 2 * bit));
            if (timer <= 0) continue;
            const auto left = std::int16_t(timer - dt);
            u.set16(0x68c + 2 * bit, std::uint16_t(left));
            if (left > 0) continue;
            u.set16(0x68c + 2 * bit, 0);
            u.set32(0x688, u.u32(0x688) & ~mask);
            if (bit == 5 || bit == 15) {
                u.set16(0x14, std::uint16_t(rule.u16(0xa) + 2 * u.u16(0xae)));
                const auto full = std::int32_t(std::uint32_t(std::int32_t(u.i16(0x14))) << 16);
                if (u.i32(0x10) > full || bit == 15) u.set32(0x10, std::uint32_t(full));
            }
            if (bit == 16) u.set16(0x652, 0);
        }
        auto& alerts = step.alerts;
        if (team != std::int16_t(s.field_75ba10) && (alerts.field_8464ec == 0 || alerts.field_8464ec == 3) &&
            u.i16(0x62) == 3 && u.i16(0x46) != -1) {
            const auto& target = world.buildings[std::size_t(u.i16(0x46))];
            if (target.i32(0) == std::int16_t(s.field_75ba10)) {
                alerts.field_8464ec = 1;
                alerts.field_7733f8 = 0;
            }
            alerts.field_7733f8 = 0;
        }
        if (u.u16(0x6cc)) {
            if (u.i16(0x62) == 3 || u.i16(0x62) == 2) u.set16(0x62, 0);
            u.set16(0x94, 0);
            u.set32(0x10, u.u32(0x10) - 0x8000);
        }
        if (u.i16(2) == 0x11 && u.i32(0x10) > 0) {
            u.set32(0x10, u.u32(0x10) + 0x2000);
            const auto full = std::int32_t(std::uint32_t(std::int32_t(u.i16(0x14))) << 16);
            if (u.i32(0x10) > full) u.set32(0x10, std::uint32_t(full));
        }
        if (std::int32_t(s.reset.counters_40f5f6[1].at(std::size_t(team))) > 0) u.set32(0x10, u.u32(0x10) - 0x280);
        // 0x451f55: stamp this team's influence every fourth pass.
        if (team == std::int16_t(s.field_6df0f0) && u.u16(0x94) && !((std::int16_t(s.field_6df0f2) ^ i) & 3)) {
            const auto x = (u.i32(0x18) >> 21) / 2, y = (u.i32(0x1c) >> 21) / 2;
            const auto radius = ((std::int32_t(u.i16(0x92)) - 16) >> 5) / 2;
            const auto value = std::int16_t((world.tables.effects.at(std::size_t(u.i16(0x94))).i32(0xc) + 0x10000 + 0x8000) >> 16);
            for (auto a = x - radius; a <= x + radius; ++a) {
                for (auto b = y - radius; b <= y + radius; ++b) {
                    if (a * 64 < 0 || b < 0 || a * 64 >= 0x1000 || b >= 64) continue;
                    const auto cell = std::size_t(2 * (a * 64 + b));
                    s.field_79dde0.set16(cell, std::uint16_t(s.field_79dde0.u16(cell) + value));
                }
            }
        }
        if (s.field_6df138 && team == std::int16_t(s.field_668ccc))
            u.set32(0x10, std::uint32_t(std::int32_t(u.i16(0x14))) << 16);
        if (carrying) ++r.field_804320.at(std::size_t(team));
        if (u.i16(0x672) > 0) {
            u.set16(0x672, std::uint16_t(u.u16(0x672) - dt));
            if (u.i16(0x672) < 0) u.set16(0x672, 0);
        }
        u.set16(0x9a, u.u16(0x98));
        const bool slowed = (u.bytes[0x689] & 2) && (world.field_6df3b0 & 3);
        if (!slowed && u.i16(0x98) > 0) {
            // 0x45210e: the reload counter.
            u.set16(0x98, std::uint16_t(u.u16(0x98) - dt));
            const auto k = std::int32_t(u.i16(0xae)) - 2;
            if (k > 0 && (world.field_6df3b0 & 7) < std::uint32_t(k)) u.set16(0x98, std::uint16_t(u.u16(0x98) - dt));
            if (u.bytes[0x688] & 2) u.set16(0x98, std::uint16_t(u.u16(0x98) - dt));
            if (u.bytes[0x689] & 4) u.set16(0x98, std::uint16_t(u.u16(0x98) - (dt + 1)));
            if (std::int32_t(s.reset.counters_40f5f6[1].at(u.u16(0) & 7)) > 0 && u.i16(0x98) > 8) u.set16(0x98, 8);
            if (u.i16(0x98) < 0) u.set16(0x98, 0);
        }
        // 0x4521ad: clear this unit's occupancy marks around it.
        {
            const auto cx = u.i32(0x18) >> 21, cy = u.i32(0x1c) >> 21;
            const auto reach = ((std::int32_t(std::int16_t(rule.i16(6) >> 5)) + 1) >> 1) + 2;
            for (auto a = cx - reach; a <= cx + reach; ++a) {
                for (auto b = cy - reach; b <= cy + reach; ++b) {
                    if (a * 128 < 0 || b < 0 || a * 128 >= 0x4000 || b >= 128) continue;
                    const auto cell = std::size_t(a * 128 + b);
                    if (std::int32_t(grids.coordinate_types[cell]) - i == 1) grids.coordinate_types[cell] = 0;
                    if (std::int32_t(s.grid_83a4d0[cell]) - i == 1) s.grid_83a4d0[cell] = 0;
                }
            }
        }
        // 0x4522c0: the first local building attacked this pass raises an alarm.
        if (!alarmed && u.u16(0x94) && u.i16(0x46) != -1 && u.i16(0) != std::int16_t(s.field_668ccc) &&
            world.buildings[std::size_t(u.i16(0x46))].i32(0) == std::int16_t(s.field_668ccc) && u.i16(0x62) == 3) {
            if (std::int16_t(s.field_4b97e8) <= 0) {
                if (s.reset.field_9094ac == -1) {
                    s.reset.field_9094ac = 0;
                    s.field_90a9c0 = 0;
                    if (s.field_803c40 == 1) {
                        add_report(step.alerts, world, text_row(text, 34));
                    } else {
                        throw std::runtime_error("Unported multiplayer attack report at 0x452366");
                    }
                }
                alarmed = true;
                play_sample(context, 9);
                post_message(s, step.message, text, text_row(text, 36), 0xc8);
            }
            s.field_4b97e8 = 3000;
        }
        if (u.i16(0x8c) == 1 && u.i16(0x78) != -1) {
            // 0x452409: take the queued order.
            if (u.i16(0xd6) != -1) {
                s.rows_6e75c0.at(std::size_t(u.i16(0xd6))).set16(0, 0xffff);
                u.set16(0xd6, 0xffff);
            }
            u.set16(0x62, u.u16(0x78));
            u.set16(0x40, u.u16(0x7a));
            u.set16(0x42, u.u16(0x7c));
            u.set16(0x46, u.u16(0x7e));
            u.set16(0x48, u.u16(0x80));
            u.set16(0x78, 0xffff);
        }
        if (u.u16(0x674) && !(world.field_6df3b0 & 0x7f)) {
            u.set16(0x676, std::uint16_t(u.u16(0x676) + 1));
            if (u.i16(0x676) > u.i16(0x678)) u.set16(0x676, u.u16(0x678));
        }
        if (world.mission.terrain == 3) {
            for (std::int32_t k = 0; k < vent_count; ++k) {
                if (near[std::size_t(k)]) continue;
                auto dx = vents.indoor_x[std::size_t(k)], dy = vents.indoor_y[std::size_t(k)];
                if (dx == -1) continue;
                dx = std::abs(dx - (u.i32(0x18) >> 21));
                dy = std::abs(dy - (u.i32(0x1c) >> 21));
                if (dx < 6 && dy < 6) near[std::size_t(k)] = 1;
            }
        }
        // 0x45258f: the type callback, run twice when hasted.
        if (!slowed && !(u.bytes[0x689] & 0x80)) {
            if (u.bytes[0x688] & 1) unit_callback(context, i);
            if (!u.i16(0) || !u.i16(0xc)) continue;
            if (u.bytes[0x689] & 4) unit_callback(context, i);
            if (!u.i16(0) || !u.i16(0xc)) continue;
            record(loop, "(*Vehicles[i].update)(i)");
            unit_callback(context, i);
        }
        if (!u.i16(0) || !u.i16(0xc)) continue;
        u.set16(0x66a, 4);
        // 0x452714: reveal around units the local side can see.
        bool seen = u.i16(0) == std::int16_t(s.field_75ba10);
        if (u.i16(0x62) == 3) {
            if (u.i16(0x48) != -1) seen = true;
            if (u.i16(0x46) != -1) seen = true;
        }
        if (u.i16(0xa0) != -1 && unit_at(u.i16(0xa0)).i16(0) == std::int16_t(s.field_75ba10)) seen = true;
        if (seen) {
            auto sight = std::int32_t(rule.i16(0x12));
            if (!u.i32(0x2c) && !u.i32(0x30) && !u.i16(0x62) && ++sight > 16) sight = 16;
            const auto scale = s.field_6cc850;
            const auto bx = (u.i32(0x18) >> 21) - 5 * scale, by = (u.i32(0x1c) >> 21) - 5 * scale;
            for (std::int32_t a = 0; a < 11 * scale; ++a) {
                for (std::int32_t b = 0; b < 11 * scale; ++b) {
                    const auto x = bx + a, y = by + b;
                    if (x < 0 || y < 0 || x >= 128 || y >= 128) continue;
                    const auto mask = world.tables.visibility_masks.bytes.at(std::size_t((sight * 11 + b / scale) * 11 + a / scale));
                    if (!mask) continue;
                    const auto cell = std::size_t(x * 128 + y);
                    if (!(grids.grid_66da10[cell] & 1))
                        redraw_area(loop, world, std::int16_t(x - 1), std::int16_t(y - 1), 3, 3);
                    grids.grid_66da10[cell] = mask;
                    const auto light = std::uint16_t(grids.grid_672d80[2 * cell] | grids.grid_672d80[2 * cell + 1] << 8);
                    if (light <= 0xfe) {
                        auto next = std::uint16_t(light + (world.tables.sight_fade.bytes.at(std::size_t(b / scale * 11 + a / scale)) >> 3));
                        if (next > 0xfe) next = 0xfe;
                        grids.grid_672d80[2 * cell] = std::uint8_t(next);
                        grids.grid_672d80[2 * cell + 1] = std::uint8_t(next >> 8);
                    }
                    const auto packed = world.mission.inverse[cell];
                    const auto dest = std::size_t(std::int16_t(packed) * 128 + std::int16_t(packed >> 16));
                    s.grid_85a760.at(dest) = s.grid_6e0e80.at(dest);
                }
            }
        }
        if (!u.i16(0x62)) {
            u.set32(0x648, u.u32(0x648) + std::uint32_t(std::int32_t(dt)));
            u.set32(0x64c, 0);
        } else {
            u.set32(0x648, 0);
        }
        if (rule.u16(0x1c) && (std::int32_t(std::int16_t(u.i16(0x14) / 3)) << 16) >= u.i32(0x10) && u.i32(0x38) > 0 &&
            u.i32(0x10) < 0x30000) {
            u.set32(0x38, u.u32(0x38) - (std::uint32_t(std::int32_t(dt)) << 12));
            if (u.i32(0x38) <= 0) u.set32(0x10, 0);
        }
        if (u.i32(0x10) <= 0) {
            if (u.i16(0) == std::int16_t(s.field_668ccc)) {
                play_sample(context, 24);
                if (u.i16(2) != 0 && u.i16(2) != 1)
                    post_status(s, text_row(text, 37), 0xb4);
                else
                    post_message(s, step.message, text, literal("Ore Carier Destroyed."), 0xb4);
            }
            destroy_unit(context, std::int16_t(i));
        } else if (u.i16(0x62) != 0x14 && u.i16(0xc)) {
            // 0x452b24: occupancy marks, ground on 0x6d3920, air on 0x83a4d0.
            auto x = u.i32(0x18) >> 21, y = u.i32(0x1c) >> 21;
            const auto mark = std::uint8_t(i + 1);
            auto claim = [&](std::uint8_t& cell) { if (!cell) cell = mark; };
            if (x >= 0 && y >= 0 && x < 128 && y < 128) {
                const auto cell = x * 128 + y;
                if (!u.i32(0x38)) {
                    claim(grids.coordinate_types[std::size_t(cell)]);
                    if (rule.u16(0x1c)) {
                        claim(occupancy_cell(context, cell - 128, "Unknown left mark at 0x452ba3"));
                        claim(occupancy_cell(context, cell + 128, "Unknown right mark at 0x452bba"));
                    }
                } else {
                    claim(s.grid_83a4d0[std::size_t(cell)]);
                }
            }
            if (u.i32(0x2c) < 0) --x;
            if (u.i32(0x2c) > 0) ++x;
            if (u.i32(0x30) < 0) --y;
            if (u.i32(0x30) > 0) ++y;
            if (x >= 0 && y >= 0 && x < 128 && y < 128) {
                const auto cell = std::size_t(x * 128 + y);
                claim(!u.i32(0x38) ? grids.coordinate_types[cell] : s.grid_83a4d0[cell]);
            }
        }
        if (u.i16(0)) {
            u.set16(0xa0, 0xffff);
            u.set16(0xa2, 0xffff);
        }
    }
    s.field_4b97e8 = std::uint16_t(s.field_4b97e8 - dt);
    if (std::int16_t(s.field_4b97e8) < 0) s.field_4b97e8 = 0;
    if (!alarmed && std::int16_t(s.field_4b97e8) > 1000) s.field_4b97e8 = 1000;
    if (++s.field_6df0f2 == 5) {
        s.field_6df0f2 = 0;
        const auto slot = std::size_t(std::int16_t(s.field_6df0f0)) * 0x2000;
        if (slot + 0x2000 > s.field_78fde0.bytes.size()) throw std::runtime_error("Influence slot outside the table at 0x452cf9");
        std::copy_n(s.field_79dde0.bytes.begin(), 0x2000, s.field_78fde0.bytes.begin() + std::ptrdiff_t(slot));
        if (std::int16_t(++s.field_6df0f0) > 6) s.field_6df0f0 = 1;
    }
    if (world.mission.terrain == 3) {
        // 0x452d23: vents near units heat up, others cool, three ticks a step.
        for (std::int32_t k = 0; k < vent_count; ++k) {
            const auto x = vents.indoor_x[std::size_t(k)], y = vents.indoor_y[std::size_t(k)];
            if (x == -1) continue;
            const auto cell = std::size_t(2 * (x * 128 + y));
            auto heat = std::int32_t(world.layers.ovl.at(cell + 1));
            auto& frame = vents.indoor_frame[std::size_t(k)];
            frame += dt;
            if (frame < 3) continue;
            frame -= 3;
            if (near[std::size_t(k)] == 1) {
                if (!heat) world.audio.positional_effect_on(62, 6, std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e), std::int16_t(x), std::int16_t(y));
                if (++heat > 31) heat = 31;
            } else {
                if (heat == 31) world.audio.positional_effect_on(63, 6, std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e), std::int16_t(x), std::int16_t(y));
                if (--heat < 0) continue;
            }
            world.layers.ovl.at(cell + 1) = std::uint8_t(heat);
            redraw_area(loop, world, x, y, 4, 4);
        }
    }
    loop.leave();
}

void update_pass(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    // 0x41866f: unless paused, a positive speed 0x507478 runs the updates
    // when the countdown 0x80315e reaches zero; zero or a negative speed
    // runs them 1 - speed times.
    if (!palette.field_7ffe50) {
        auto update = [&] {
            // Both earlier passes can raise 0x804310 by calling 0x429de0.
            ObjectView view(s, world, screen);
            record(loop, "UpDateBuildings().");
            update_buildings(context);
            record(loop, "UpDateVehicles().");
            update_vehicles(context);
            record(loop, "UpDateEffects().");
            world.update(std::int16_t(s.field_6df0f8), &context);
        };
        // 0x418765/0x418870: teams with a 0x9d6340 dword pay 0x90a26c.
        auto charge = [&](bool repeat) {
            for (unsigned team = 0; team < 8; ++team)
                if (s.reset.counters_40f5f6[10][team]) {
                    auto& credits = step.globals.field_9e2550[team];
                    credits -= s.commands.field_90a26c;
                    if (repeat) step.visible_ebx = credits; // 0x418886
                }
        };
        if (std::int16_t(s.field_507478) > 0) {
            if (!--s.field_80315e) {
                update();
                ++s.field_8351d0;
                s.field_80315e = s.field_507478;
                charge(false);
            }
        } else {
            s.field_80315e = std::uint16_t(-s.field_507478);
            for (std::int32_t n = 0; n <= std::int16_t(s.field_80315e); ++n) {
                update();
                ++s.field_8351d0;
                charge(true);
            }
        }
    }
    mark_frame(s); // 0x4188ac
    step.field_4d858c = 0xe;
    list.count = 0;
    if (std::int16_t(settings.field_5474a0) > 1) step.field_4d8580 = 1;
}
// 0x41eab0. Buildings stamp their footprint on the radar while +0x98
// counts down (only when 0x668cce is zero, which also holds the count),
// dead ones restore the ground while +0x9c counts down, and visible
// sprites are queued. Buildings at a third of their hit points smoke.
void draw_buildings(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto count = [&] { return std::int32_t(std::int16_t(s.field_83a402)); };
    if (count() < 0) return;
    queue.bottom(std::int16_t((screen.field_7166a4 << 5) + screen.field_85e768)); // 0x493090
    ObjectView view(s, world, screen);
    auto& grids = world.mission.grids;
    auto inverse = [&](std::int32_t cell) {
        if (cell < 0 || std::size_t(cell) >= world.mission.inverse.size())
            throw std::runtime_error("Cell outside 0x77b770 at 0x41ebe2");
        return world.mission.inverse[std::size_t(cell)];
    };
    auto byte = [](auto& grid, std::int32_t index) -> auto& {
        if (index < 0 || std::size_t(index) >= grid.size())
            throw std::runtime_error("Radar index outside its grid at 0x41eab0");
        return grid[std::size_t(index)];
    };
    for (std::int16_t i = 0; i <= count(); ++i) {
        if (std::size_t(i) >= world.buildings.size())
            throw std::runtime_error("Building index outside the table at 0x41eb28");
        auto& b = world.buildings[std::size_t(i)];
        if (!b.i32(0) || !b.i32(8)) continue;
        const std::int32_t x = b.i16(0x18), y = b.i16(0x1c), w = b.i16(0x20), h = b.i16(0x24);
        if (const auto marks = b.i32(0x98); marks > 0 && !s.field_668cce) {
            const auto team = std::int32_t(b.i16(0));
            if (team < 0 || std::size_t(team) >= world.teams.bytes.size())
                throw std::runtime_error("Team colour outside 0x4b0ca0 at 0x41ebcc");
            const auto colour = world.teams.bytes[std::size_t(team)];
            for (std::int16_t a = 0; a < w; ++a)
                for (std::int16_t c = 0; c < h; ++c) {
                    const auto cell = (a + x) * 128 + y + c;
                    const auto e = inverse(cell);
                    const auto col = std::int32_t(e & 0xfff), row = std::int32_t(std::int16_t(e >> 16));
                    const auto dest = col * 128 + row;
                    const auto mask = byte(grids.grid_66da10, cell);
                    byte(s.grid_6e0e80, dest) = colour;
                    auto& seen = byte(s.grid_85a760, dest);
                    if ((mask & 1) && mask != 5) seen = colour;
                    else if (!mask) seen = 0x9f;
                    else seen = palette.shades[55].bytes[byte(s.grid_7f7e30, row * 128 + col)]; // 0x759fd0
                }
            b.set32(0x98, std::uint32_t(marks - 1));
        }
        if (const auto clears = b.i32(0x9c); clears > 0 && b.i32(0x54) <= 0) {
            for (std::int16_t a = 0; a < w; ++a)
                for (std::int16_t c = 0; c < h; ++c) {
                    const auto cell = (a + x) * 128 + y + c;
                    const auto e = inverse(cell);
                    const auto row = std::int32_t(std::int16_t(e >> 16));
                    const auto col = std::int32_t(std::int16_t(e & 0xfff));
                    if (!s.field_668cce) {
                        const auto ground = byte(s.grid_7f7e30, row * 128 + col);
                        const auto mask = byte(grids.grid_66da10, cell);
                        const auto dest = col * 128 + row;
                        byte(s.grid_6e0e80, dest) = ground;
                        auto& seen = byte(s.grid_85a760, dest);
                        if ((mask & 1) && mask != 5) seen = ground;
                        else if (!mask) seen = 0;
                        else seen = palette.shades[55].bytes[ground]; // 0x759fd0
                    }
                    byte(s.grid_78bdd0, row * 128 + col) = 0;
                }
            b.set32(0x9c, std::uint32_t(clears - 1));
        }
        if (const auto sprite = b.u32(0x3c); !sprite) {
            if (b.u32(0x40)) {
                redraw_area(loop, world, std::int16_t(x - 1), std::int16_t(y - 1), std::int16_t(w + 3), std::int16_t(h + 1));
                b.set32(0x40, 0);
            }
        } else {
            const auto frame = b.i16(0x44);
            const auto dx = std::int16_t(b.u16(0x48) - std::uint16_t(s.field_7168ce << 5));
            const auto dy = std::int16_t(b.u16(0x4c) - std::uint16_t(s.field_71693e << 5));
            const auto right = std::int32_t(std::int16_t(screen.field_80315c)) << 5;
            const auto bottom = std::int32_t(std::int16_t(screen.field_7166a4)) << 5;
            // Map tiles (0x4932f0) start on screen; other sprites (0x493920) may overlap by 80.
            const std::int16_t edge = sprite == std::uint32_t(tiles.bank) ? 0 : -80;
            if (dx >= edge && dy >= edge && right > dx && bottom > dy) {
                queue.animation(sprite, frame, dx, dy);
                redraw_area(loop, world, std::int16_t(x - 1), std::int16_t(y - 1), std::int16_t(w + 1), std::int16_t(h + 1));
            }
            b.set32(0x40, sprite);
        }
        // 0x41ef33: smoke (effect 26) below a third and a quarter of full strength.
        const auto type = b.i32(4), hp = b.i32(0x54), full = b.i32(0x58);
        if (type == 6 || hp <= 0) continue;
        if (std::int32_t(std::uint32_t(full / 3) << 16) < hp) continue;
        const auto px = std::int16_t(x << 5), py = std::int16_t(y << 5);
        const auto wide = std::int16_t(w << 5), tall = std::int16_t(h << 5);
        auto sx = std::int16_t((i & 15) + wide / 2 - 7);
        const auto sy = std::int16_t((px & 15) + tall / 2 - 15);
        if (type == 2) sx = std::int16_t(sx - 12);
        if ((world.random.draw() & 7) > 3)
            world.create(0x1a, 1, std::int16_t(sx + px), std::int16_t(sy + py), -1, -1);
        if (std::int32_t(std::uint32_t(full / 4) << 16) < hp) continue;
        if (wide <= 64 && (tall <= 64 || (world.random.draw() & 7) <= 3)) continue;
        const auto offset = std::int16_t((py & 15) + std::int16_t(wide / 3) + 0x1a);
        world.create(0x1a, 1, std::int16_t(offset + px), std::int16_t(offset + py), -1, -1);
    }
}

void draw_pass(StepContext& context, std::uint32_t draw) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (palette.field_7ffe50) return; // 0x4188da: paused frames continue at 0x418b2e
    step.drag = {};
    draw_buildings(context);          // 0x4188e7
    // 0x4188ec calls 0x41eaa0, which returns at once.
    record(loop, "DrawVehicles().");
    draw_vehicles(context);
    record(loop, "DrawEffects().");
    {
        ObjectView view(s, world, screen);
        world.collect(list, queue, {s.field_668cce, screen.field_71a2d8, screen.field_66cdc8,
                                    screen.field_66d194, settings.field_5474a0}); // 0x42de70
    }
    record(loop, "DrawBits().");
    draw_bits(context);
    s.field_4d857c = 0;
    if (draw) {
        record(loop, "SortDrawList().");
        const auto result = list.sort(step.visible_edi, step.visible_ebx); // 0x4189e9
        step.visible_edi = result.edi;
        step.visible_ebx = result.ebx;
        record(loop, "DrawSortedDrawList().");
        draw_sorted(context);
        queue.fog(step.bank_763370, 0x672d80); // 0x493840
    }
    lights(context); // 0x4259d0
    step.field_4d858c = 0x1f;
    step.field_4d8580 = 0;
    // PUSH EDI at 0x41df01 aliases ESP+0x10 in the later call
    // to 0x460680. Shift skips both backup stores at 0x460c16.
    step.drag.player = step.visible_edi;
    step.drag.pinned = step.visible_ebx; // 0x41df10 -> PUSH EBX at 0x49d4ca
    update_visible(context); // 0x41ded0
    step.field_4d858c = 0xe;
}

void update_visible(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    static constexpr char name[] = "UpDateVisible()";
    loop.enter({reinterpret_cast<const std::uint8_t*>(name), sizeof name});
    const auto camx = std::int32_t(std::int16_t(s.field_7168ce)), camy = std::int32_t(std::int16_t(s.field_71693e));
    const auto right = std::min(std::int32_t(std::int16_t(screen.field_80315c)) + camx, 0x80);
    const auto bottom = std::min(std::int32_t(std::int16_t(screen.field_7166a4)) + camy, 0x80);
    queue.bottom(0x1e0); // 0x493090(0, 0, 0x280, 0x1e0)
    auto& grids = world.mission.grids;
    for (auto x = camx; x < right; ++x)
        for (auto y = camy; y < bottom; ++y) {
            const auto cell = x * 128 + y;
            if (cell < 0 || std::size_t(cell) >= grids.grid_70e620.size())
                throw std::runtime_error("Cell outside 0x70e620 at 0x41dfaf");
            if (auto& count = grids.grid_70e620[std::size_t(cell)]; count) --count;
        }
    if (std::int16_t(world.mission.terrain) != 3 && step.field_4af7a4 + 40 < step.field_753414 && world.mode_83e4d0 != 2) {
        step.field_4af7a4 = step.field_753414;
        for (std::size_t cell = 0; cell < 0x4000; ++cell) {
            auto* light = &grids.grid_672d80[2 * cell];
            auto value = std::uint16_t(light[0] | light[1] << 8);
            if (value < 0xff && value) {
                --value;
                light[0] = std::uint8_t(value);
                light[1] = std::uint8_t(value >> 8);
            }
            if (!value) {
                grids.grid_66da10[cell] = 0;
                light[0] = light[1] = 0;
            }
        }
    }
    loop.leave();
}

namespace {
// 0x4654b0: a progress bar of up to 48 pixels.
void panel_bar(DrawQueue& queue, const MissionScreen& screen, std::uint32_t bank, std::int16_t current,
               std::int16_t maximum, std::int16_t x, std::int16_t y) {
    if (current < 0) current = 0;
    if (current > maximum) current = maximum;
    if (maximum <= 0) return;
    if (std::int32_t(std::int16_t(screen.field_85e774)) - 13 < y) return;
    const auto h = std::int16_t(0x30 + -(std::int32_t(current) * 48) / maximum);
    if (h <= 0 || h > 0x30) return;
    queue.animation7(bank, 0, x, y); // 0x4939c0
    queue.box(std::int16_t(x - h + 0x32), std::int16_t(y + 2), h, 6, 0x9d); // 0x4935e0
}

// GameText rows behind the name pointers at 0x4afae0 (0x4afb98 is entry 46).
unsigned name_row(std::int32_t v) {
    if (v < 0 || v > 52) throw std::runtime_error("Name index outside 0x4afae0 at 0x41f679");
    return v < 25 ? 211u + unsigned(v) : 377u + unsigned(v);
}
}

void panel_pass(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    mark_frame(s); // 0x4011a0
    record(loop, "UpDateBuildingPanel().");
    step.field_4d858c = 0xe;
    update_building_panel(context); // 0x41f090
}

void update_building_panel(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    static constexpr char name[] = "UpDateBuildingPanel().";
    loop.enter({reinterpret_cast<const std::uint8_t*>(name), sizeof name});
    const auto player = std::int32_t(std::int16_t(s.field_668ccc));
    const auto p = std::size_t(player);
    auto& rows = s.team_rows;
    auto& input = s.input;
    const auto terrain3 = std::int16_t(world.mission.terrain) == 3;
    auto row = [&](unsigned index) { return text_row(text, index); };
    step.drag.headquarters = step.visible_edi; // PUSH EDI at 0x41f0c1
    // 0x41f0f1: 0x4c1dac is set to one, so this always runs.
    screen.field_4c1dac = 1;
    screen.field_8464e0 = 0xffff;
    queue.animation12(step.bank_719fa0, 0, 0, std::int16_t(std::int32_t(std::int16_t(screen.field_7166a4)) << 5)); // 0x493b00
    --screen.field_4c1dac;
    screen.field_8464e0 = 0;
    auto x = std::int32_t(std::int16_t(screen.field_7733b2));
    const auto top = std::int16_t(screen.field_7733ae);
    if (terrain3) {
        if (has_indoor_weapons(context)) {
            for (std::int16_t i = 0; i < 3; ++i) {
                queue.animation(step.bank_803438, std::int16_t(2 - i), std::int16_t(x), top); // 0x4932f0
                x += 0x34;
            }
        }
    } else {
        static constexpr std::array<std::int16_t, 7> types{0, 5, 9, 13, 19, 11, 18};  // 0x4aa268
        static constexpr std::array<std::int16_t, 7> frames{1, 11, 0, 13, 8, 9, 14}; // 0x4aa278
        for (std::size_t i = 0; i < 7; ++i) {
            const auto k = std::size_t(std::int32_t(std::int16_t(s.field_75ba10)) * 80 + types[i]);
            if (!rows.field_834a80.at(k) || std::int16_t(rows.field_852b20.at(k)) == -1) continue;
            queue.animation(step.bank_6ce120, frames[i], std::int16_t(x), top); // 0x4932f0
            queue.animation7(step.bank_7733a0, 0, std::int16_t(x), top);       // 0x4939c0
            const auto b = std::int16_t(rows.field_852b20.at(k));
            if (b != -1) {
                if (std::size_t(b) >= world.buildings.size()) throw std::runtime_error("Building row outside the table at 0x41f2a7");
                const auto& building = world.buildings[std::size_t(b)];
                const auto state = building.i32(0x68);
                if (state == 2 || state == 4 || state == 0x388) {
                    const auto total = building.i32(0x70);
                    panel_bar(queue, screen, step.bank_7733a0, std::int16_t(total - building.i32(0x6c)),
                              std::int16_t(total), std::int16_t(x), top);
                    if (state == 4 || state == 0x388)
                        queue.text(step.fonts, row(276), step.bank_6683e0, std::int16_t(x + 10), top); // 0x8645a0
                }
            }
            x += 0x34;
        }
    }

    // 0x41f340: four buttons; the sound for button i is 0x4650 + 4000 i.
    std::int32_t bx = 7;
    const auto by = (std::int32_t(std::int16_t(screen.field_7166a4)) << 5) + 0x30;
    auto& buttons = s.reset.counters_40f5c0[7]; // 0x9d5aa0
    for (std::size_t i = 0; i < 4; ++i) {
        const auto mx = std::int32_t(std::int16_t(input.x)), my = std::int32_t(std::int16_t(input.y));
        if (input.pressed && std::int16_t(rows.field_716d70.at(p)) != -1 && !terrain3 && mx >= bx && bx + 8 > mx &&
            by <= my && by + 8 > my) {
            if (buttons[i] == 0) {
                if (i == 0) {
                    buttons[i] = 1;
                    play_sample(context, 33, 64, 18000 + 3360 * unsigned(i)); // 0x859614
                }
            } else if (buttons[i] == 1) {
                buttons[i] = 2;
                if (i <= 2) {
                    buttons[i + 1] = 1;
                    play_sample(context, 33, 64, 18000 + 3360 * unsigned(i));
                } else {
                    play_sample(context, 33, 64, 18000 + 3360 * unsigned(i));
                    create_unit_in_step(context, 0xa6, std::int16_t(player), 0, 0, 0); // 0x41f495
                }
            }
        }
        if (buttons[i] == 0) queue.animation(step.bank_83a340, 3, std::int16_t(bx), std::int16_t(by));
        if (buttons[i] == 1) queue.animation(step.bank_83a340, 4, std::int16_t(bx), std::int16_t(by));
        if (buttons[i] == 2) queue.animation(step.bank_83a340, 0, std::int16_t(bx), std::int16_t(by));
        bx += 9;
    }

    // 0x41f50f: the build queues.
    world.mark_rectangle(std::int16_t(s.field_7168ce + (0x1cc >> 5)), std::int16_t(s.field_71693e), 6, 2); // 0x41e900
    if (std::int16_t(settings.field_5474a0) > 1) queue.animation9(step.bank_6724a4, 0, 0x1c6, 0); // 0x493ab0
    else queue.animation(step.bank_6724a4, 0, 0x1c6, 0);                                    // 0x4932f0
    auto& building = s.reset.counters_40f5f6[4]; // 0x92ab00
    auto& waiting = s.reset.counters_40f5f6[5];  // 0x90a240
    auto& queued = s.reset.counters_40f5f6[6];   // 0x9d62e0
    auto& shown = s.reset.counters_40f5f6[7];    // 0x9d49d0
    if (std::int32_t(waiting.at(p)) > 0) queue.rectangle(0x1ca, 0x33, 0x26c, 0x56, -1); // 0x493550
    std::int32_t sx = 0x1cc;
    for (std::int32_t i = 0; i < 5; ++i) {
        const auto mx = std::int32_t(std::int16_t(input.x)), my = std::int32_t(std::int16_t(input.y));
        const auto v = std::int16_t(s.field_75ba20.at(std::size_t(i + player * 8)));
        if (v != -1) {
            auto frame = std::int32_t(v);
            if (frame >= 25) --frame;
            if (building.at(p)) frame = std::int32_t(world.field_6df3b0 & 15);
            queue.animation9(step.bank_6ccad0, std::int16_t(frame), std::int16_t(sx), 2); // 0x493ab0
            if (step.field_4c1dd4 == -1 && mx >= sx && my >= 2 && sx + 0x1f > mx && my <= 0x24) {
                const auto label = building.at(p) ? 423u : name_row(v);
                queue.text(step.fonts, row(label), step.bank_6683e0, 0x1d0, 0x25); // 0x4945a0
                if (input.left && s.field_7fbe44 == 0xffffffff && !building.at(p) && s.field_77b762 != 5) {
                    s.field_7fbe44 = std::uint32_t(i);
                    step.field_9e2574 = player;
                }
            }
        } else if (building.at(p)) {
            queue.animation9(step.bank_6ccad0, std::int16_t(world.field_6df3b0 & 15), std::int16_t(sx), 2);
        }
        if (std::int32_t(waiting.at(p)) > 0) {
            --waiting.at(p);
            const auto owner = std::int32_t(queued.at(p));
            const auto w = std::int16_t(s.field_75ba20.at(std::size_t(i + owner * 8)));
            if (w != -1) {
                auto frame = std::int32_t(w);
                if (frame >= 25) --frame;
                queue.animation9(step.bank_6ccad0, std::int16_t(frame), std::int16_t(sx), 0x34);
                if (step.field_4c1dd4 == -1 && shown.at(p)) // 0x41f794, same slot
                    step.drag.player = std::uint32_t(mx);
                if (step.field_4c1dd4 == -1 && shown.at(p) && mx >= sx && my >= 0x34 && sx + 0x1f > mx && my <= 0x56) {
                    queue.text(step.fonts, row(name_row(w)), step.bank_6683e0, 0x1d0, 0x57);
                    if (input.left && s.field_7fbe44 == 0xffffffff && s.field_77b762 != 5) {
                        s.field_7fbe44 = std::uint32_t(i);
                        step.field_9e2574 = std::int32_t(queued.at(p));
                    }
                }
            }
        }
        sx += 0x20;
    }

    // 0x41f841: the side icon and its tooltip.
    const auto h = std::int32_t(std::int16_t(screen.field_7166a4)) << 5;
    const auto side = rows.field_835260.at(p);
    if (side <= 5) {
        // 0x41f86d and the five other cases push the Y argument in
        // EAX. Its high word is zero after the unsigned side test.
        step.drag.unit = std::uint16_t(h + 0x18);
        queue.animation(step.banks_9d5a54[5 - side], std::int16_t(step.field_4af82c), 0x50, std::int16_t(h + 0x18)); // 0x493880
    }
    step.field_4af82c = (step.field_4af82c + 1) & 0x1f;
    const auto mx = std::int32_t(std::int16_t(input.x)), my = std::int32_t(std::int16_t(input.y));
    if (mx >= 0x50 && h + 0x18 <= my && mx < 0x70 && h + 0x38 >= my) {
        const std::array<CrtArg, 1> args{CrtArg(side)};
        crt_sprintf(step.alerts.scratch_90a9d0.bytes, format_row(text, 277), args); // 0x8645f0
        queue.text(step.fonts, step.alerts.scratch_90a9d0.bytes, step.bank_6683e0, 4, std::int16_t(h - 0x29));
        if (side > 7) throw std::runtime_error("Side name outside 0x4baee8 at 0x41f9d6");
        queue.text(step.fonts, row(197 + side), step.bank_6683e0, 4,
                   std::int16_t((std::int32_t(std::int16_t(screen.field_7166a4)) - 1) << 5));
        step.drag.unit = 2; // PUSH 2 at 0x41f9ee
        world.mark_rectangle(std::int16_t(s.field_7168ce),
                             std::int16_t(screen.field_7166a4 + s.field_71693e - 2), 5, 2); // 0x41e900
    }
    loop.leave();
}

// Computer orders and local placement, 0x418b78..0x4190bc.
namespace {
// Pool nodes of 0x5bdbf0 (100 bytes) by guest address.
Record<100>& pool_node(MissionStart& s, std::uint32_t address, const char* where) {
    const auto offset = address - 0x5bdbf0u;
    if (address < 0x5bdbf0u || offset % 100 || offset / 100 >= s.pool.size()) throw std::runtime_error(where);
    return s.pool[offset / 100];
}

template <typename Records>
auto& record_at(Records& records, std::uint32_t base, std::uint32_t stride, std::uint32_t address, const char* where) {
    const auto offset = address - base;
    if (address < base || offset % stride || offset / stride >= records.size()) throw std::runtime_error(where);
    return records[offset / stride];
}

// The 16.16 division idiom (shrd 16, sar 16, idiv): (dividend << 16) / divisor.
std::int32_t fixed_divide(std::int32_t dividend, std::int32_t divisor, const char* where) {
    const auto wide = std::int64_t(dividend) * 65536;
    if (!divisor) throw std::runtime_error(where);
    const auto quotient = wide / divisor;
    if (quotient < INT32_MIN || quotient > INT32_MAX) throw std::runtime_error(where);
    return std::int32_t(quotient);
}

// The two jump tables of 0x468300 (index bytes 0x468564/0x4685cc, case
// order 1, 2, 0, 3, 4, ...): type word -> class of 0x4b5ef0 + 80 * class.
std::int32_t combat_class(std::int32_t type) {
    switch (type) {
    case 2: return 1;
    case 15: return 2;
    case 18: return 0;
    case 20: return 3;
    case 31: return 4;
    case 33: return 5;
    case 34: return 6;
    case 35: return 7;
    case 38: return 8;
    case 39: return 9;
    case 40: return 10;
    case 41: return 11;
    case 42: return 12;
    case 43: return 13;
    default: return 0;
    }
}

// 0x468300(unit) (768 FPO bytes): the unit's combat value.
std::int32_t combat_value(MissionStart& s, const ObjectWorld& world, std::int16_t index) {
    if (index < 0 || std::size_t(index) >= world.units.size())
        throw std::runtime_error("Unit outside 0x67fe10 at 0x468321");
    const auto& unit = world.units[std::size_t(index)];
    std::int32_t health = 0, weight = 1;
    if (const auto hp = unit.i32(0x10))
        health = fixed_divide(std::int32_t(std::uint32_t(hp) + 1u), (std::int32_t(unit.i16(0x14)) << 16) + 1, "Divide error at 0x468352");
    if (const auto w = unit.i16(0x96))
        weight = fixed_divide(std::int32_t(world.tables.units[19].i16(0x1a)) /* 0x4c0e16 */ << 16,
                              std::int32_t(w) << 16, "Divide error at 0x468395");
    if (!weight) weight = 0x10000;
    const auto& classes = world.tables.field_4b5ee8; // 0x4b5ef0 = +8
    const auto attack = classes.i32(8 + 80 * unsigned(combat_class(unit.i16(0x94))));
    const auto defence = classes.i32(8 + 80 * unsigned(combat_class(world.tables.units[19].i16(0x16)))); // 0x4c0e12
    const auto ratio = fixed_divide(attack, defence, "Divide error at 0x4684db");
    auto value = std::int32_t(std::uint32_t(weight >> 8) * std::uint32_t(ratio >> 8)) >> 8;
    value = std::int32_t(std::uint32_t(value) * std::uint32_t(health >> 8));
    bool boost = unit.u32(0x688) & 0x400;
    if (!boost) {
        const auto team = unit.i16(0);
        auto& counters = s.reset.counters_40f5f6[1]; // 0x9d5a70
        // 0x468508 sign-extends the full owner, including indoor
        // owners 90+n. Their boost reads land in the 0x40d448 palette.
        const auto address = 0x9d5a70 + 4 * team;
        if (team >= 0 && std::size_t(team) < counters.size())
            boost = std::int32_t(counters[std::size_t(team)]) > 0;
        else if (address >= 0x9d5af0 && address < 0x9d5ef0)
            boost = s.palette_9d5af0.i32(unsigned(address - 0x9d5af0)) > 0;
        else throw std::runtime_error("Team outside 0x9d5a70 at 0x46850f");
    }
    if (boost) value = std::int32_t(std::uint32_t(value) << 4);
    return value >> 2;
}

// 0x468600(team, x, y, node) (320 FPO bytes): the strength of every unit
// within reach of (x, y), summed by band into the node's own (+0x20..)
// and enemy (+0x14..) slots; node +0x8 keeps the last enemy unit node.
void rate_position(MissionStart& s, const ObjectWorld& world, std::int16_t team, std::int32_t x, std::int32_t y,
                   Record<100>& node) {
    for (unsigned field : {0x14u, 0x8u, 0x20u, 0x18u, 0x24u, 0x1cu, 0x28u}) node.set32(field, 0);
    const auto teams = std::int16_t(s.field_834f88);
    for (std::int16_t t = 1; t <= teams; t = std::int16_t(t + 1)) {
        if (std::size_t(t) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x468643");
        for (auto address = s.rows_5bbd40[std::size_t(t)].u32(0x10); address;) {
            auto& other = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x468651");
            const auto& unit = record_at(world.units, 0x67fe10u, 0x6d0u, other.u32(0xc), "Unit outside 0x67fe10 at 0x468654");
            const auto owner = unit.i16(0);
            if (owner >= 1 && owner <= teams && !(unit.u32(0x688) & 0x10000)) {
                const std::int32_t d = distance(std::int16_t(x), std::int16_t(y), std::int16_t(unit.i32(0x18) >> 21),
                                                std::int16_t(unit.i32(0x1c) >> 21));
                int band = 0;
                if (std::int32_t(unit.i16(0x92)) > d * 32) band = 3;
                else if (d < 5) band = 1;
                else if (d < 7) band = 2;
                else if (d < 10) band = 3;
                const auto value = other.u32(0x2c);
                const unsigned first = t == team ? 0x20u : 0x14u;
                for (int k = band - 1; k >= 0; --k)
                    node.set32(first + 4 * unsigned(k), node.u32(first + 4 * unsigned(k)) + value);
                if (band && t != team) node.set32(0x8, address);
            }
            address = other.u32(0x4);
        }
    }
}

// 0x468740(team) (160 FPO bytes): rate every unit of the team (row +0x10,
// linked at +4) into node +0x2c, then every node of its combined list
// (row +0x8, linked at +0) at the node's position.
void rate_team(MissionStart& s, const ObjectWorld& world, std::int16_t team) {
    const auto& row = s.rows_5bbd40.at(std::size_t(team));
    for (auto address = row.u32(0x10); address;) {
        auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46875c");
        node.set32(0x2c, std::uint32_t(combat_value(s, world, node.i16(0x10))));
        address = node.u32(0x4);
    }
    // 0x46877d: EBX and EBP start from an uninitialized stack slot and keep
    // the previous node's position for kinds other than 0 and 1.
    std::optional<std::pair<std::int32_t, std::int32_t>> position;
    for (auto address = row.u32(0x8); address;) {
        auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x468785");
        const auto kind = std::int8_t(node.bytes[0x36]);
        if (kind == 0) {
            const auto& unit = record_at(world.units, 0x67fe10u, 0x6d0u, node.u32(0xc), "Unit outside 0x67fe10 at 0x468794");
            position.emplace(unit.i32(0x18) >> 21, unit.i32(0x1c) >> 21);
        } else if (kind == 1) {
            const auto& building =
                record_at(world.buildings, 0x805df0u, 0xe0u, node.u32(0xc), "Building outside 0x805df0 at 0x4687a5");
            position.emplace(building.i32(0x18) + building.i32(0x20) / 2, building.i32(0x1c) + building.i32(0x24) / 2);
        } else if (!position) {
            throw std::runtime_error("Unported uninitialized position at 0x46877d");
        }
        rate_position(s, world, team, position->first, position->second, node);
        address = node.u32(0x0);
    }
}


} // namespace

Unit& unit_row(ObjectWorld& world, std::int32_t index, const char* where) {
    if (index < 0 || std::size_t(index) >= world.units.size()) throw std::runtime_error(where);
    return world.units[std::size_t(index)];
}

namespace {
// 0x423710 VehicleOrders(unit, order, a, b, x, y) (frame-based). While
// 0x71667c is 1 the order becomes command 6 for the owner's machine;
// otherwise it is applied here.
void vehicle_orders(StepContext& context, std::int16_t unit, std::int16_t order, std::int16_t a, std::int16_t b,
                    std::int16_t x, std::int16_t y) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    record(loop, "In VehicleOrders");
    if (unit == -1 || std::int16_t(s.field_6e5b38) < unit) return;
    auto& u = unit_row(world, unit, "Unit outside 0x67fe10 at 0x42377d");
    const auto team = u.i16(0);
    if (!team || team == 0x63 || !u.i16(0xc)) return;
    const auto type = u.i16(2);
    if (!type) return;
    if (order == 2) {
        if (type < 0 || std::size_t(type) >= world.tables.units.size())
            throw std::runtime_error("Unit type outside 0x4c0858 at 0x4237c8");
        if (!world.tables.units[std::size_t(type)].i16(0x16)) return;
        if (b == unit) return;
    }
    if (order < 0x29a && b != -1 && b <= std::int16_t(s.field_6e5b38)) {
        const auto& target = unit_row(world, b, "Unit outside 0x67fe10 at 0x423817");
        if (!target.i16(0) || target.i16(0) == 0x63 || !target.i16(0xc)) return;
    }
    if (u.i16(0x78) == order && u.i16(0x7a) == x && u.i16(0x7c) == y && u.i16(0x7e) == a && u.i16(0x80) == b) return;
    record(loop, "In VehicleOrders - queue");
    if (s.reset.field_71667c == 1) {
        bool send = team == std::int16_t(s.field_668ccc);
        if (std::int16_t(s.field_803c40) < team && s.field_4aee00 == 1) send = true;
        if (!send) return;
        auto& o = step.command_773410;
        o.bytes.fill(0); // rep stosl x9, stosw
        step.field_9e2d80 = 0x26;
        o.set16(0, std::uint16_t(order));
        o.set16(2, std::uint16_t(a));
        o.set16(4, std::uint16_t(b));
        o.set16(6, std::uint16_t(x));
        o.set16(8, std::uint16_t(y));
        o.set16(0xa, std::uint16_t(unit));
        push_command(s.commands, o, 6, "Command ring entry outside 0x671a20 at 0x42397d");
        return;
    }
    record(loop, "In VehicleOrders - fake/666/bliz");
    if (order == 0x15) {
        u.set16(0x26, std::uint16_t(a));
        u.set16(0x62, 0);
        u.set16(0x64, 0);
        return;
    }
    if (order == 0x29a) {
        u.set32(0x18, std::uint32_t(std::int32_t(x) * 65536));
        u.set32(0x1c, std::uint32_t(std::int32_t(y) * 65536));
        if (b != -1) u.set16(0x62, std::uint16_t(b));
        u.set16(0x64, 0);
        if (!u.i16(0x62)) {
            u.set32(0x2c, 0);
            u.set32(0x30, 0);
        }
        return;
    }
    if (order == 0x29b) {
        if (a <= 0 || std::int16_t(s.field_834f88) < a) return;
        auto& targets = s.team_rows.field_834a00;
        if (std::size_t(a) >= targets.size()) throw std::runtime_error("Team outside 0x834a00 at 0x423abd");
        targets[std::size_t(a)] = (std::uint32_t(std::uint16_t(x)) << 16) | std::uint16_t(y);
        return;
    }
    u.set16(0xd0, 0);
    u.set16(0xd4, 0);
    release_unit_slot(s, u, "Row outside 0x6e75c0 at 0x423b00");
    if (u.bytes[0x689] & 0x80) {
        u.set16(0x62, 0);
        u.set16(0x64, 0);
        return;
    }
    record(loop, "In VehicleOrders - mus/stop");
    if (u.i16(0) == std::int16_t(s.field_75ba10) && order == 2 && a != -1) {
        if (!step.alerts.field_8464ec) step.alerts.field_8464ec = 1;
        step.alerts.field_7733f8 = 0;
    }
    if (order == 7) u.set16(0x64, 7);
    else u.set16(0x78, std::uint16_t(order));
    record(loop, "In VehicleOrders - mobile");
    if (order == 7 && u.i16(2) == 0x2a && !u.i32(0x2c) && !u.i32(0x30) && !u.i16(0x62)) {
        u.set16(0x62, 0x14);
        u.set16(0x64, 0x14);
        return;
    }
    if (a == -1 && b == -1) {
        const auto mx = std::int16_t(x & 0xffe0), my = std::int16_t(y & 0xffe0);
        if (mx < 0 || my < 0 || mx >= 0x1000 || my >= 0x1000) return;
    }
    auto& grids = world.mission.grids;
    if (x > 0 && y > 0 && !u.i32(0x38) && order != 7) {
        // 0x423ca1: (x & ~0x1f) * 4 + (y >> 5), the cell of (x, y).
        const auto cell = std::int32_t(std::int16_t(x & 0xffe0)) * 4 + std::int32_t(std::int16_t(y >> 5));
        if (std::size_t(cell) >= s.grid_8352f0.size()) throw std::runtime_error("Cell outside 0x8352f0 at 0x423cb8");
        if (s.grid_8352f0[std::size_t(cell)] != 1 || grids.coordinate_types[std::size_t(cell)]) {
            record(loop, "FindGoodDest");
            const auto found = find_good_dest(s, world, unit, x, y); // 0x423d14
            record(loop, "After FindGoodDest");
            x = std::int16_t(std::uint16_t(found) << 5);
            y = std::int16_t(std::uint16_t(found >> 16) << 5);
        }
    }
    if ((u.u32(0x688) & 0x20000) && x != -1 && y != -1 && order == 1) {
        // 0x423d9a: place the unit on a free cell and drop its marks nearby.
        const auto cx = std::int32_t(std::int16_t(x >> 5)), cy = std::int32_t(std::int16_t(y >> 5));
        if (cx >= 0 && cx < 0x80 && cy >= 0 && cy < 0x80) {
            const auto cell = std::size_t(cx * 128 + cy);
            if (s.grid_8352f0[cell] == 1 && !grids.coordinate_types[cell]) {
                for (std::int32_t o = -3; o <= 3; ++o)
                    for (std::int32_t e = -3; e <= 3; ++e) {
                        if (cx + o < 0 || cx + o >= 0x80 || cy + e < 0 || cy + e >= 0x80) continue;
                        auto& mark = grids.coordinate_types[std::size_t((cx + o) * 128 + cy + e)];
                        if (std::int32_t(mark) - unit == 1) mark = 0;
                    }
                u.set32(0x18, std::uint32_t(std::int32_t(std::int16_t(cx << 5)) * 65536));
                u.set32(0x1c, std::uint32_t(std::int32_t(std::int16_t(cy << 5)) * 65536));
            }
        }
        u.set16(0x62, 0);
        u.set32(0x688, u.u32(0x688) & ~0x20000u);
        u.set16(0x78, 7);
        return;
    }
    u.set32(0x648, 0);
    if (order == 2) u.set32(0x64c, 0);
    if (order == 1 && u.i16(0) > std::int16_t(s.field_803c40)) u.set32(0x64c, 1);
    u.set16(0x7e, std::uint16_t(a));
    u.set16(0x80, std::uint16_t(b));
    u.set16(0x7a, std::uint16_t(x));
    u.set16(0x7c, std::uint16_t(y));
    u.set16(0x8e, 0);
    u.set16(0x90, 1);
    release_unit_slot(s, u, "Row outside 0x6e75c0 at 0x423f56");
}

// 0x46b820(x, y, value) (224 FPO bytes): refresh the first remembered
// position within 0xa0 of (x, y) or fill the first free row of 0x666620.
// The messages at 0x46b8a0/0x46b8e9 depend on 0x4b8b20, which the image
// keeps at 0 (it is only ever read).
void remember_threat(MissionStart& s, std::int16_t x, std::int16_t y, std::uint32_t value) {
    for (std::size_t i = 0; i < s.rows_666620.size(); ++i) {
        auto& row = s.rows_666620[i];
        if (!row.u32(8)) {
            row.set32(0, std::uint32_t(std::int32_t(x)));
            row.set32(4, std::uint32_t(std::int32_t(y)));
            row.set32(8, value);
            return;
        }
        if (std::abs(std::int32_t(x) - row.i32(0)) < 0xa0 && std::abs(std::int32_t(y) - row.i32(4)) < 0xa0) {
            row.set32(8, value);
            row.set32(0x1c, value);
            return;
        }
    }
}

// 0x46c300(node, state, value, a, b, x, y) (192 FPO bytes): a computer
// unit's node takes a state, and 0x423710 the matching order.
void order_node(StepContext& context, Record<100>& node, std::int32_t state, std::uint32_t value, std::int32_t a,
                std::int32_t b, std::int32_t x, std::int32_t y) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (node.bytes[0x38] == 6) return;
    const auto unit = node.i16(0x10);
    if (unit_row(world, unit, "Unit outside 0x67fe10 at 0x46c32d").i16(0) <= std::int16_t(s.field_803c40)) return;
    node.bytes[0x38] = std::uint8_t(state);
    node.set32(0x3c, value);
    node.set32(0x5c, 0);
    auto order = state;
    switch (std::uint32_t(state)) { // 0x46c3a8
    case 0: order = 7; break;
    case 1: case 4: order = 2; break;
    case 2: order = x == -1 && y == -1 ? 7 : 1; break;
    case 3: case 5: order = 1; break;
    default: break;
    }
    vehicle_orders(context, unit, std::int16_t(order), std::int16_t(a), std::int16_t(b), std::int16_t(x), std::int16_t(y));
}

// 0x423f70(unit, order, a, b, x, y) (frame-based): an order kept for later
// in +0x82..+0x8a. While 0x71667c is 1 it becomes command 7. x and y are
// used as cell coordinates (x * 128 + y), whatever the caller passes.
void queue_order(StepContext& context, std::int16_t unit, std::int16_t order, std::int16_t a, std::int16_t b,
                 std::int16_t x, std::int16_t y) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& u = unit_row(world, unit, "Unit outside 0x67fe10 at 0x423f88");
    const auto team = u.i16(0);
    if (!team || team == 0x63 || !u.i16(0xc)) return;
    if (u.i16(0x82) != -1) return;
    const auto type = u.i16(2);
    if (!type) return;
    if (type < 0 || std::size_t(type) >= world.tables.units.size())
        throw std::runtime_error("Unit type outside 0x4c0858 at 0x423fde");
    const auto& rule = world.tables.units[std::size_t(type)];
    if (order == 2 && !rule.i16(0x16)) return;
    if (b != -1) {
        const auto& target = unit_row(world, b, "Unit outside 0x67fe10 at 0x424008");
        if (!target.i16(0) || target.i16(0) == 0x63 || !target.i16(0xc)) return;
    }
    if (s.reset.field_71667c == 1) {
        bool send = team == std::int16_t(s.field_668ccc);
        if (std::int16_t(s.field_803c40) < team && s.field_4aee00 == 1) send = true;
        if (!send) return;
        auto& o = step.command_773410;
        o.bytes.fill(0); // rep stosl x9, stosw
        step.field_9e2d80 = 0x26;
        o.set16(0, std::uint16_t(order));
        o.set16(2, std::uint16_t(a));
        o.set16(4, std::uint16_t(b));
        o.set16(6, std::uint16_t(x));
        o.set16(8, std::uint16_t(y));
        o.set16(0xa, std::uint16_t(unit));
        push_command(s.commands, o, 7, "Command ring entry outside 0x671a20 at 0x4240f5");
        return;
    }
    if (order == 7) u.set16(0x64, 7);
    else u.set16(0x78, std::uint16_t(order));
    if (a == -1 && b == -1) {
        const auto mx = std::int16_t(x & 0xffe0), my = std::int16_t(y & 0xffe0);
        if (mx < 0 || my < 0 || mx >= 0x1000 || my >= 0x1000) return;
    }
    if (x != -1 && y != -1 && !u.i32(0x38)) {
        const auto cell = std::int32_t(x) * 128 + std::int32_t(y);
        auto occupied = [&] { return occupancy_cell(context, cell, "Unknown occupancy byte at 0x4241cd"); };
        if (terrain_byte(context, cell, "Unknown terrain byte at 0x4241c2") != 1 || occupied()) {
            const auto found = find_good_dest(s, world, unit, x, y); // 0x4241dd
            x = std::int16_t(std::uint16_t(found) << 5);
            y = std::int16_t(std::uint16_t(found >> 16) << 5);
        }
    }
    u.set16(0x7e, std::uint16_t(a));
    u.set16(0x80, std::uint16_t(b));
    u.set16(0x7a, std::uint16_t(x));
    u.set16(0x7c, std::uint16_t(y));
    u.set16(0x8e, 0);
    u.set16(0x90, 1);
    u.set16(0x82, u.u16(0x62));
    if (u.i16(0x82) == 6) u.set16(0x82, u.u16(0x64));
    u.set16(0x88, u.u16(0x46));
    u.set16(0x8a, u.u16(0x48));
    u.set16(0x84, u.u16(0x40));
    u.set16(0x86, u.u16(0x42));
    release_unit_slot(s, u, "Row outside 0x6e75c0 at 0x4242a8");
    if (u.i16(0) > std::int16_t(s.field_803c40) && rule.i16(0x1c)) {
        if (order == 1) u.set16(0x6e, 5);
        if (order == 2) u.set16(0x6e, 8);
    }
}

void assign_attackers(StepContext& context, std::uint32_t node_address, std::int16_t mode);

// 0x46b640 (160 FPO bytes): the first unit node of team 0x5bcd74 in state 2
// whose +0x1c is nonzero and below +0x28 goes to 0x469020(node, 2). The
// debug line it then formats is printed only when 0x4b8b20 is 1 (never).
void retry_stalled(StepContext& context) {
    auto& s = context.s;
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || std::size_t(current) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46b648");
    for (auto address = s.rows_5bbd40[std::size_t(current)].u32(0x10); address;) {
        auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46b65d");
        if (node.bytes[0x38] == 2) {
            const auto value = node.i32(0x1c);
            // 0x46b66a: lea (,eax,2) then sar 1 drops bit 31.
            const auto low = std::int32_t(std::uint32_t(value) << 1) >> 1;
            if (low < node.i32(0x28) && value) {
                assign_attackers(context, address, 2); // 0x46b68b; the debug line after it needs 0x4b8b20 = 1
                return;
            }
        }
        address = node.u32(0x4);
    }
}

// 0x46bd80 (320 FPO bytes): units of team 0x5bcd74 in state 1, or in state
// 2 or 5 with +0x18 <= 0, within 7 cells of one of the first five type
// 0x1b objects go for it through 0x423f70(unit, 1, -1, -1, x, y).
void collect_power_ups(StepContext& context) {
    auto& s = context.s;
    auto& world = context.world;
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || std::size_t(current) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46bd88");
    std::array<std::int32_t, 5> found{};
    std::int32_t count = 0;
    // EBP+0x14/0x18: the position locals. The scan's zero stores at 0x18 +
    // 4k clear y when the first object is found; x starts uninitialized.
    std::optional<std::int32_t> x;
    std::optional<std::int32_t> y;
    for (std::int32_t k = 0, slot = 0; k <= std::int16_t(s.field_804310); ++k) {
        if (std::size_t(k) >= world.slots.size()) throw std::runtime_error("Object slot outside 0x71b600 at 0x46bdb3");
        if (world.slots[std::size_t(k)].i32(4) != 0x1b || slot >= 5) continue;
        found[std::size_t(slot)] = k;
        if (slot == 0) y = 0;
        ++slot;
        ++count;
    }
    for (auto address = s.rows_5bbd40[std::size_t(current)].u32(0x10); address;) {
        auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46bde6");
        const auto state = node.bytes[0x38];
        const bool ready = state == 1 || ((state == 2 || state == 5) && node.i32(0x18) <= 0);
        if (ready) {
            const auto kind = std::int8_t(node.bytes[0x36]);
            if (kind == 0) {
                const auto& unit = record_at(world.units, 0x67fe10u, 0x6d0u, node.u32(0xc), "Unit outside 0x67fe10 at 0x46be11");
                x = unit.i32(0x18);
                y = unit.i32(0x1c);
            } else if (kind == 1) {
                const auto& building =
                    record_at(world.buildings, 0x805df0u, 0xe0u, node.u32(0xc), "Building outside 0x805df0 at 0x46be11");
                x = building.i32(0x18);
                y = building.i32(0x1c);
            }
            for (std::int32_t k = 0; k < count; ++k) {
                const auto id = found[std::size_t(k)];
                if (id == -1) continue;
                if (!x || !y) throw std::runtime_error("Unported uninitialized position at 0x46be55");
                const auto& o = world.slots[std::size_t(id)];
                const std::int32_t d = distance(std::int16_t(*x >> 21), std::int16_t(*y >> 21), std::int16_t(o.i32(0x10) >> 21),
                                                std::int16_t(o.i32(0x14) >> 21));
                if (d >= 7) continue;
                queue_order(context, node.i16(0x10), 1, -1, -1, std::int16_t(o.i32(0x10) >> 16), std::int16_t(o.i32(0x14) >> 16));
            }
        }
        address = node.u32(0x4);
    }
}

// 0x4697b0(kinds, order) (320 FPO bytes): the first word +4 nodes of the
// combined list of team 0x5bcd74 into 0x4c2350, units (kind 0) with kinds &
// 1, buildings (kind 1) with kinds & 2 and any other kind always; then
// sorted by word +0x12 (order 0) or dword +0x18 (order 1), largest first.
void list_team_nodes(MissionStart& s, std::int32_t kinds, std::int32_t order) {
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || std::size_t(current) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x4697b8");
    const auto& row = s.rows_5bbd40[std::size_t(current)];
    auto& list = s.list_4c2350;
    std::size_t count = 0;
    list[0] = 0;
    auto left = row.i16(4);
    auto address = row.u32(8);
    if (left > 0) {
        do {
            const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x4697e2");
            const auto kind = node.bytes[0x36];
            const bool include = kind == 1 ? (kinds & 2) != 0 : kind == 0 ? (kinds & 1) != 0 : true;
            if (include) {
                if (count + 1 >= list.size()) throw std::runtime_error("List outside 0x4c2350 at 0x4697f6");
                list[count++] = address;
            }
            left = std::int16_t(left - 1);
            address = node.u32(0);
        } while (left);
    }
    const auto key = [&](std::uint32_t entry) {
        const auto& node = pool_node(s, entry, "Pool link outside 0x5bdbf0 at 0x469846");
        return order == 0 ? std::int32_t(node.i16(0x12)) : node.i32(0x18);
    };
    if ((order == 0 || order == 1) && count > 1)
        for (std::size_t i = 0; i + 1 < count; ++i)
            for (std::size_t j = i + 1; j < count; ++j)
                if (key(list[i]) < key(list[j])) std::swap(list[i], list[j]);
    list[count] = 0;
}

// 0x46b6e0 part 1 (0x46b6e0..0x46b818): every remembered threat of 0x666620
// that no unit of teams 1..0x834f88 claims (its first live row within 5
// cells on both axes) loses 1; a claimed one takes its copy at +0x1c back.
// The message when a value reaches 0 needs 0x4b8b20 = 1 (never).
void age_threats(MissionStart& s, const ObjectWorld& world) {
    auto& rows = s.rows_666620;
    for (std::size_t si = 0; si < rows.size(); ++si) {
        const auto value = rows[si].u32(8);
        if (!value) continue;
        bool claimed = false;
        for (std::int16_t t = 1; t <= std::int16_t(s.field_834f88) && !claimed; t = std::int16_t(t + 1)) {
            if (std::size_t(t) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46b726");
            for (auto address = s.rows_5bbd40[std::size_t(t)].u32(0x10); address && !claimed;) {
                const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46b74c");
                const auto& unit = record_at(world.units, 0x67fe10u, 0x6d0u, node.u32(0xc), "Unit outside 0x67fe10 at 0x46b758");
                std::int32_t near = -1;
                for (std::size_t k = 0; k < rows.size(); ++k) {
                    if (!rows[k].u32(8)) continue;
                    const auto dx = std::abs(std::int32_t(std::int16_t(unit.i32(0x18) >> 21)) - (rows[k].i32(0) >> 5));
                    if (dx >= 5) continue;
                    const auto dy = std::abs(std::int32_t(std::int16_t(unit.i32(0x1c) >> 21)) - (rows[k].i32(4) >> 5));
                    if (dy < 5) {
                        near = std::int32_t(k);
                        break;
                    }
                }
                if (near == std::int32_t(si)) claimed = true;
                address = node.u32(0x4);
            }
        }
        rows[si].set32(8, claimed ? rows[si].u32(0x1c) : value - 1);
    }
}

void nearest_units(MissionStart& s, const ObjectWorld& world, const Record<100>* from, std::int16_t x, std::int16_t y);

// 0x46a690(node) (1632 FPO bytes): gather units of team 0x5bcd74 against a
// target node until their strength reaches the target's need. Returns 0
// when too weak (and the target has +0x28), else -1 after the orders.
std::int16_t attack_target(StepContext& context, std::uint32_t target_address) {
    auto& s = context.s;
    auto& world = context.world;
    auto& target = pool_node(s, target_address, "Pool link outside 0x5bdbf0 at 0x46a6b7");
    const auto& rules = world.tables.units;
    // The 16.16 strength of unit record 14 against unit-table row 19, as in
    // 0x468300, masked & 0xffffff01 and halved (0x46a741..0x46a82e).
    auto reference = [&](std::uint32_t mask, int shift) {
        std::int32_t weight = 1;
        if (rules[14].i16(0x1a))
            weight = fixed_divide(std::int32_t(rules[19].i16(0x1a)) << 16, std::int32_t(rules[14].i16(0x1a)) << 16,
                                  "Divide error at 0x46a784");
        if (!weight) weight = 0x10000;
        const auto& classes = world.tables.field_4b5ee8;
        const auto attack = classes.i32(8 + 80 * unsigned(combat_class(unit_row(world, 14, "Unit outside 0x67fe10 at 0x46a7ac").i16(0x94))));
        const auto defence = classes.i32(8 + 80 * unsigned(combat_class(rules[19].i16(0x16))));
        const auto ratio = fixed_divide(attack, defence, "Divide error at 0x46a808");
        const auto product = std::uint32_t(weight >> 8) * std::uint32_t(ratio >> 8);
        return std::int32_t(product & mask) >> shift;
    };
    std::int16_t building = -1, unit = -1;
    std::int32_t need;
    const auto kind = std::int8_t(target.bytes[0x36]);
    if (kind == 0) {
        unit = target.i16(0x10);
        need = target.i32(0x28) + target.i32(0x2c);
        if (reference(0xffffff01u, 1) > need) need = reference(0xffffff01u, 1);
    } else if (kind == 1) {
        building = target.i16(0x10);
        need = reference(0xffffffffu, 10);
        const auto size = std::int32_t(std::int16_t(target.i16(0x12) / 50)) << 16 >> 8;
        need = std::int32_t(std::uint32_t(need) * std::uint32_t(size)) + target.i32(0x28);
        if (reference(0xffffff01u, 1) > need) need = reference(0xffffff01u, 1);
    } else {
        throw std::runtime_error("Unported uninitialized need at 0x46a6cd");
    }
    nearest_units(s, world, &target, 0, 0); // 0x46a6d9
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || std::size_t(current) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46a6e6");
    auto flag = [&](std::int16_t index) -> std::uint8_t& {
        if (index < 0 || std::size_t(index) >= s.taken_667f00.size()) throw std::runtime_error("Unit flag outside 0x667f00 at 0x46a718");
        return s.taken_667f00[std::size_t(index)];
    };
    std::int32_t sum = 0;
    for (auto address = s.rows_5bbd40[std::size_t(current)].u32(0x10); address;) {
        const auto& c = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46a6fe");
        if (c.bytes[0x38] == 1 && c.u32(0x3c) == target_address) {
            flag(c.i16(0x10)) = 1;
            sum += c.i32(0x2c);
        } else {
            flag(c.i16(0x10)) = 0;
        }
        address = c.u32(0x4);
    }
    std::int16_t count = 0;
    for (std::size_t p = 0; s.list_666cc0[p];) {
        if (sum >= need) break;
        auto& c = pool_node(s, s.list_666cc0[p], "Pool link outside 0x5bdbf0 at 0x46abae");
        const auto state = c.bytes[0x38];
        const bool take = state != 6 && ((state == 2 && c.i32(0x18) <= 0) || (state == 1 && c.u32(0x3c) == target_address));
        if (take) {
            sum += c.i32(0x2c);
            const auto k = std::size_t(count);
            if (k >= s.targets_5bb530.size() || k >= s.attackers_5bbe20.size()) throw std::runtime_error("Attacker list outside 0x5bb530 at 0x46abde");
            s.targets_5bb530[k] = target.u16(0x10);
            s.attackers_5bbe20[k] = s.list_666cc0[p];
            flag(c.i16(0x10)) = 0;
            count = std::int16_t(count + 1);
        }
        ++p;
        if (p >= s.list_666cc0.size()) throw std::runtime_error("List outside 0x666cc0 at 0x46ac04");
    }
    if (sum < need && target.i32(0x28)) return 0;
    std::int16_t result = 0;
    for (auto k = std::int16_t(count - 1); k >= 0; k = std::int16_t(k - 1)) {
        result = -1;
        auto& a = pool_node(s, s.attackers_5bbe20[std::size_t(k)], "Pool link outside 0x5bdbf0 at 0x46ac37");
        if (a.bytes[0x38] == 1 && a.u32(0x3c) == target_address) continue;
        if (a.bytes[0x38] == 6) continue;
        if (unit_row(world, a.i16(0x10), "Unit outside 0x67fe10 at 0x46ac69").i16(0) <= std::int16_t(s.field_803c40)) continue;
        a.bytes[0x38] = 1;
        a.set32(0x3c, target_address);
        a.set32(0x5c, 0);
        vehicle_orders(context, a.i16(0x10), 2, building, unit, -1, -1); // table 0x46acd8: state 1 -> 2
    }
    return result;
}

// 0x46ad10 (512 FPO bytes): for up to (word 0x507484) + 1 rounds and 20
// picks, the enemy building (while enemies with buildings remain to count
// down) or unit node with the smallest +0x28 not picked yet becomes the
// target of 0x46a690. A pick needs 2 x +0x28 below the best +0x28 so far
// (from 0x3705dd62), and the pick local is not reset between rounds.
void pick_target(StepContext& context) {
    auto& s = context.s;
    auto& world = context.world;
    const auto current = std::int32_t(s.field_5bcd74);
    const auto teams = std::int16_t(s.field_834f88);
    auto row_of = [&](std::int16_t t) -> const Record<32>& {
        if (t < 0 || std::size_t(t) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46ad52");
        return s.rows_5bbd40[std::size_t(t)];
    };
    std::array<std::uint32_t, 20> picked{};
    std::int16_t with_buildings = 0;
    for (std::int16_t t = 1; t <= teams; t = std::int16_t(t + 1))
        if (std::int32_t(t) != current && row_of(t).u32(0xc)) with_buildings = std::int16_t(with_buildings + 1);
    std::uint32_t target = 0;
    std::int16_t count = 0;
    for (auto rounds = std::int16_t(s.profile.difficulty_507484 + 1); rounds; rounds = std::int16_t(rounds - 1)) {
        if (count >= 20) break;
        std::int32_t best = 0x3705dd62;
        for (std::int16_t t = 1; t <= teams; t = std::int16_t(t + 1)) {
            if (std::int32_t(t) == current) continue;
            for (auto address = row_of(t).u32(with_buildings ? 0xc : 0x10); address;) {
                const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46add5");
                const auto value = node.i32(0x28);
                const bool lower = std::int32_t(std::uint32_t(value) * 2) < best;
                bool skip = !lower;
                if (!skip && !with_buildings) {
                    const auto& unit = record_at(world.units, 0x67fe10u, 0x6d0u, node.u32(0xc), "Unit outside 0x67fe10 at 0x46adef");
                    skip = unit.u32(0x688) & 0x10000;
                }
                if (!skip) {
                    bool seen = false;
                    for (std::int16_t k = 0; k < count; ++k)
                        if (picked[std::size_t(k)] == address) seen = true;
                    if (!seen) {
                        best = value;
                        target = address;
                    }
                }
                address = node.u32(0x4);
            }
        }
        if (target) {
            const auto t = std::size_t(current);
            if (current < 0 || t >= s.field_5bb500.size()) throw std::runtime_error("Team outside 0x5bb500 at 0x46ae7f");
            auto value = (0xfa - 20 * std::int32_t(std::int16_t(s.profile.difficulty_507484))) / 20;
            s.field_5bb500[t] = value;
            if (!with_buildings) s.field_5bb500[t] = value / 2;
            picked[std::size_t(count)] = target;
            if (!attack_target(context, target)) { // 0x46aea6
                auto& calls = s.field_6665f0[t];
                calls = std::int32_t(calls) + 2 > 3 ? 3u : calls + 2;
                rounds = std::int16_t(rounds + 1);
            }
        }
        if (with_buildings) with_buildings = std::int16_t(with_buildings - 1);
        count = std::int16_t(count + 1);
    }
}

// 0x4687e0(node, x, y) (320 FPO bytes): the unit nodes of team 0x5bcd74
// into 0x666cc0 with their distances from the node (a building's words
// +0x18/+0x1c, a unit's cell) or from (x, y) into 0x5bd440, nearest first.
void nearest_units(MissionStart& s, const ObjectWorld& world, const Record<100>* from, std::int16_t x, std::int16_t y) {
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || std::size_t(current) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x4687e3");
    if (from) {
        if (from->bytes[0x36] == 1) {
            const auto& b = record_at(world.buildings, 0x805df0u, 0xe0u, from->u32(0xc), "Building outside 0x805df0 at 0x468809");
            x = b.i16(0x18);
            y = b.i16(0x1c);
        } else {
            const auto& u = record_at(world.units, 0x67fe10u, 0x6d0u, from->u32(0xc), "Unit outside 0x67fe10 at 0x468813");
            x = std::int16_t(u.i32(0x18) >> 21);
            y = std::int16_t(u.i32(0x1c) >> 21);
        }
    }
    auto& list = s.list_666cc0;
    auto& near = s.distance_5bd440;
    near[0] = 0;
    list[0] = 0;
    std::size_t count = 0;
    for (auto address = s.rows_5bbd40[std::size_t(current)].u32(0x10); address;) {
        const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x468848");
        if (count >= near.size()) throw std::runtime_error("List outside 0x666cc0 at 0x46884b");
        const auto& u = record_at(world.units, 0x67fe10u, 0x6d0u, node.u32(0xc), "Unit outside 0x67fe10 at 0x468853");
        list[count] = address;
        near[count] = std::uint16_t(distance(x, y, std::int16_t(u.i32(0x18) >> 21), std::int16_t(u.i32(0x1c) >> 21)));
        ++count;
        address = node.u32(0x4);
    }
    for (std::size_t i = 0; i + 1 < count; ++i)
        for (std::size_t j = i + 1; j < count; ++j)
            if (std::int16_t(near[i]) > std::int16_t(near[j])) {
                std::swap(list[i], list[j]);
                std::swap(near[i], near[j]);
            }
    list[count] = 0;
}

// 0x46af10 (848 FPO bytes): turn 3, guarding headquarters (building types 0
// and 10). See docs/memory-map.md.
void guard_buildings(StepContext& context) {
    auto& s = context.s;
    auto& world = context.world;
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || std::size_t(current) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46af1c");
    std::int32_t ratio = 0x10000;
    if (const auto own = s.rows_5bbd40[std::size_t(current)].i32(0x14)) {
        std::int32_t strongest = 0;
        for (std::int32_t t = 1; t <= std::int16_t(s.field_834f88); ++t) {
            if (std::size_t(t) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46af50");
            const auto sum = s.rows_5bbd40[std::size_t(t)].i32(0x14);
            if (strongest < sum && std::int16_t(s.field_5bcd74) != t) strongest = sum;
        }
        ratio = fixed_divide(strongest, own, "Divide error at 0x46af84");
    }
    list_team_nodes(s, 2, 0); // 0x46af9a
    std::int16_t index = 0;
    for (std::size_t p = 0; s.list_4c2350[p]; ++p) {
        auto& building_node = pool_node(s, s.list_4c2350[p], "Pool link outside 0x5bdbf0 at 0x46afbd");
        const auto building_address = s.list_4c2350[p];
        const auto threat = std::int32_t(building_node.i16(0x12)) << 16;
        if (building_node.bytes[0x36] != 1) continue;
        const auto& building = record_at(world.buildings, 0x805df0u, 0xe0u, building_node.u32(0xc), "Building outside 0x805df0 at 0x46afd5");
        if (building.i32(4) != 0 && building.i32(4) != 10) continue;
        nearest_units(s, world, &building_node, 0, 0); // 0x46aff3
        auto defence = building_node.i32(0x20);
        for (auto address = s.rows_5bbd40[std::size_t(current)].u32(0x10); address;) {
            const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46b019");
            if (node.bytes[0x38] == 5 && node.u32(0x3c) == building_address) defence += node.i32(0x2c);
            address = node.u32(0x4);
        }
        const auto scale = ratio >> 8;
        std::int16_t slot = 0;
        if (std::size_t(index) >= s.list_666cc0.size()) throw std::runtime_error("List outside 0x666cc0 at 0x46b044");
        auto candidate = s.list_666cc0[std::size_t(index)];
        while (true) {
            const auto need = std::int32_t(std::uint32_t(fixed_divide(threat, 0x1900000, "Divide error at 0x46b077") >> 8) *
                                           std::uint32_t(scale));
            if (need <= defence || !candidate || slot >= 30) break;
            auto& unit_node = pool_node(s, candidate, "Pool link outside 0x5bdbf0 at 0x46b0ab");
            if (unit_node.bytes[0x38] == 2 && slot < 30) {
                defence += unit_node.i32(0x2c);
                const auto cx = std::int32_t(std::int16_t(building.i16(0x18) + std::int16_t(building.i32(0x20) / 2)));
                const auto cy = std::int32_t(std::int16_t(building.i16(0x1c) + std::int16_t(building.i32(0x24) / 2)));
                const auto& dx = world.tables.destination_x;
                const auto& dy = world.tables.destination_y;
                auto open = [&](std::int16_t k) {
                    const auto cell = (cx + dx.i16(2u * unsigned(k))) * 128 + dy.i16(2u * unsigned(k)) + cy;
                    if (cell < 0 || std::size_t(cell) >= s.grid_8352f0.size()) throw std::runtime_error("Cell outside 0x8352f0 at 0x46b10d");
                    return s.grid_8352f0[std::size_t(cell)] == 1;
                };
                bool placed = open(slot);
                while (!placed && slot < 30) {
                    slot = std::int16_t(slot + 1);
                    placed = open(slot);
                }
                if (slot < 30) {
                    const auto y = (dy.i16(2u * unsigned(slot)) + cy) << 5;
                    const auto x = (dx.i16(2u * unsigned(slot)) + cx) << 5;
                    if (unit_node.bytes[0x38] != 6 &&
                        unit_row(world, unit_node.i16(0x10), "Unit outside 0x67fe10 at 0x46b1a2").i16(0) > std::int16_t(s.field_803c40)) {
                        unit_node.set32(0x3c, building_address);
                        unit_node.bytes[0x38] = 5;
                        unit_node.set32(0x5c, 0);
                        // Table 0x46b248 maps state 5 to order 1.
                        vehicle_orders(context, unit_node.i16(0x10), 1, -1, -1, std::int16_t(x), std::int16_t(y));
                    }
                    slot = std::int16_t(slot + 1);
                }
            }
            index = std::int16_t(index + 1);
            if (index < 0 || std::size_t(index) >= s.list_666cc0.size()) throw std::runtime_error("List outside 0x666cc0 at 0x46b21e");
            candidate = s.list_666cc0[std::size_t(index)];
        }
    }
}

// The first live row of 0x666620 within 5 cells (row x/y >> 5) of a unit's
// cell (+0x18/+0x1c >> 21, as words), or -1.
std::int32_t threat_near(const MissionStart& s, const auto& unit) {
    for (std::size_t k = 0; k < s.rows_666620.size(); ++k) {
        const auto& row = s.rows_666620[k];
        if (!row.u32(8)) continue;
        if (std::abs(std::int32_t(std::int16_t(unit.i32(0x18) >> 21)) - (row.i32(0) >> 5)) >= 5) continue;
        if (std::abs(std::int32_t(std::int16_t(unit.i32(0x1c) >> 21)) - (row.i32(4) >> 5)) < 5) return std::int32_t(k);
    }
    return -1;
}

// 0x46b260 (944 FPO bytes): turn 4, answering the strongest threats.
// After 0x4687e0 fills 0x666cc0 the loop walks 0x4c2350 instead, whatever
// 0x4697b0 left there last.
void answer_threats(StepContext& context) {
    auto& s = context.s;
    auto& world = context.world;
    auto& rows = s.rows_666620;
    for (auto& row : rows) {
        row.set32(0x10, 0);
        row.set32(0x14, 0);
    }
    for (std::int16_t t = 1; t <= std::int16_t(s.field_834f88); t = std::int16_t(t + 1)) {
        if (std::size_t(t) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46b2a4");
        for (auto address = s.rows_5bbd40[std::size_t(t)].u32(0x10); address;) {
            const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46b2b5");
            const auto& unit = record_at(world.units, 0x67fe10u, 0x6d0u, node.u32(0xc), "Unit outside 0x67fe10 at 0x46b2b8");
            if (const auto k = threat_near(s, unit); k != -1) {
                auto& row = rows[std::size_t(k)];
                if (!row.u32(0x10) && !row.u32(0x14)) {
                    row.set32(0x10, node.u32(0x1c));
                    row.set32(0x14, node.u32(0x28));
                }
            }
            address = node.u32(0x4);
        }
    }
    for (auto& row : rows)
        row.set32(0x18, row.u32(0x14) ? std::uint32_t(fixed_divide(row.i32(0x10), row.i32(0x14), "Divide error at 0x46b396"))
                                      : row.u32(0x10));
    for (std::int16_t round = 50; round; round = std::int16_t(round - 1)) {
        std::int32_t pick = -1, best = 0;
        for (std::size_t k = 0; k < rows.size(); ++k)
            if (rows[k].u32(8) && rows[k].i32(0x18) > best) {
                pick = std::int32_t(k);
                best = rows[k].i32(0x18);
            }
        if (pick == -1) continue;
        auto& row = rows[std::size_t(pick)];
        if (row.i32(0x18) <= 0x10000) continue;
        nearest_units(s, world, nullptr, std::int16_t(row.i32(0) >> 5), std::int16_t(row.i32(4) >> 5)); // 0x46b433
        for (std::size_t p = 0; s.list_4c2350[p]; ++p) {
            if (row.i32(0x14) >= row.i32(0x10)) break;
            auto& node = pool_node(s, s.list_4c2350[p], "Pool link outside 0x5bdbf0 at 0x46b46c");
            // 0x46b43b walks the previous mixed list. A building pointer
            // still supplies +0x18 and +0x1c with the unit shift of 21.
            // 0x46b532 then uses the same index in the unit table.
            const auto address = node.u32(0xc);
            const auto k = address >= 0x805df0
                ? threat_near(s, record_at(world.buildings, 0x805df0u, 0xe0u, address, "Building outside 0x805df0 at 0x46b48a"))
                : threat_near(s, record_at(world.units, 0x67fe10u, 0x6d0u, address, "Unit outside 0x67fe10 at 0x46b48a"));
            if (k == -1 || k != pick) {
                const auto state = node.bytes[0x38];
                if (state != 0 && state != 2) continue;
                const auto x = row.i32(0), y = row.i32(4);
                if (unit_row(world, node.i16(0x10), "Unit outside 0x67fe10 at 0x46b532").i16(0) > std::int16_t(s.field_803c40)) {
                    node.bytes[0x38] = 2;
                    node.set32(0x3c, 0);
                    node.set32(0x5c, 0);
                    // Table 0x46b5f4 maps state 2 to order 7 for x = y = -1, else 1.
                    const std::int16_t order = x == -1 && y == -1 ? 7 : 1;
                    vehicle_orders(context, node.i16(0x10), order, -1, -1, std::int16_t(x), std::int16_t(y));
                }
            }
            row.set32(0x10, row.u32(0x10) + node.u32(0x2c));
        }
        row.set32(0x18, 0);
    }
}

} // namespace

// 0x421d40(type, team, x, y) outside the startup (0x4adb30 != 1): the
// placement tests 0x421d61..0x422309, then, while 0x71667c is 1, command 1
// for the owner's machine with a second reserved building slot. Returns -1
// when refused, else 0. The startup case is ObjectWorld::place_footprint.
std::int16_t order_building(StepContext& context, std::int16_t type, std::int16_t team, std::int16_t x, std::int16_t y) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (type > 22) return -1;
    if (team < 0 || team >= 8) throw std::runtime_error("Team outside the team rows at 0x421d74");
    const auto t = std::size_t(team);
    auto& rows = s.team_rows;
    if (type < 0) throw std::runtime_error("Building type outside 0x4bb7b8 at 0x421d85");
    const auto& rule = world.tables.buildings.at(std::size_t(type));
    const auto variant = std::int32_t(std::int16_t(rows.field_6df140[t]));
    auto word = [&](std::int32_t at) {
        if (at < 0 || std::size_t(at) + 2 > rule.bytes.size()) throw std::runtime_error("Building tile outside 0x4bb7b8 at 0x421dc9");
        return rule.i16(unsigned(at));
    };
    auto w = std::int32_t(word(2 * variant));
    auto h = std::int32_t(word(4 + 2 * variant));
    auto tile_at = [&](std::int32_t column, std::int32_t row) { return word(56 + 200 * variant + 20 * row + 2 * column); };
    if (tile_at(0, h) == 6 && std::int16_t(s.field_803c40) >= team) h = std::int16_t(h + 1);
    if (world.mode_83e4d0 == 1) w = std::int16_t(w + 2);
    if (s.field_4adb30 == 1) return world.create_building(s, type, team, x, y);
    if (x < 1 || y < 1) return -1;
    if (x + w + 1 >= 0x80 || y + h + 1 >= 0x80) return -1;
    if (type) {
        const auto hq = std::int16_t(rows.field_716d70[t]);
        if (hq == -1) {
            // 0x421e65 sign-extends the absent HQ. The comparison at
            // 0x421e77 then reads 0x805d10 in the draw list's bit X array.
            const auto owner = std::uint16_t(list.bit_x[344]) | (std::uint32_t(list.bit_x[345]) << 16);
            if (std::int32_t(owner) != team) return -1;
        } else {
            if (hq < 0 || std::size_t(hq) >= world.buildings.size())
                throw std::runtime_error("Building outside 0x805df0 at 0x421e77");
            if (world.buildings[std::size_t(hq)].i32(0) != team) return -1;
        }
    }
    const auto local = team == std::int16_t(s.field_668ccc);
    const auto cash = std::int32_t(rows.field_834a00[t]);
    auto price = rule.i32(0xc);
    if (std::int32_t(rows.field_7533e0[t]) > 0) price /= 2;
    if (price > cash) {
        if (local) play_sample(context, 49); // 0x46f640(0x859654, 0x71a094, 0x40)
        return -1;
    }
    auto limit_reached = [&] {
        if (800 / std::int32_t(std::int16_t(s.field_834f88)) > std::int16_t(rows.field_85e7d0[t])) return false;
        if (local) {
            s.field_773408 = 1;
            s.field_6df1b0.bytes.fill(0);
            const auto& message = world.tables.building_limit_message.bytes;
            std::copy(message.begin(), message.end(), s.field_6df1b0.bytes.begin());
            s.field_805a54 = 150;
            s.field_4b5b3c = 150;
            s.field_4b5b40 = 15;
            s.field_79fde4 = 0;
        }
        return true;
    };
    if (limit_reached()) return -1; // 0x421f29
    const auto left = std::int32_t(std::int16_t(s.field_773440[t]));
    const auto half_w = std::int32_t(std::int16_t(std::uint16_t(std::int16_t(s.field_77b460[t]) - left) )) >> 1;
    const auto top = std::int32_t(std::int16_t(s.field_77b470[t]));
    const auto half_h = std::int32_t(std::int16_t(std::uint16_t(std::int16_t(s.field_77b480[t]) - top))) >> 1;
    const bool computer = std::int16_t(s.field_803c40) < team;
    auto magnitude = [](std::int32_t v) { auto m = std::int16_t(v); return std::int32_t(m < 0 ? std::int16_t(-m) : m); };
    if (type == 6 || type == 14) {
        // 0x422119: near the team's area, by the footprint's corner.
        const auto dx = magnitude(x - left - half_w), dy = magnitude(y - top - half_h);
        const auto reach = computer ? 0x14 : 0xa;
        if (half_w + reach < dx || half_h + reach < dy) return -1;
    } else if (type != 0 && type != 1 && type != 3) {
        // 0x421fd9: near the team's area, by the footprint's centre, and every
        // tile of the footprint on open ground.
        const auto dx = magnitude(x + (w / 2 - left - half_w)), dy = magnitude(y + (h / 2 - top - half_h));
        const auto reach = computer ? 0xb : 5;
        if (half_w + reach < dx || half_h + reach < dy) return -1;
        for (std::int32_t row = 0; row < h; ++row)
            for (std::int32_t column = 0; column < w; ++column) {
                if (tile_at(column, row) == -1) continue;
                const auto cell = (column + x) * 128 + row + y;
                if (cell < 0 || std::size_t(cell) >= s.grid_8352f0.size()) throw std::runtime_error("Cell outside 0x8352f0 at 0x4220de");
                if (s.grid_8352f0[std::size_t(cell)] != 1) return -1;
            }
    }
    // 0x4221bd: no unit marks, open or class-2 ground, and no reserved
    // terrain under the footprint's tiles.
    for (std::int32_t row = y; row < y + h; ++row)
        for (std::int32_t column = x; column < x + w; ++column) {
            if (tile_at(column - x, row - y) == -1) continue;
            const auto cell = column * 128 + row;
            if (cell < 0 || std::size_t(cell) >= s.grid_8352f0.size()) throw std::runtime_error("Cell outside 0x8352f0 at 0x422211");
            if (world.mission.grids.coordinate_types[std::size_t(cell)]) return -1;
            const auto kind = s.grid_8352f0[std::size_t(cell)];
            if (!kind || kind > 2) return -1;
            const auto tile = std::uint16_t(world.layers.t.at(2 * std::size_t(cell)) | world.layers.t.at(2 * std::size_t(cell) + 1) << 8);
            if (tile == 6 || tile == 7 || tile == 8) return -1;
            if (tile >= 0xe46 && tile <= 0x102e) return -1;
            if (tile == 0x491 || tile == 0x492 || tile == 0x49b || tile == 0x49c) return -1;
        }
    if (type == 1 && s.grid_8352f0[std::size_t(x * 128 + y)] != 1) return -1;
    if (limit_reached()) return -1; // 0x422309
    std::int16_t slot;
    if (!s.field_6e5a60) {
        slot = world.reserve_building(s, team);
        if (slot < 0) return -1;
    } else {
        slot = std::int16_t(s.field_4b5654);
    }
    s.field_4b5654 = slot;
    if (s.reset.field_71667c != 1) {
        // 0x4224e3: place it now (message type 1 runs here with 0x71667c = 0).
        const auto footprint = world.place_tail(s, type, team, x, y);
        return world.finish_building(s, type, team, x, y, footprint);
    }
    bool send = local;
    if (computer && s.field_4aee00 == 1) send = true;
    if (!send) return 0;
    const auto second = world.reserve_building(s, team); // 0x42240a
    if (second < 0) return -1;
    auto& o = step.command_773410;
    o.bytes.fill(0); // rep stosl x9, stosw
    step.field_9e2d80 = 0x26;
    o.set16(0, std::uint16_t(type));
    o.set16(2, std::uint16_t(team));
    o.set16(4, std::uint16_t(x));
    o.set16(6, std::uint16_t(y));
    o.set16(8, std::uint16_t(second));
    push_command(s.commands, o, 1, "Command ring entry outside 0x671a20 at 0x42249e");
    return 0;
}

// 0x448730(team, x, y, w, h) (1744 FPO bytes): up to 13 steps of a spiral
// search, resumed across calls, for a w x h site near (x, y) for the team
// 0x5bcd74. Returns 1 when only a farther site was found, 9 after 10 rings,
// else 0. See docs/memory-map.md for the original's two slips kept here.
std::int16_t find_site(StepContext& context, std::int16_t team, std::int16_t x,
                       std::int16_t y, std::int16_t w, std::int16_t h) {
    auto& s = context.s;
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || current >= 8) throw std::runtime_error("Team outside 0x4e08a8 at 0x448740");
    const auto c = std::size_t(current);
    auto& rows = s.team_rows;
    const auto W = [](std::int32_t v) { return std::uint16_t(v); };
    const auto I = [](std::uint16_t v) { return std::int32_t(std::int16_t(v)); };
    auto owner = [&](std::int32_t cell) -> std::uint8_t {
        if (std::size_t(cell) < s.grid_8464f0.size()) return s.grid_8464f0[cell];
        // 0x84a4f0..0x84a4ff is the gap before the overlay at 0x84a500.
        if (cell >= 0x4000 && cell < 0x4010) return 0;
        const auto offset = std::uint32_t(cell) - 0x4010u;
        if (offset < context.world.layers.ovl.size()) return context.world.layers.ovl[offset];
        throw std::runtime_error("Unknown owner byte at 0x448a77");
    };
    std::int16_t result = 0;
    if (!rows.field_859720[c]) {
        s.site_ring_4e0ad0[c] = 1;
        s.site_x_4e09e0[c] = W(x - w);
        s.site_y_4e0928[c] = W(y - h);
        s.site_x_end_4e08b8[c] = W(x + w + 1);
        s.site_y_end_4e09b0[c] = W(y + h + 1);
        s.site_x0_4e08d8[c] = W(x);
        s.site_y0_4e09a0[c] = W(y);
        s.site_phase_4e08a8[c] = 0;
        rows.field_859720[c] = 1;
        s.site_x1_4e08e8[c] = W(x + 3);
        s.site_y1_4e08f8[c] = W(y + 2);
        s.site_w_4e0918[c] = W(w);
        s.site_h_4e08c8[c] = W(h);
    }
    if (s.site_phase_4e08a8[c] == 2) {
        rows.field_8030f0[c] = s.site_best_x_4e0908[c];
        rows.field_803100[c] = s.site_best_y_4e09d0[c];
        s.site_w_4e0918[c] = W(w);
        s.site_h_4e08c8[c] = W(h);
    }
    for (std::int32_t iteration = 0;;) {
        if (I(rows.field_8030f0[c]) != -1) break;
        const auto sx = I(s.site_x_4e09e0[c]);
        ++iteration;
        if (I(s.site_x0_4e08d8[c]) <= sx && I(s.site_x1_4e08e8[c]) >= sx && I(s.site_y0_4e09a0[c]) <= I(s.site_y_4e0928[c]) &&
            I(s.site_y1_4e08f8[c]) >= sx) { // 0x448899 compares the x step with the y bound
            s.site_x_4e09e0[c] = W(sx + 1);
        } else {
            const auto sy = I(s.site_y_4e0928[c]);
            s.site_cand_x_4e09c0[c] = W(sx);
            s.site_cand_y_4e09f0[c] = W(sy);
            s.site_x_4e09e0[c] = W(sx + 1);
            if (I(s.site_x_end_4e08b8[c]) <= I(W(sx + 1))) {
                const auto ring = I(s.site_ring_4e0ad0[c]);
                s.site_x_4e09e0[c] = W(x - I(W(I(s.site_w_4e0918[c]) * ring)));
                s.site_y_4e0928[c] = W(sy + 1);
                if (I(s.site_y_end_4e09b0[c]) <= I(W(sy + 1))) {
                    if (s.site_phase_4e08a8[c]) { // 0x448ddd
                        s.site_phase_4e08a8[c] = 2;
                        result = 1;
                        break;
                    }
                    const auto next = I(W(ring + 1));
                    const auto span_x = I(W(I(s.site_w_4e0918[c]) * next));
                    s.site_ring_4e0ad0[c] = W(next);
                    s.site_x_4e09e0[c] = W(x - span_x);
                    const auto span_y = I(W(I(s.site_h_4e08c8[c]) * next));
                    s.site_phase_4e08a8[c] = 0;
                    s.site_y_4e0928[c] = W(y - span_y);
                    s.site_x_end_4e08b8[c] = W(span_x + x + 4);
                    s.site_y_end_4e09b0[c] = W(span_y + y + 3);
                    if (next > 10) return 9;
                }
            }
            // 0x44899e: keep the site inside the map; the y test writes x.
            if (0x7f - I(s.site_w_4e0918[c]) <= sx) s.site_cand_x_4e09c0[c] = W(0x7e - I(s.site_w_4e0918[c]));
            if (0x7f - I(s.site_h_4e08c8[c]) <= sy) s.site_cand_x_4e09c0[c] = W(0x7e - I(s.site_h_4e08c8[c]));
            if (I(s.site_cand_x_4e09c0[c]) < 1) s.site_cand_x_4e09c0[c] = 1;
            if (sy < 1) s.site_cand_y_4e09f0[c] = 1;
            bool blocked = false;
            for (std::int32_t k = 0; k < I(s.site_w_4e0918[c]); ++k)
                for (std::int32_t d = 0; d < I(s.site_h_4e08c8[c]); ++d) {
                    // In B11 a 6 x 4 site can extend through cell 0x4001.
                    const auto cell = ((I(s.site_cand_x_4e09c0[c]) + k) << 7) + I(s.site_cand_y_4e09f0[c]) + d;
                    const auto kind = terrain_byte(context, cell, "Unknown terrain byte at 0x448a61");
                    if (kind != 1 && !(kind == 2 && owner(cell) == team)) blocked = true;
                    if (occupancy_cell(context, cell, "Unknown occupancy byte at 0x448a85")) blocked = true;
                }
            bool near = false;
            if (!blocked) {
                near = true;
                const auto left = I(s.field_773440[c]);
                const auto half_w = I(W(I(W(I(s.field_77b460[c]) - left)) >> 1));
                const auto half_h = I(W(I(W(I(s.field_77b480[c]) - I(s.field_77b470[c]))) >> 1));
                auto dx = I(W(I(W(I(W(I(W(I(s.site_w_4e0918[c]) / 2)) - left)) - half_w)) + I(s.site_cand_x_4e09c0[c])));
                auto dy = I(W(I(W(I(W(I(W(I(s.site_h_4e08c8[c]) / 2)) - I(s.field_77b470[c]))) - half_h)) + I(s.site_cand_y_4e09f0[c])));
                if (dx < 0) dx = I(W(-dx));
                if (dy < 0) dy = I(W(-dy));
                const auto reach = s.field_878200 == 6 || s.field_878200 == 10 ? 0x14 : 0xb;
                if (half_w + reach < dx || half_h + reach < dy) near = false;
            }
            if (blocked) {
                rows.field_8030f0[c] = 0xffff;
                rows.field_7f7df0[c] = rows.field_7fbe30[c];
            } else if (near) {
                rows.field_8030f0[c] = s.site_cand_x_4e09c0[c];
                rows.field_803100[c] = s.site_cand_y_4e09f0[c];
            } else {
                const auto phase = s.site_phase_4e08a8[c];
                if (phase != 2) {
                    s.site_phase_4e08a8[c] = 1;
                    if (!phase) {
                        s.site_best_x_4e0908[c] = s.site_cand_x_4e09c0[c];
                        s.site_best_y_4e09d0[c] = s.site_cand_y_4e09f0[c];
                    } else {
                        const auto a = I(W(x - I(s.site_cand_x_4e09c0[c]))), b = I(W(y - I(s.site_cand_y_4e09f0[c])));
                        const auto e = I(W(x - I(s.site_best_x_4e0908[c]))), f = I(W(y - I(s.site_best_y_4e09d0[c])));
                        const auto candidate = I(W(I(W(a * a)) + I(W(b * b))));
                        const auto best = I(W(I(W(e * e)) + I(W(f * f))));
                        if (candidate <= best) {
                            s.site_best_x_4e0908[c] = s.site_cand_x_4e09c0[c];
                            s.site_best_y_4e09d0[c] = s.site_cand_y_4e09f0[c];
                        }
                    }
                }
                rows.field_8030f0[c] = 0xffff;
                rows.field_7f7df0[c] = rows.field_7fbe30[c];
            }
        }
        if (iteration >= 13) break;
    }
    if (I(rows.field_8030f0[c]) == -1) return result;
    // 0x448cd3: the site; mark the footprint (8 x 8 of a 9 x 9 row).
    rows.field_859720[c] = 0;
    s.site_phase_4e08a8[c] = 0;
    for (std::int32_t d = 0; d < 8; ++d)
        for (std::int32_t e = 0; e < 8; ++e) {
            auto& mark = s.footprint_8031a0[81 * c + 9 * std::size_t(d) + std::size_t(e)];
            mark = 0;
            if (d < I(s.site_w_4e0918[c]) && e < I(s.site_h_4e08c8[c])) {
                const auto cell = ((I(rows.field_8030f0[c]) + d) << 7) + I(rows.field_803100[c]) + e;
                if (terrain_byte(context, cell, "Unknown terrain byte at 0x448d5e") != 2) mark = 1;
            }
        }
    s.field_803c10[c] = rows.field_8030f0[c];
    s.field_803c20[c] = rows.field_803100[c];
    if (s.site_w_4e0918[c] == 1) rows.field_7f7df0[c] = rows.field_7fbe30[c];
    rows.field_70db50[c] = 0; // set to 1 and back around the copies above
    return 0;
}

namespace {
// 0x448390(team, type) (928 FPO bytes): a computer team places a building.
// The cash test and its failure marks use 0x5bcd74, the rest the
// team argument. The debug text needs 0x4b8b20 = 1 (never).
void place_building(StepContext& context, std::int16_t team, std::int16_t type) {
    auto& s = context.s;
    auto& rows = s.team_rows;
    if (team < 0 || std::size_t(team) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x4483fc");
    const auto t = std::size_t(team);
    s.rows_5bbd40[t].set32(0x1c, std::uint32_t(std::int32_t(type)));
    s.field_878200 = std::uint16_t(type);
    if (type < 0 || std::size_t(type) >= context.world.tables.buildings.size())
        throw std::runtime_error("Building type outside 0x4bb7b8 at 0x448413");
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || std::size_t(current) >= rows.field_7533e0.size()) throw std::runtime_error("Team outside 0x7533e0 at 0x44844c");
    const auto c = std::size_t(current);
    auto cost = context.world.tables.buildings[std::size_t(type)].i32(0xc);
    if (std::int32_t(rows.field_7533e0[c]) > 0) cost /= 2;
    if (std::int32_t(rows.field_834a00[c]) < cost) {
        rows.field_8030f0[c] = 0xffff;
        rows.field_6e5c30[c] = 0xffff;
        return;
    }
    if (std::int16_t(rows.field_8030f0[t]) == -1) {
        // 0x4484b9: the footprint words of the building row (+0 and +4 of the
        // 0x6df140 variant), each plus one.
        const auto& row = context.world.tables.buildings[std::size_t(type)];
        const auto variant = unsigned(std::int16_t(rows.field_6df140[t])) * 2;
        if (variant + 6 > row.bytes.size()) throw std::runtime_error("Building variant outside 0x4bb7b8 at 0x448413");
        const auto w = std::int16_t(row.i16(variant) + 1), h = std::int16_t(row.i16(4 + variant) + 1);
        const auto found = find_site(context, team, std::int16_t(rows.field_70d860[t]), std::int16_t(s.field_70db40[t]), w, h);
        rows.field_6e5c30[t] = std::uint16_t(found);
        if (found != 9) return;
        // 0x4484ec: give up on this area and restart from another building
        // of the team (not an HQ of type 6 or 3, not the current one).
        const auto total = std::int16_t(s.field_83a402);
        for (auto k = total; k >= 0; k = std::int16_t(k - 1)) {
            auto index = std::int16_t(rows.field_70d840[t] + k);
            if (total <= index) index = std::int16_t(index - total);
            if (index < 0 || std::size_t(index) >= context.world.buildings.size())
                throw std::runtime_error("Building outside 0x805df0 at 0x44851f");
            const auto& b = context.world.buildings[std::size_t(index)];
            const auto kind = b.i32(4);
            if (kind == 6 || b.i32(0) != team || kind == 3) continue;
            if (b.i32(0x18) == std::int16_t(rows.field_70d860[t]) || b.i32(0x1c) == std::int16_t(s.field_70db40[t])) continue;
            rows.field_859720[t] = 0;
            rows.field_70d840[t] = std::uint16_t(index);
            rows.field_70d860[t] = std::uint16_t(b.u32(0x18));
            s.field_70db40[t] = std::uint16_t(b.u32(0x1c));
            return;
        }
        return;
    }
    if (rows.field_70db50[t]) return;
    if (rows.field_6e5c30[t]) {
        rows.field_8030f0[t] = 0xffff;
        return;
    }
    rows.field_859720[t] = 0;
    const auto made = order_building(context, type, team, std::int16_t(rows.field_8030f0[t] + 1),
                                     std::int16_t(rows.field_803100[t] + 1)); // 0x4485e6
    // 0x4485f1: the next site may come after the building's own delay.
    const auto delay = context.world.tables.buildings[std::size_t(type)].i16(0x10);
    rows.field_7f7df0[t] = std::uint16_t(-10 - delay);
    if (std::int32_t(rows.field_7533e0[t]) > 0) rows.field_7f7df0[t] = std::uint16_t((-10 - std::int32_t(delay)) / 4);
    rows.field_8030f0[t] = 0xffff;
    if (made == -1) {
        // 0x448641: refused; move to another building of the team.
        rows.field_7f7df0[t] = rows.field_7fbe30[t];
        const auto total = std::int16_t(s.field_83a402);
        for (std::int16_t k = 0; k < total; k = std::int16_t(k + 1)) {
            auto index = std::int16_t(rows.field_70d840[t] + k);
            if (total <= index) index = std::int16_t(index - total);
            if (index < 0 || std::size_t(index) >= context.world.buildings.size())
                throw std::runtime_error("Building outside 0x805df0 at 0x44868f");
            const auto& b = context.world.buildings[std::size_t(index)];
            if (b.i32(0) != team || b.i32(0x18) == std::int16_t(rows.field_70d860[t]) ||
                b.i32(0x1c) == std::int16_t(s.field_70db40[t]))
                continue;
            rows.field_859720[t] = 0;
            rows.field_8030f0[t] = 0xffff;
            rows.field_70d860[t] = std::uint16_t(b.u32(0x18));
            s.field_70db40[t] = std::uint16_t(b.u32(0x1c));
            rows.field_70d840[t] = std::uint16_t(index);
            break;
        }
    } else {
        s.field_4b8b28[t] = 0;
        s.rows_5bbd40[t].set32(0x1c, 0xffffffffu);
    }
    rows.field_8030f0[t] = 0xffff;
}

// 0x469e80 (1840 FPO bytes): turn 1 at its limit, weighing units against
// buildings. See docs/memory-map.md. Unit records 14, 2 and 33 stand in for
// unit types (the original reads them from the live unit table).
void weigh_options(StepContext& context) {
    auto& s = context.s;
    auto& world = context.world;
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || std::size_t(current) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x469eac");
    const auto c = std::size_t(current);
    std::int32_t enemy = 0;
    for (std::int32_t t = 1; t <= std::int16_t(s.field_834f88); ++t) {
        if (std::size_t(t) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x469ebd");
        const auto sum = s.rows_5bbd40[std::size_t(t)].i32(0x14);
        if (enemy < sum && std::int16_t(s.field_5bcd74) != t) enemy = sum;
    }
    for (std::int32_t i = 0; i < std::int32_t(std::int16_t(s.field_834f88)) - 2; ++i)
        enemy = std::int32_t(std::uint32_t(enemy >> 8) * 204u);
    const auto& rules = world.tables.units;
    const auto& counts = s.team_rows.field_834a80;
    auto count = [&](unsigned type) {
        const auto k = c * 80 + type;
        if (k >= counts.size()) throw std::runtime_error("Team outside 0x834a80 at 0x469f52");
        return std::int16_t(counts[k]);
    };
    std::int32_t best = 0;
    bool weigh = true;
    if (const auto own = s.rows_5bbd40[c].i32(0x14)) weigh = fixed_divide(enemy, own, "Divide error at 0x469f33") > 0x20000;
    if (weigh) {
        std::int32_t affordable = 0; // 0x14(%esp), set only with type 5 units
        auto option = [&](std::size_t reference) {
            std::int32_t weight = 1;
            if (rules[reference].i16(0x1a))
                weight = fixed_divide(std::int32_t(rules[19].i16(0x1a)) << 16, std::int32_t(rules[reference].i16(0x1a)) << 16,
                                      "Divide error at 0x469fb1");
            if (!weight) weight = 0x10000;
            const auto& classes = world.tables.field_4b5ee8;
            const auto attack = classes.i32(8 + 80 * unsigned(combat_class(
                unit_row(world, std::int32_t(reference), "Unit outside 0x67fe10 at 0x469fd3").i16(0x94))));
            const auto defence = classes.i32(8 + 80 * unsigned(combat_class(rules[19].i16(0x16))));
            const auto ratio = fixed_divide(attack, defence, "Divide error at 0x46a098");
            const auto value = std::int32_t(std::uint32_t(ratio >> 8) * std::uint32_t(weight >> 8)) >> 10;
            return std::int32_t(std::uint32_t(value) * std::uint32_t(std::int32_t(std::uint32_t(affordable) << 16) >> 8));
        };
        std::int32_t first = 0, second = 0, third = 0;
        if (count(5)) {
            const auto price = rules[14].i32(0xc); // idivl 0x4c0c8c reads two words
            if (!price) throw std::runtime_error("Divide error at 0x469f70");
            affordable = std::int32_t(s.team_rows.field_834a00[c]) / price;
            first = option(14);
        }
        if (count(9)) second = option(2);
        if (count(13)) third = option(33);
        best = first > second ? first : second;
        if (third > best) best = third;
    }
    if (best) return;
    // 0x46a38f: weights for building types 0..22 into 0x666c60.
    const auto cash = std::int32_t(s.team_rows.field_834a00[c]);
    for (unsigned type = 0; type < 23; ++type) {
        auto value = std::int32_t(world.tables.building_values.i16(2 * type)) << 16;
        const auto built = count(type);
        for (std::int16_t k = built; k > 0; k = std::int16_t(k - 1)) value = std::int32_t(std::uint32_t(value >> 8) * 12u);
        value = std::int32_t(std::uint32_t(value) & 0xffff0000u);
        const auto price = world.tables.buildings[type].i32(0xc);
        if (price + (price >> 1) > cash && built > 0) value = 0;
        switch (type) { // 0x46a584/0x46a598
        case 2:
            value = std::int16_t(s.team_rows.field_763380[c]) < std::int16_t(s.team_rows.field_6683d0[c]) ? 0 : 0x27100000;
            break;
        case 5: case 9: case 13: break;
        default: value = 0; break;
        }
        s.weight_666c60[type] = value;
    }
}

// 0x46a5b0 (144 FPO bytes): the heaviest building type of 0x666c60 that the
// tech level (0xa23500, 3 when 0) allows goes to 0x448390(team, type);
// disallowed ones are zeroed and the search repeats.
void pick_building(StepContext& context) {
    auto& s = context.s;
    auto& world = context.world;
    while (true) {
        std::int32_t best = 0, pick = 0;
        bool found = false;
        for (std::int32_t k = 0; k <= 0x16; ++k)
            if (best < s.weight_666c60[std::size_t(k)]) {
                pick = k;
                best = s.weight_666c60[std::size_t(k)];
                found = true;
            }
        if (!found) return;
        const auto tech = s.profile.tech_level ? s.profile.tech_level : 3u;
        const auto at = tech + 10u * unsigned(pick);
        if (at >= world.tables.building_tech.bytes.size()) throw std::runtime_error("Tech outside 0x4addc0 at 0x46a602");
        if (world.tables.building_tech.bytes[at]) {
            place_building(context, std::int16_t(s.field_5bcd74), std::int16_t(pick)); // 0x46a60d
            return;
        }
        s.weight_666c60[std::size_t(pick)] = 0;
    }
}

} // namespace

// 0x423250 BuildingOrders(building, order, time, type, flag) (frame-based).
// While 0x71667c is 1 the order becomes command 5 for the owner's machine,
// its time at least 0x803c48 + 10 and quartered by a running 0x7533e0 or
// 0x9d5a70 of the owner.
void building_orders(StepContext& context, std::int16_t index, std::int16_t order, std::int16_t time, std::int16_t type,
                     std::int16_t flag) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (index < 0 || std::size_t(index) >= world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x423268");
    auto& b = world.buildings[std::size_t(index)];
    const auto team = b.i32(0);
    if (!team || !b.i32(8)) return;
    if (std::int32_t(std::int16_t(s.field_803c48)) + 10 > time) time = std::int16_t(s.field_803c48 + 10);
    if (s.reset.field_71667c != 1) {
        if (order == 0x3e7) {
            b.set32(0xac, std::uint32_t(std::int32_t(type)));
            b.set32(0xb0, std::uint32_t(std::int32_t(flag)));
            return;
        }
        // 0x4233fa: the order itself; order 2 (produce) also takes the time,
        // the unit type and the flag. The production log after it needs
        // 0x4af630 = 1, which the image never sets.
        b.set32(0xac, 0xffffffffu);
        b.set32(0xb0, 0xffffffffu);
        b.set32(0x68, std::uint32_t(std::int32_t(order)));
        if (order != 2) return;
        b.set32(0x6c, std::uint32_t(std::int32_t(time)));
        b.set32(0x70, std::uint32_t(std::int32_t(time)));
        b.set32(0xa4, std::uint32_t(std::int32_t(type)));
        b.set32(0xa8, std::uint32_t(std::int32_t(flag)));
        return;
    }
    if (team < 0 || std::size_t(team) >= s.team_rows.field_7533e0.size()) throw std::runtime_error("Team outside 0x7533e0 at 0x4232b2");
    if (std::int32_t(s.team_rows.field_7533e0[std::size_t(team)]) > 0) time = std::int16_t(time / 4);
    if (std::int32_t(s.reset.counters_40f5f6[1].at(std::size_t(team))) > 0) time = std::int16_t(time / 4); // 0x9d5a70
    bool send = std::int16_t(s.field_668ccc) == team;
    if (std::int16_t(s.field_803c40) < team && s.field_4aee00 == 1) send = true;
    if (!send) return;
    auto& o = step.command_773410;
    o.bytes.fill(0); // rep stosl x9, stosw
    step.field_9e2d80 = 0x26;
    o.set16(0, std::uint16_t(index));
    o.set16(2, std::uint16_t(order));
    o.set16(4, std::uint16_t(time));
    o.set16(6, std::uint16_t(type));
    o.set16(8, std::uint16_t(flag));
    push_command(s.commands, o, 5, "Command ring entry outside 0x671a20 at 0x423393");
}

namespace {
// 0x4698f0 (1424 FPO bytes): turn 2, building units. See docs/memory-map.md.
void build_units(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || std::size_t(current) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46990c");
    const auto c = std::size_t(current);
    std::int32_t need = 0;
    for (std::int32_t t = 1; t <= std::int16_t(s.field_834f88); ++t) {
        if (std::size_t(t) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x469919");
        const auto sum = s.rows_5bbd40[std::size_t(t)].i32(0x14);
        if (sum > need && std::int16_t(s.field_5bcd74) != t) need = sum;
    }
    if (!need) {
        // 0x469940: unit 14 against the unit table's row 19, as in 0x468300.
        const auto& rules = world.tables.units;
        std::int32_t weight = 1;
        if (rules[14].i16(0x1a))
            weight = fixed_divide(std::int32_t(rules[19].i16(0x1a)) << 16, std::int32_t(rules[14].i16(0x1a)) << 16,
                                  "Divide error at 0x46997c");
        if (!weight) weight = 0x10000;
        const auto& classes = world.tables.field_4b5ee8;
        const auto attack = classes.i32(8 + 80 * unsigned(combat_class(unit_row(world, 14, "Unit outside 0x67fe10 at 0x469993").i16(0x94))));
        const auto defence = classes.i32(8 + 80 * unsigned(combat_class(rules[19].i16(0x16))));
        const auto ratio = fixed_divide(attack, defence, "Divide error at 0x469ac2");
        auto value = std::uint32_t(weight >> 8) * std::uint32_t(ratio >> 8);
        value &= 0xfffffc03u;
        need = (std::int32_t(value) >> 2) * 10;
    }
    auto limit = std::int32_t(std::uint32_t(std::int32_t(std::int16_t(s.profile.difficulty_507484)) + 1) << 16) >> 2;
    const auto half = std::int32_t(std::int16_t(std::int32_t(std::int16_t(s.field_834f88)) / 2));
    limit = std::int32_t(std::uint32_t(limit) * std::uint32_t(half));
    need >>= 8;
    limit = std::int32_t(std::uint32_t(limit) + 0x38000u) >> 8;
    limit = std::int32_t(std::uint32_t(limit) * std::uint32_t(need));
    if (c >= s.field_6665f0.size()) throw std::runtime_error("Team outside 0x6665f0 at 0x469b06");
    limit = std::int32_t(std::uint32_t(limit) << (s.field_6665f0[c] & 31));
    if (s.rows_5bbd40[c].i32(0x14) > limit) return;
    // 0x469b35: buildings by type.
    std::array<std::int16_t, 23> counts{};
    const auto buildings = s.rows_5bbd40[c].u32(0xc);
    for (auto address = buildings; address;) {
        const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x469b54");
        const auto& b = record_at(world.buildings, 0x805df0u, 0xe0u, node.u32(0xc), "Building outside 0x805df0 at 0x469b5a");
        const auto type = b.i32(4);
        if (type < 0 || std::size_t(type) >= counts.size()) throw std::runtime_error("Building type outside the counts at 0x469b5d");
        counts[std::size_t(type)] = std::int16_t(counts[std::size_t(type)] + 1);
        address = node.u32(0x4);
    }
    // 0x469b66: the first affordable unit whose building exists, from a list
    // chosen by 0x6df140, at a random step (or reversed while 0x666610 runs).
    if (c >= s.field_666610.size() || c >= s.team_rows.field_6df140.size()) throw std::runtime_error("Team outside 0x666610 at 0x469b6d");
    const bool reverse = s.field_666610[c] != 0;
    const auto& lists = world.tables.unit_choices;
    const bool second = s.team_rows.field_6df140[c] == 0;
    std::int16_t unit_type = 0, building_type = 0;
    bool found = false;
    for (std::int16_t i = 0; i < 20; i = std::int16_t(i + 1)) {
        auto step_index = std::int32_t(i);
        if (!reverse) {
            step_index += std::int32_t(cursors.main.mask(3));
            if (step_index > 0x13) step_index = 0x13;
        }
        const auto k = unsigned(reverse ? 0x13 - step_index : step_index);
        unit_type = lists.i16((second ? 0x50u : 0u) + 2 * k);
        building_type = lists.i16((second ? 0x78u : 0x28u) + 2 * k);
        if (building_type < 0 || std::size_t(building_type) >= counts.size() || unit_type < 0 ||
            std::size_t(unit_type) >= s.profile.vehicles.size() || std::size_t(unit_type) >= world.tables.units.size())
            throw std::runtime_error("Unit choice outside its tables at 0x469c0c");
        if (counts[std::size_t(building_type)] && s.profile.vehicles[std::size_t(unit_type)] &&
            std::int32_t(s.team_rows.field_834a00[c]) >= world.tables.units[std::size_t(unit_type)].i16(0xc)) {
            found = true;
            break;
        }
    }
    if (!found) return;
    // 0x469c65: no building of that type may be busy (+0x68 = 2).
    for (auto address = buildings; address;) {
        const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x469c81");
        const auto& b = record_at(world.buildings, 0x805df0u, 0xe0u, node.u32(0xc), "Building outside 0x805df0 at 0x469c84");
        if (b.i32(4) == building_type && b.i32(0x68) == 2) return;
        address = node.u32(0x4);
    }
    auto cost = world.tables.units[std::size_t(unit_type)].i16(0xc);
    if (std::int32_t(s.team_rows.field_7533e0[c]) > 0) cost = std::int16_t(cost / 2);
    if (std::int32_t(s.team_rows.field_834a00[c]) < cost) return;
    // 0x469cf2: a random idle building of that type owned by a computer team.
    const auto pick = cursors.main.remainder(std::uint32_t(std::int32_t(counts[std::size_t(building_type)])));
    std::int16_t seen = 0;
    for (auto address = buildings; address;) {
        const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x469d19");
        const auto& b = record_at(world.buildings, 0x805df0u, 0xe0u, node.u32(0xc), "Building outside 0x805df0 at 0x469d1c");
        if (b.i32(4) == building_type) {
            if (!b.i32(0x68) && seen == std::int16_t(pick)) {
                const auto index = node.i16(0x10);
                if (index < 0 || std::size_t(index) >= world.buildings.size())
                    throw std::runtime_error("Building outside 0x805df0 at 0x469d42");
                if (world.buildings[std::size_t(index)].i32(0) > std::int16_t(s.field_803c40)) {
                    // 0x469d5b: the unit's build time +0x10, halved when two or
                    // more buildings of the type exist.
                    const auto divisor = counts[std::size_t(building_type)] >= 2 ? 2 : 1;
                    const auto time = std::int32_t(world.tables.units[std::size_t(unit_type)].i16(0x10)) / divisor;
                    building_orders(context, index, 2, std::int16_t(time), unit_type, 1); // 0x469d84
                    if (s.field_6665f0[c]) s.field_6665f0[c] = s.field_6665f0[c] - 1;
                    return;
                }
            }
            seen = std::int16_t(seen + 1);
        }
        address = node.u32(0x4);
    }
}

// 0x468920(node, range) (448 FPO bytes): enemy unit nodes (teams 1..0x834f88
// but 0x5bcd74) within the range of the node's cell, or whose weapon range
// (+0x92) exceeds 32 x the distance, nearest first, into 0x665690.
void enemies_near(MissionStart& s, const ObjectWorld& world, const Record<100>& node, std::int32_t range) {
    s.count_5bb520 = 0;
    s.enemies_665690[0] = 0;
    std::int16_t x = 0, y = 0;
    const auto kind = std::int8_t(node.bytes[0x36]);
    if (kind == 0) {
        const auto& u = record_at(world.units, 0x67fe10u, 0x6d0u, node.u32(0xc), "Unit outside 0x67fe10 at 0x468aa3");
        x = std::int16_t(u.i32(0x18) >> 21);
        y = std::int16_t(u.i32(0x1c) >> 21);
    } else if (kind == 1) {
        const auto& b = record_at(world.buildings, 0x805df0u, 0xe0u, node.u32(0xc), "Building outside 0x805df0 at 0x468ab7");
        x = std::int16_t(b.i16(0x18) + std::int16_t(b.i32(0x20) / 2));
        y = std::int16_t(b.i16(0x1c) + std::int16_t(b.i32(0x24) / 2));
    } else {
        throw std::runtime_error("Unported uninitialized position at 0x46894f");
    }
    std::size_t count = 0;
    for (std::int32_t t = 1; t <= std::int16_t(s.field_834f88); ++t) {
        if (std::size_t(t) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46897a");
        for (auto address = s.rows_5bbd40[std::size_t(t)].u32(0x10); address;) {
            const auto& other = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x468984");
            const auto& u = record_at(world.units, 0x67fe10u, 0x6d0u, other.u32(0xc), "Unit outside 0x67fe10 at 0x468987");
            const auto team = u.i16(0);
            if (std::int32_t(team) != std::int32_t(s.field_5bcd74) && team >= 1 && team <= std::int16_t(s.field_834f88)) {
                const std::int32_t d = distance(x, y, std::int16_t(u.i32(0x18) >> 21), std::int16_t(u.i32(0x1c) >> 21));
                if (d < range || std::int32_t(u.i16(0x92)) > d * 32) {
                    if (count + 1 >= s.enemies_665690.size()) throw std::runtime_error("List outside 0x665690 at 0x4689e6");
                    s.distance_5bcd80[count] = std::uint8_t(d);
                    s.enemies_665690[count] = address;
                    s.taken_667f00[count] = 0;
                    ++count;
                }
            }
            address = other.u32(0x4);
        }
    }
    s.count_5bb520 = std::uint16_t(count);
    for (std::size_t i = 0; i + 1 < count; ++i)
        for (std::size_t j = i + 1; j < count; ++j)
            if (s.distance_5bcd80[i] > s.distance_5bcd80[j]) {
                std::swap(s.enemies_665690[i], s.enemies_665690[j]);
                std::swap(s.distance_5bcd80[i], s.distance_5bcd80[j]);
            }
    s.enemies_665690[count] = 0;
}

// 0x469020(node, mode) (1872 FPO bytes): send the team's nearest units
// against the enemies near the node until each enemy's strength (+0x2c) is
// matched. See docs/memory-map.md for the original's slips kept here.
void assign_attackers(StepContext& context, std::uint32_t node_address, std::int16_t mode) {
    auto& s = context.s;
    auto& world = context.world;
    // 0x46902f and 0x4691a7 compute two 16.16 quotients that are never used.
    auto& node = pool_node(s, node_address, "Pool link outside 0x5bdbf0 at 0x4691c9");
    if (mode < 0 || mode > 2) throw std::runtime_error("Mode outside 0x4c4208 at 0x4691c1");
    const std::int32_t range = mode == 0 ? 5 : mode == 1 ? 7 : 10; // 0x4c4208
    if (node.bytes[0x36] == 0 && node.bytes[0x38] == 4) return;
    s.field_4c4204 = 0;
    if (node.i32(0x14 + 4 * mode) <= 0) return;
    nearest_units(s, world, &node, 0, 0); // 0x4691fa
    std::uint32_t candidate = s.list_666cc0[0];
    if (!candidate) return;
    enemies_near(s, world, node, range); // 0x46921f
    // The nearest free enemy to a node, by the low words of the raw 16.16
    // positions (0x429cd0 takes words).
    auto nearest_enemy = [&](std::uint32_t from) {
        const auto& c = record_at(world.units, 0x67fe10u, 0x6d0u, pool_node(s, from, "Pool link outside 0x5bdbf0 at 0x469242").u32(0xc),
                                  "Unit outside 0x67fe10 at 0x469246");
        std::uint32_t best_node = 0;
        std::int32_t best = 0x71000000;
        for (std::int16_t k = 0; k < std::int16_t(s.count_5bb520); k = std::int16_t(k + 1)) {
            const auto& e = pool_node(s, s.enemies_665690[std::size_t(k)], "Pool link outside 0x5bdbf0 at 0x46923f");
            const auto& eu = record_at(world.units, 0x67fe10u, 0x6d0u, e.u32(0xc), "Unit outside 0x67fe10 at 0x46923f");
            const std::int32_t d = distance(std::int16_t(c.i32(0x18)), std::int16_t(c.i32(0x1c)), std::int16_t(eu.i32(0x18)),
                                            std::int16_t(eu.i32(0x1c)));
            if (!s.taken_667f00[std::size_t(k)] && d < best) {
                best_node = s.enemies_665690[std::size_t(k)];
                best = d;
            }
        }
        return best_node;
    };
    std::uint32_t target = nearest_enemy(candidate);
    if (!target) return;
    auto& first = pool_node(s, target, "Pool link outside 0x5bdbf0 at 0x469292");
    std::int16_t target_unit = first.i16(0x10);
    std::int32_t need = first.i32(0x2c);
    std::int32_t total = 0, gathered = 0;
    std::int16_t assigned = 0;
    std::optional<std::pair<std::int32_t, std::int32_t>> position;
    // 0x4693f8 and 0x46957e: order the gathered attackers, last first.
    auto dispatch = [&] {
        for (assigned = std::int16_t(assigned - 1); assigned >= 0; assigned = std::int16_t(assigned - 1)) {
            const auto k = std::size_t(assigned);
            auto& a = pool_node(s, s.attackers_5bbe20[k], "Pool link outside 0x5bdbf0 at 0x46940f");
            const auto aim = std::int16_t(s.targets_5bb530[k]);
            const bool same = a.bytes[0x38] == 4 && a.u32(0x3c) == node_address && a.i32(0x40) == aim;
            if (!same && a.bytes[0x38] != 6 &&
                unit_row(world, a.i16(0x10), "Unit outside 0x67fe10 at 0x469468").i16(0) > std::int16_t(s.field_803c40)) {
                a.bytes[0x38] = 4;
                a.set32(0x5c, 0);
                a.set32(0x3c, node_address);
                vehicle_orders(context, a.i16(0x10), 2, -1, aim, -1, -1); // tables 0x469740/0x469758: state 4 -> 2
            }
            a.set32(0x40, std::uint32_t(std::int32_t(aim)));
        }
        assigned = 0;
    };
    for (std::size_t p = 0; candidate && target;) {
        auto& c = pool_node(s, candidate, "Pool link outside 0x5bdbf0 at 0x4692be");
        bool usable = c.bytes[0x38] != 6;
        if (usable && c.bytes[0x38] == 4) {
            const auto& held = pool_node(s, c.u32(0x3c), "Pool link outside 0x5bdbf0 at 0x4692d9");
            if (held.i16(0x12) > node.i16(0x12)) usable = false;
        }
        if (usable) {
            auto strength = c.i32(0x2c);
            const auto kind = std::int8_t(c.bytes[0x36]);
            if (kind == 0) {
                const auto& r = record_at(world.units, 0x67fe10u, 0x6d0u, c.u32(0xc), "Unit outside 0x67fe10 at 0x46930a");
                position.emplace(r.i32(0x18), r.i32(0x1c));
            } else if (kind == 1) {
                const auto& r = record_at(world.buildings, 0x805df0u, 0xe0u, c.u32(0xc), "Building outside 0x805df0 at 0x46930a");
                position.emplace(r.i32(0x18), r.i32(0x1c));
            }
            if (!position) throw std::runtime_error("Unported uninitialized position at 0x46932e");
            // 0x46931b: the target's x (>> 21) stands for both of its coordinates.
            const auto tx = std::int16_t(unit_row(world, target_unit, "Unit outside 0x67fe10 at 0x469332").i32(0x18) >> 21);
            const std::int32_t d = distance(std::int16_t(position->first), std::int16_t(position->second), tx, tx);
            const auto falloff = fixed_divide(std::int32_t((0xb6u - std::uint32_t(d) * std::uint32_t(d)) << 16), 0xb60000, "Divide error at 0x469378");
            if (falloff > 0) strength = std::int32_t(std::uint32_t(falloff >> 8) * std::uint32_t(strength >> 8));
            const auto own = c.i32(0x2c);
            if (own - (own >> 2) < strength) {
                total += strength;
                gathered += strength;
                const auto k = std::size_t(assigned);
                if (k >= s.targets_5bb530.size() || k >= s.attackers_5bbe20.size() || k >= s.taken_667f00.size())
                    throw std::runtime_error("Attacker list outside 0x5bb530 at 0x4693d4");
                s.targets_5bb530[k] = std::uint16_t(target_unit);
                s.attackers_5bbe20[k] = candidate;
                s.taken_667f00[k] = 1; // indexed by the attacker count, not the enemy
                assigned = std::int16_t(assigned + 1);
                if (!need || gathered > need) {
                    dispatch();
                    target = nearest_enemy(candidate); // 0x4694d7
                    if (target) {
                        auto& next = pool_node(s, target, "Pool link outside 0x5bdbf0 at 0x469549");
                        target_unit = next.i16(0x10);
                        need = next.i32(0x2c);
                    } else {
                        need = 0;
                    }
                    gathered = 0;
                }
            }
        }
        ++p;
        if (p >= s.list_666cc0.size()) throw std::runtime_error("List outside 0x666cc0 at 0x46956b");
        candidate = s.list_666cc0[p];
    }
    (void)total;
    dispatch();
}

// A row of the card flags at 0x4c20d0 (12 bytes); card -1 reads the bytes
// before the table.
Record<12> card_row(const ObjectWorld& world, std::int32_t card) {
    // 0x44da10 compares two different records in the same expression.
    Record<12> row;
    if (card == -1) return world.tables.card_flags_before;
    if (card < 0 || std::size_t(card) * 12 + 12 > world.tables.card_flags.bytes.size())
        throw std::runtime_error("Card outside 0x4c20d0 at 0x44d991");
    std::copy_n(world.tables.card_flags.bytes.begin() + 12 * card, 12, row.bytes.begin());
    return row;
}

std::uint16_t& hand_slot(MissionStart& s, std::int32_t team, std::int32_t slot) {
    const auto k = std::size_t(team * 8 + slot);
    if (team < 0 || k >= s.field_75ba20.size()) throw std::runtime_error("Hand outside 0x75ba20 at 0x44d983");
    return s.field_75ba20[k];
}

// 0x44d680(flags) (624 FPO bytes): a building node of another team for a
// card: by the HQ chain (flags & 0x100), the weakest (& 0x80), the
// smallest (& 0x200) or the largest (& 0x400) +0x20.
std::uint32_t card_target(MissionStart& s, const ObjectWorld& world, std::int32_t flags) {
    std::uint32_t hq = 0, weak = 0, smallest = 0, largest = 0;
    std::int32_t weak_value = 0x7fff0000, small_value = 0x7fff0000, large_value = 0;
    std::int32_t chain = -1, kind = -1;
    for (std::int32_t t = 1; t <= std::int16_t(s.field_834f88); ++t) {
        if (std::int32_t(s.field_5bcd74) == t) continue;
        if (std::size_t(t) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x44d6ee");
        for (auto address = s.rows_5bbd40[std::size_t(t)].u32(0xc); address;) {
            const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x44d707");
            bool ok = true;
            if (flags & 0x100) {
                ok = false;
                const auto& b = record_at(world.buildings, 0x805df0u, 0xe0u, node.u32(0xc), "Building outside 0x805df0 at 0x44d71c");
                if (!hq) {
                    const auto type = b.i32(4);
                    if (type == 5 || type == 9 || type == 13) {
                        chain = kind = type;
                        hq = address;
                    }
                } else {
                    kind = b.i32(4);
                    const auto& held = record_at(world.buildings, 0x805df0u, 0xe0u,
                                                 pool_node(s, hq, "Pool link outside 0x5bdbf0 at 0x44d740").u32(0xc),
                                                 "Building outside 0x805df0 at 0x44d747");
                    chain = held.i32(4);
                    if ((kind == 9 && chain == 5) || (kind == 13 && chain == 9)) {
                        ok = true;
                        hq = address;
                    }
                }
                if (chain == kind) ok = true;
            }
            if (ok) {
                if ((flags & 0x80) && node.i32(0x14)) {
                    const auto ratio = fixed_divide(node.i32(0x20), node.i32(0x14), "Divide error at 0x44d7bc");
                    const auto margin = node.i32(0x20) - node.i32(0x14);
                    if (ratio < 0x8000 && (!weak || weak_value > margin)) {
                        weak = address;
                        weak_value = margin;
                    }
                }
                if ((flags & 0x200) && small_value > node.i32(0x20)) {
                    small_value = node.i32(0x20);
                    smallest = address;
                }
                if ((flags & 0x400) && large_value < node.i32(0x20)) {
                    large_value = node.i32(0x20);
                    largest = address;
                }
            }
            address = node.u32(0x4);
        }
    }
    if (flags & 0x200) return smallest;
    if (flags & 0x400) return largest;
    if (flags & 0x80) return weak;
    return (flags & 0x100) ? hq : 0;
}

// 0x44d510(team, &value, mode) (304 FPO bytes): the card of the team's hand
// with the smallest flag byte (+4 for mode 0, signed +6 or +7 for modes 1
// and 2) above half the value, else the largest; the value is then scaled
// by the last card's byte / 100.
std::int16_t card_for_value(MissionStart& s, const ObjectWorld& world, std::int16_t team, std::int16_t& value, std::int16_t mode) {
    std::int16_t chosen = -1, largest_card = -1, largest = 0, lowest = 0x752f;
    std::optional<std::int16_t> byte;
    for (std::int32_t k = 0; k < 5; ++k) {
        const auto card = std::int16_t(hand_slot(s, team, k));
        if (card == -1) continue;
        const auto& row = card_row(world, card);
        if (mode == 0) byte = std::int16_t(row.bytes[4]);
        else if (mode == 1) byte = std::int16_t(std::int8_t(row.bytes[6]));
        else if (mode == 2) byte = std::int16_t(std::int8_t(row.bytes[7]));
        if (!byte) throw std::runtime_error("Unported uninitialized card value at 0x44d530");
        if (*byte > largest) {
            largest = *byte;
            largest_card = card;
        }
        if (*byte < lowest && std::int16_t(std::int32_t(value) / 2) < *byte) {
            chosen = card;
            lowest = *byte;
        }
    }
    if (chosen == -1) {
        chosen = largest_card;
        if (chosen == -1) return -1;
    }
    if (!byte) throw std::runtime_error("Unported uninitialized card value at 0x44d5f5");
    const auto scale = fixed_divide(*byte, 0x640000, "Divide error at 0x44d60d");
    value = std::int16_t(std::int32_t(std::uint32_t((std::int32_t(value) << 16) >> 8) * std::uint32_t(scale >> 8)) >> 16);
    return chosen;
}

// 0x44d440(team, value) (208 FPO bytes): a card for a node's value when
// (value & ~0xff) x 100 >> 16 reaches 100, trying modes 0..2 in a random
// order (three draws of the main cursor % 3).
std::int16_t card_for_node(StepContext& context, std::int16_t team, std::int32_t value) {
    auto& s = context.s;
    auto scaled = std::int32_t(std::uint32_t(value & ~0xff) * 100u) >> 16;
    if (scaled < 100) return -1;
    auto amount = std::int16_t(scaled);
    std::array<std::int16_t, 3> order{-1, -1, -1};
    for (std::int16_t k = 0; k < 3; ++k) {
        auto slot = std::int16_t(context.cursors.main.remainder(3));
        while (order[std::size_t(slot)] != -1) slot = std::int16_t((slot + 1) % 3);
        order[std::size_t(slot)] = k;
    }
    std::int16_t card = -1;
    for (std::size_t k = 0; k < 3; ++k) {
        card = card_for_value(s, context.world, team, amount, order[k]);
        if (card != -1) break;
    }
    s.field_8750c0[0] = std::uint16_t(card);
    return card;
}

// 0x44d960(node) (272 FPO bytes): a targeted building card (flags 2 and 8)
// of the hand whose 0x44d680 target is live; between two such cards the one
// with the larger flag byte +6 - +7 wins. One main-cursor draw (& 0xf) is
// taken and unused.
std::int16_t targeted_card(StepContext& context) {
    auto& s = context.s;
    auto& world = context.world;
    (void)context.cursors.main.mask(0xf);
    std::int16_t pick = -1;
    const auto team = std::int32_t(s.field_5bcd74);
    for (std::int32_t k = 0; k < 5; ++k) {
        const auto card = std::int16_t(hand_slot(s, team, k));
        const auto flags = card_row(world, card).i32(0);
        if (!(flags & 2) || !(flags & 8)) continue;
        const auto previous = pick;
        // 0x44d9b9: the card counts only if a hand slot holds it (it always
        // does; ECX keeps the card id through the search).
        pick = -1;
        for (std::int32_t j = 0; j < 5; ++j)
            if (std::int16_t(hand_slot(s, std::int16_t(team), j)) == card) {
                pick = card;
                break;
            }
        if (pick != -1) {
            const auto node = card_target(s, world, std::int16_t(flags));
            s.field_8753c8 = node;
            if (!node || !pool_node(s, node, "Pool link outside 0x5bdbf0 at 0x44d9f6").i32(0x14)) pick = -1;
        }
        if (pick != -1 && previous != -1) {
            const auto& a = card_row(world, previous);
            const auto& b = card_row(world, pick);
            if (std::int8_t(a.bytes[6]) - std::int8_t(a.bytes[7]) > std::int8_t(b.bytes[6]) - std::int8_t(b.bytes[7])) pick = previous;
        }
    }
    return pick;
}

// 0x44d2b0, card 11's handler (80 FPO bytes): clears +8 of the 50 rows at
// 0x875170; its walk of the unit list does nothing. Returns -1.
std::int16_t clear_rows_card(MissionStart& s) {
    for (auto& row : s.rows_875170) row.set32(8, 0);
    return -1;
}

// 0x44d300, card 23's handler (288 FPO bytes): outside a single-player
// campaign, for a team with 0x716640 and 0x716660 set, enough cash for its
// headquarters (types 5, 9, 13: (16 + 4n) x 125) and the strongest other
// team (0x4677a0) at least 10 times its own strength: card 23.
std::int16_t strength_card(MissionStart& s, const ObjectWorld& world, const SetupOptions& options) {
    const auto team = std::int32_t(s.field_5bcd74);
    if (team < 0 || std::size_t(team) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x44d319");
    const auto t = std::size_t(team);
    auto& rows = s.team_rows;
    if (!options.mode && std::int16_t(rows.field_716640[1]) == -1 && std::int16_t(rows.field_716660[1]) == -1) return -1;
    if (std::int16_t(rows.field_716640[t]) == -1 || std::int16_t(rows.field_716660[t]) == -1) return -1;
    std::int32_t headquarters = 0;
    for (auto address = s.rows_5bbd40[t].u32(0xc); address;) {
        const auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x44d365");
        const auto type = record_at(world.buildings, 0x805df0u, 0xe0u, node.u32(0xc), "Building outside 0x805df0 at 0x44d368").i32(4);
        if (type == 5 || type == 9 || type == 13) ++headquarters;
        address = node.u32(0x4);
    }
    if (headquarters && std::int32_t(rows.field_834a00[t]) < (16 + 4 * headquarters) * 125) return -1;
    std::int32_t strongest = 0; // 0x4677a0(team)
    for (std::int32_t k = 1; k <= std::int16_t(s.field_834f88); ++k) {
        if (std::size_t(k) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x4677c4");
        const auto sum = s.rows_5bbd40[std::size_t(k)].i32(0x14);
        if (strongest < sum && std::int16_t(team) != k) strongest = sum;
    }
    const auto own = s.rows_5bbd40[t].i32(0x14);
    const auto ratio = own ? fixed_divide(strongest, own, "Divide error at 0x44d3e2") : 0xa0000;
    return ratio >= 0xa0000 ? 0x17 : -1;
}

} // namespace

// 0x44da70 (1056 FPO bytes): the computer team's card play, once the turn
// count 0x875160 reaches 0x8753d0. See docs/memory-map.md.
void play_computer_cards(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    const auto team = std::int32_t(s.field_5bcd74);
    if (team < 0 || team >= 8) throw std::runtime_error("Team outside 0x92ab00 at 0x44da88");
    if (std::int32_t(s.reset.counters_40f5f6[4].at(std::size_t(team))) > 0) return; // 0x92ab00
    list_team_nodes(s, 3, 1); // 0x44da99
    std::int16_t chosen_state = 0; // 0x16(%esp)
    bool found = false;
    s.field_8750c0[0] = 0xffff;
    std::uint32_t best = 0;
    s.field_8750e0 = 1;
    if (s.list_4c2350[0]) {
        for (std::size_t p = 0; s.list_4c2350[p]; ++p) {
            s.field_8753c8 = best; // 0x44dad7, every iteration
            if (found) break;
            const auto address = s.list_4c2350[p];
            auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x44dae7");
            const auto worth = node.i32(0x28) ? fixed_divide(node.i32(0x1c), node.i32(0x28), "Divide error at 0x44db0c") : node.i32(0x1c);
            std::int16_t card = -1;
            for (std::int32_t k = 0; k < 5; ++k) {
                // The handler table 0x4b9080: card 11 (0x44d2b0) and card 23
                // (0x44d300); entries 53.. are text, not code.
                const auto held = std::int16_t(hand_slot(s, team, k));
                if (held == 11) card = clear_rows_card(s);
                else if (held == 23) card = strength_card(s, world, options);
                else if (held >= 53) throw std::runtime_error("Card handler outside 0x4b9080 at 0x44db3f");
            }
            if (card == -1) {
                card = targeted_card(context); // 0x44db59
                best = s.field_8753c8;
            } else {
                best = address;
            }
            if (card != -1) {
                found = true;
                s.field_8750c0[0] = std::uint16_t(card);
            }
            const auto state = node.bytes[0x38];
            if (!(std::int32_t(chosen_state) >= state && node.bytes[0x36] != 1) && !found) {
                bool better = true;
                if (node.bytes[0x36] == 1) {
                    if (best && pool_node(s, best, "Pool link outside 0x5bdbf0 at 0x44dbbd").i16(0x12) > node.i16(0x12)) better = false;
                } else if (state == 4 && chosen_state == 4) {
                    const auto& held_best = pool_node(s, pool_node(s, best, "Pool link outside 0x5bdbf0 at 0x44dbd6").u32(0x3c), "Pool link outside 0x5bdbf0 at 0x44dbd6");
                    const auto& held_node = pool_node(s, node.u32(0x3c), "Pool link outside 0x5bdbf0 at 0x44dbd9");
                    if (held_best.i16(0x12) > held_node.i16(0x12)) better = false;
                }
                if (better) {
                    s.field_8753c8 = best;
                    if (worth) {
                        card = card_for_node(context, std::int16_t(team), worth); // 0x44dbfe
                        best = s.field_8753c8;
                        if (node.bytes[0x36] == 1 && card != -1 && !(card_row(world, card).i32(0) & 8)) card = -1;
                        if (card != -1) {
                            best = address;
                            chosen_state = std::int16_t(node.bytes[0x38]);
                        }
                    }
                }
                if (card != -1 && !(card_row(world, card).i32(0) & 8) && node.bytes[0x36] == 0) {
                    const auto& u = record_at(world.units, 0x67fe10u, 0x6d0u, node.u32(0xc), "Unit outside 0x67fe10 at 0x44dc6d");
                    if (u.u32(0x688) & 0x40000) card = -1;
                }
                if (!options.mode && std::int16_t(s.team_rows.field_716640[1]) == -1 && std::int16_t(s.team_rows.field_716660[1]) == -1) {
                    if (card != -1 && (card_row(world, card).i32(0) & 8) && best) {
                        const auto aim = pool_node(s, best, "Pool link outside 0x5bdbf0 at 0x44dcb7").u32(0x8);
                        if (aim) {
                            const auto& a = pool_node(s, aim, "Pool link outside 0x5bdbf0 at 0x44dcbe");
                            if (a.bytes[0x36] == 0) {
                                const auto& u = record_at(world.units, 0x67fe10u, 0x6d0u, a.u32(0xc), "Unit outside 0x67fe10 at 0x44dcc5");
                                if (u.i16(0) <= std::int16_t(s.field_803c40)) card = -1;
                            }
                        }
                    }
                }
                if (card != -1) found = true;
                else s.field_8750c0[0] = 0xffff;
            }
        }
    }
    // 0x44dd04: play the chosen cards.
    std::int32_t slot = -1;
    s.field_8753c8 = best;
    for (std::int16_t i = 0; i < std::int16_t(s.field_8750e0); i = std::int16_t(i + 1)) {
        if (std::size_t(i) >= s.field_8750c0.size()) throw std::runtime_error("Card list outside 0x8750c0 at 0x44dd2c");
        const auto card = std::int16_t(s.field_8750c0[std::size_t(i)]);
        if (card == -1 || !best) continue;
        for (std::int32_t k = 0; k < 5; ++k)
            if (std::int16_t(hand_slot(s, team, k)) == card) {
                slot = k;
                break;
            }
        const auto flags = card_row(world, card).i32(0);
        std::uint32_t target = best;
        if (flags & 8) target = pool_node(s, best, "Pool link outside 0x5bdbf0 at 0x44dd94").u32(0x8);
        std::int32_t unit = -1, building = -1;
        if (target) {
            const auto& t = pool_node(s, target, "Pool link outside 0x5bdbf0 at 0x44dd9b");
            if (t.bytes[0x36] == 0) unit = t.i16(0x10);
            else building = t.i16(0x10);
        }
        if (flags & 2) target = std::int16_t(s.field_8750d0.at(std::size_t(team))) ? 0 : best;
        s.field_8753c8 = best;
        if (target) {
            if (building == -1) building = unit;
            auto& o = step.command_773410;
            o.bytes.fill(0); // rep stosl x9, stosw
            step.field_9e2d80 = 0x26;
            o.set16(0, std::uint16_t(std::uint16_t(card + 0x384) | std::uint16_t(slot << 12)));
            o.set16(2, std::uint16_t(std::uint16_t(team << 12) | std::uint16_t(building & 0xfff)));
            push_command(s.commands, o, 0xb, "Command ring entry outside 0x671a20 at 0x444c33"); // 0x44de20
            s.field_875160.at(std::size_t(team)) = 0xfff6;
            best = s.field_8753c8;
        }
        if (flags & 0x20) {
            s.field_8753c8 = best;
            assign_attackers(context, best, 2); // 0x46b610
            best = s.field_8753c8;
        }
    }
}

namespace {
// 0x46bec0(team) (1088 FPO bytes) advances a computer team's turn.
void computer_team_turn(StepContext& context, std::int16_t team) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (team < 0 || std::size_t(team) >= s.field_8750d0.size()) throw std::runtime_error("Team outside 0x8750d0 at 0x46beca");
    const auto t = std::size_t(team);
    if (s.field_8750d0[t]) s.field_8750d0[t] = std::uint16_t(s.field_8750d0[t] - 1);
    if (s.field_666610[t]) s.field_666610[t] = std::uint16_t(s.field_666610[t] - 1);
    if (s.field_5bb500[t] > 0) --s.field_5bb500[t];
    s.field_665660[t] = s.field_665660[t] + 1;
    const auto current = std::int32_t(s.field_5bcd74);
    if (current < 0 || std::size_t(current) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x46bf1c");
    const auto first = s.rows_5bbd40[std::size_t(current)].u32(0x10);
    // 0x46bf2a: units in state 0 or 1 (+0x38) with a nonzero +0x18.
    for (auto address = first; address;) {
        auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46bf2a");
        const auto state = node.bytes[0x38];
        if ((state == 0 || state == 1) && node.u32(0x18)) {
            auto quotient = node.i32(0x18);
            if (node.u32(0x24)) quotient = fixed_divide(node.i32(0x18), node.i32(0x24), "Divide error at 0x46bf64");
            const auto& record = record_at(world.units, 0x67fe10u, 0x6d0u, node.u32(0xc), "Unit outside 0x67fe10 at 0x46bf72");
            const auto value = std::int32_t((std::uint32_t(quotient) & 0xffffff00u) * 40u) >> 16;
            remember_threat(s, std::int16_t(record.i32(0x18) >> 16), std::int16_t(record.i32(0x1c) >> 16), std::uint32_t(value));
            // 0x46bf9b: a computer team's unit (team above 0x803c40) not in state 6 stops.
            if (node.bytes[0x38] != 6 &&
                unit_row(world, node.i16(0x10), "Unit outside 0x67fe10 at 0x46bfc2").i16(0) > std::int16_t(s.field_803c40)) {
                node.bytes[0x38] = 2;
                node.set32(0x3c, 0);
                node.set32(0x5c, 0);
                vehicle_orders(context, node.i16(0x10), 7, -1, -1, -1, -1); // 0x46c008, table 0x46c2c0[2]
            }
        }
        address = node.u32(0x4);
    }
    // 0x46c031: units not in state 2 or 5 whose +0x62 is 0 count +0x37 up;
    // the second count calls 0x46c300.
    for (auto address = first; address;) {
        auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46c033");
        const auto state = node.bytes[0x38];
        if (state != 2 && state != 5) {
            const auto index = node.i16(0x10);
            if (index < 0 || std::size_t(index) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x46c057");
            if (!world.units[std::size_t(index)].i16(0x62)) {
                node.bytes[0x37] = std::uint8_t(node.bytes[0x37] + 1);
                if (node.bytes[0x37] > 1) {
                    node.bytes[0x37] = 0;
                    if (state == 3) {
                        // 0x46c076 compares the zero-extended byte +0x4c with -1,
                        // so state 3 always takes this call.
                        order_node(context, node, node.bytes[0x4c], node.u32(0x50), node.i16(0x5a), node.i16(0x58),
                                   node.i16(0x54), node.i16(0x56));
                        node.bytes[0x4c] = 0xff;
                    } else {
                        order_node(context, node, 2, 0, -1, -1, -1, -1);
                    }
                }
            }
        }
        address = node.u32(0x4);
    }
    // 0x46c0c5: the jump table at 0x46c2d8 on 0x665660 & 7.
    switch (s.field_665660[t] & 7) {
    case 0:
        list_team_nodes(s, 3, 0); // 0x46c0e8
        for (std::size_t p = 0; s.list_4c2350[p]; ++p) assign_attackers(context, s.list_4c2350[p], 0); // 0x46c105
        break;
    case 1: {
        if (std::size_t(current) >= s.field_4b8b28.size()) throw std::runtime_error("Team outside 0x4b8b28 at 0x46c124");
        auto& count = s.field_4b8b28[std::size_t(current)];
        count = count + 1;
        const auto limit = (15 - std::int32_t(std::int16_t(s.profile.difficulty_507484))) * 2 / 20;
        if (limit <= std::int32_t(count)) {
            count = 0;
            weigh_options(context); // 0x46c158
            pick_building(context); // 0x46c15d
        }
        collect_power_ups(context); // 0x46c162
        break;
    }
    case 2:
        build_units(context); // 0x46c16c
        break;
    case 3:
        guard_buildings(context); // 0x46c176
        break;
    case 4:
        answer_threats(context); // 0x46c180
        break;
    case 5:
        if (s.field_5bb500[t] > 0) break;
        pick_target(context); // 0x46c19b
        break;
    case 6:
        retry_stalled(context);     // 0x46c1a8
        collect_power_ups(context); // 0x46c1ad
        break;
    default: {
        age_threats(s, world); // 0x46c1b7
        // 0x46c1bc: units with a target in +0xa0 attack it (0x423f70), then 0x469020.
        for (auto address = s.rows_5bbd40[std::size_t(current)].u32(0x10); address;) {
            auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46c1ce");
            const auto target = unit_row(world, node.i16(0x10), "Unit outside 0x67fe10 at 0x46c1e3").i16(0xa0);
            if (target != -1) {
                queue_order(context, node.i16(0x10), 2, -1, target, -1, -1);
                assign_attackers(context, address, 0); // 0x46c205
            }
            address = node.u32(0x4);
        }
        // 0x46c214: buildings (row +0xc) whose +0x54 crossed three quarters of
        // +0x58 << 16 report it through 0x444c00(8, 0x773410).
        for (auto address = s.rows_5bbd40[std::size_t(current)].u32(0xc); address;) {
            auto& node = pool_node(s, address, "Pool link outside 0x5bdbf0 at 0x46c226");
            const auto& building = record_at(world.buildings, 0x805df0u, 0xe0u, node.u32(0xc), "Building outside 0x805df0 at 0x46c229");
            const auto full = std::int32_t(std::uint32_t(building.u32(0x58)) << 16);
            const auto now = building.i32(0x54);
            std::int32_t flag = -1;
            if (full > now) {
                if (full - full / 4 > now && !building.i32(0x5c)) flag = 1;
            } else if (building.i32(0x5c) == 1) {
                flag = 0;
            }
            if (flag != -1) {
                // 0x444c00(8, 0x773410) pushes the buffer as it stands: only
                // its first two words are set here.
                step.command_773410.set16(2, std::uint16_t(flag));
                step.command_773410.set16(0, node.u16(0x10));
                push_command(s.commands, step.command_773410, 8, "Command ring entry outside 0x671a20 at 0x444c33");
            }
            address = node.u32(0x4);
        }
        break;
    }
    }
    // 0x46c294
    s.field_875160[t] = std::uint16_t(s.field_875160[t] + 1);
    if (std::int16_t(s.field_8753d0[t]) > std::int16_t(s.field_875160[t])) return;
    play_computer_cards(context); // 0x46c2b0
}

// 0x447e50..0x447fba: a computer team's turn. Returns true where radar
// mode 2 (0x83e4d0) leaves 0x447d80 before the turn advance.
bool computer_turn(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& rows = s.team_rows;
    s.field_87aa32 = std::uint16_t(s.field_834f88 - s.field_803c40);
    for (auto& row : s.rows_5bbd40) row.set32(0x14, 0); // 0x5bbd54, ESI = 0 from 0x447e17
    // 0x447e77: every unit 0..0x6e5b38 of a team 1..0x834f88 adds its
    // 0x468300 value to that team's 0x5bbd54.
    const auto last = std::int16_t(s.field_6e5b38);
    const auto teams = std::int16_t(s.field_834f88);
    for (std::int16_t i = 0; i <= last; i = std::int16_t(i + 1)) {
        if (std::size_t(i) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x447e98");
        const auto owner = world.units[std::size_t(i)].i16(0);
        if (owner < 1 || owner > teams) continue;
        if (std::size_t(owner) >= s.rows_5bbd40.size()) throw std::runtime_error("Team outside 0x5bbd40 at 0x447ec7");
        auto& row = s.rows_5bbd40[std::size_t(owner)];
        row.set32(0x14, row.u32(0x14) + std::uint32_t(combat_value(s, world, i)));
    }
    const auto team = std::int32_t(s.field_5bcd74);
    if (team < 0 || std::size_t(team) >= rows.field_7ffe60.size()) throw std::runtime_error("Team outside 0x7ffe60 at 0x447ee2");
    const auto t = std::size_t(team);
    // 0x447ee2: a running 0x7ffe60 countdown that reaches 0 copies 0x8350d0 to 0x6df3c0.
    if (std::int32_t(rows.field_7ffe60[t]) > 0) {
        rows.field_7ffe60[t] = std::uint32_t(std::int32_t(rows.field_7ffe60[t]) - 1);
        if (!rows.field_7ffe60[t]) rows.field_6df3c0[t] = rows.field_8350d0[t];
    }
    const auto reset = [&] {
        rows.field_70d840[t] = 0;
        rows.field_70d860[t] = rows.field_716640[t];
        s.field_70db40[t] = rows.field_716660[t];
    };
    if (std::int16_t(s.field_803c40) <= 1 && !options.mode) {
        // 0x447f1a: single player.
        if (std::int16_t(rows.field_70d860[t]) == -1) reset();
    } else {
        if (world.mode_83e4d0 == 2) return true;
        if (std::int16_t(rows.field_66ccf2) < teams && std::int16_t(rows.field_716d70[t]) == -1) {
            establish_computer_base(context);
            reset();
        }
    }
    if (world.mode_83e4d0 == 2) return true;
    computer_team_turn(context, std::int16_t(team)); // 0x447fb5
    return false;
}

} // namespace

// 0x418b86..0x4190bb, skipped while 0x7ffe50 is set.
// 0x447d80 UpDateComputerPlayers (608 FPO bytes, no arguments).
void update_computer_players(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (!s.field_87aa30) return;
    if (s.field_803c40 == s.field_834f88) return;
    // 0x447da5: on every eighth frame each computer team whose 0x5bbd5c
    // (row +0x1c) is above -1 runs 0x448390(team, value).
    for (std::int32_t team = std::int32_t(std::int16_t(s.field_803c40)) + 1;
         team <= std::int32_t(std::int16_t(s.field_834f88)); ++team) {
        if (team < 0 || std::size_t(team) >= s.rows_5bbd40.size())
            throw std::runtime_error("Computer team outside 0x5bbd40 at 0x447dc5");
        const auto value = s.rows_5bbd40[std::size_t(team)].i32(0x1c);
        if (value > -1 && !(world.field_6df3b0 & 7))
            place_building(context, std::int16_t(team), std::int16_t(value)); // 0x447dd3
    }
    // 0x447df0: one team per call, in turn, acts on every fourth call.
    const auto team = std::int32_t(std::int16_t(s.field_879cb0));
    s.field_5bcd74 = std::uint32_t(team);
    if (team < 0 || std::size_t(team) >= s.field_8781e0.size())
        throw std::runtime_error("Computer team outside 0x8781e0 at 0x447dfd");
    auto& calls = s.field_8781e0[std::size_t(team)];
    const auto before = std::int32_t(calls);
    calls = std::uint32_t(before + 1);
    if (before < 3) return;
    calls = 0;
    rate_team(s, world, std::int16_t(team)); // 0x468740
    // 0x447e26: only computer teams (0x803c40 < team <= 0x834f88) go on.
    const auto current = std::int32_t(s.field_5bcd74);
    if (std::int32_t(std::int16_t(s.field_834f88)) >= current && std::int32_t(std::int16_t(s.field_803c40)) < current) {
        if (computer_turn(context)) return;
    }
    // 0x447fbd: the next team takes the turn, wrapping from 7 to 1.
    s.field_879cb0 = std::uint16_t(s.field_879cb0 + 1);
    if (std::int16_t(s.field_879cb0) >= 7) s.field_879cb0 = 1;
}

// The startup and game-loop callers both restore the two table cursors.
void run_computer_players(StepContext& c) {
    c.step.field_9d5ae8 = c.cursors.main.state();
    c.step.field_90a2bc = c.cursors.effects.state();
    update_computer_players(c);
    c.cursors.main.set_state(c.step.field_9d5ae8);
    c.cursors.effects.set_state(c.step.field_90a2bc);
}

namespace {
// 0x41a7d0..0x41a9a3, with 0x803c40 >= 1 and 0x4aee00 = 1: the power-up
// countdown 0x4af8f8 drops a 0x4af878[rand & 0x3f] unit for team 0x2707 on
// a random open cell away from other type 0x1b objects.
void power_up_drop(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& timer = s.reset.field_4af8f8;
    if (world.mode_83e4d0 == 2 && std::int32_t(timer) > 0x32) timer = 0x32;
    timer = std::uint32_t(std::int32_t(timer) - std::int32_t(std::int16_t(s.field_6df0f8)));
    if (std::int32_t(timer) > 0) return;
    timer = 0xfa;
    timer = (world.random.draw() & 0x1f) + 0xfa;
    auto x = std::int32_t(world.random.draw()) % 0x1d * 4 + 4;
    auto y = std::int32_t(world.random.draw()) % 0x1d * 4 + 4;
    if (x < 4) x = 4;
    if (y < 4) y = 4;
    const auto cell = std::size_t(x * 128 + y);
    const auto ground = s.grid_8352f0.at(cell);
    if (!ground || ground > 2 || world.mission.grids.coordinate_types.at(cell)) x = 0; // 0x8352f0, 0x6d3920
    if (!x) return;
    const auto count = std::int32_t(s.reset.field_4af8fc);
    if (count < 6) {
        for (std::int32_t k = 0; k <= std::int16_t(s.field_804310); ++k) {
            if (std::size_t(k) >= world.slots.size()) throw std::runtime_error("Object slot outside 0x71b600 at 0x41a8ab");
            const auto& o = world.slots[std::size_t(k)];
            if (!o.i32(0) || o.i32(4) != 0x1b) continue;
            auto dx = (o.i32(0x10) >> 21) - x;
            auto dy = (o.i32(0x14) >> 21) - y;
            if (dx < 0) dx = -dx;
            if (dy < 0) dy = -dy;
            if (dx <= 10 && dy <= 10) {
                x = 0;
                break;
            }
        }
    }
    if (!x || count >= 5) return;
    x = x * 32 + 12;
    const auto pick = std::int32_t(world.random.draw() & 0x3f);
    y = y * 32 + 12;
    auto type = std::int32_t(world.tables.power_up_types.i16(std::size_t(2 * pick)));
    if (world.mode_83e4d0 == 2) {
        if (type == 0xe || type == 2) type = type == 2 ? 0x15 : 0x16;
        if (type == 0xc) type = 0x16;
    }
    if (!s.profile.tech_level && (type == 0 || type == 6 || type == 7 || type == 8 || type == 0x10)) type = 0x15;
    if (world.mission.terrain == 3) type = 0x14;
    create_unit_in_step(context, std::uint16_t(type), 0x2707, std::int16_t(x), std::int16_t(y), 0); // 0x424c20
    s.reset.field_4af8fc = std::uint32_t(std::int32_t(s.reset.field_4af8fc) + 1);
}

bool prepare_player(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    const auto player = std::int32_t(std::int16_t(s.field_668ccc));
    const auto p = std::size_t(player);
    auto& c = s.commands;
    auto& shown = s.reset.counters_40f5f6[7]; // 0x9d49d0
    auto& input = s.input;
    bool reset_pick = true; // 0x41903f
    if (!s.field_9e2d84 && !s.reset.counters_40f5f6[8].at(p)) {
        record(loop, "UpDateLocalPlayer().");
        step.field_8564e0 = 0;
        if (s.field_7fbe44 == 0xffffffff) {
            reset_pick = false;
            if (!loop.pause) {
                if (std::int16_t(s.field_803c40) > 1 || options.mode == 1)
                    queue.remap(std::int16_t(player + 8 * std::int16_t(s.team_rows.field_6df140.at(p)))); // 0x4930d0
                return true;
            }
        } else if (input.left) {
            reset_pick = false; // 0x418c4c: still dragging
        } else {
            const auto mx = std::int32_t(std::int16_t(input.x)), my = std::int32_t(std::int16_t(input.y));
            step.ebp_14 = mx;
            step.ebp_10 = my;
            const auto pick = std::size_t(s.field_7fbe44 + std::uint32_t(step.field_9e2574) * 8);
            const auto v = std::int16_t(s.field_75ba20.at(pick));
            std::int32_t target = -1;
            const auto camx = std::int32_t(std::int16_t(s.field_7168ce)), camy = std::int32_t(std::int16_t(s.field_71693e));
            if (v == 0x1b || v == 0x31) {
                target = 1;
            } else if (v == 0x10 || v == 0x28 || v == 0x29 || v == 0x2f || v == 0x30) {
                const auto count = std::int32_t(std::int16_t(s.field_83a402));
                for (std::int32_t i = 0; i <= count; ++i) {
                    if (std::size_t(i) >= world.buildings.size()) throw std::runtime_error("Building row outside the table at 0x418d64");
                    const auto& b = world.buildings[std::size_t(i)];
                    if (!b.i32(0) || !b.i32(8) || !b.i32(4)) continue;
                    if (((b.i32(0x18) - camx) << 5) > mx || ((b.i32(0x1c) - camy) << 5) > my) continue;
                    if (((b.i32(0x20) - camx + b.i32(0x18)) << 5) < mx) continue;
                    if (((b.i32(0x24) - camy + b.i32(0x1c)) << 5) < my) continue;
                    target = i;
                }
            } else {
                const auto count = std::int32_t(std::int16_t(s.field_6e5b38));
                std::int32_t best = 0;
                for (std::int32_t i = 0; i <= count; ++i) {
                    if (std::size_t(i) >= world.units.size()) throw std::runtime_error("Unit row outside the table at 0x418ce8");
                    const auto& u = world.units[std::size_t(i)];
                    if (!u.u16(0) || !u.u16(0xc) || !u.u16(0x65c)) continue;
                    const auto ux = std::int32_t(u.i16(0x65e)), uy = std::int32_t(u.i16(0x660));
                    if (ux > mx || uy > my || ux + u.i16(0x662) < mx) continue;
                    const auto bottom = uy + u.i16(0x664);
                    if (bottom < my || best > bottom) continue;
                    best = bottom;
                    target = i;
                }
            }
            if (mx >= 0x1cc && my >= 0x12 && mx < 0x26c && my < 0x34) target = -1; // 0x418de0
            if (target != -1) {
                if (v == 0x1b || v == 0x31) {
                    const std::int32_t size = v == 0x31 ? 0x20 : 0x10;
                    const auto x0 = camx - size / 2 + (mx >> 5), y0 = camy - size / 2 + (my >> 5);
                    auto& grids = world.mission.grids;
                    for (std::int32_t r = 0; r < size; ++r)
                        for (std::int32_t k = 0; k < size; ++k) {
                            const auto x = x0 + r, y = y0 + k;
                            if (x <= 0 || y <= 0 || x >= 0x80 || y >= 0x80) continue;
                            const auto cell = std::size_t(x * 128 + y);
                            auto* light = &grids.grid_672d80[2 * cell];
                            if (std::uint16_t(light[0] | light[1] << 8) <= 0xfe) {
                                grids.grid_66da10[cell] = 3;
                                light[0] = 0xfe;
                                light[1] = 0;
                            }
                            const auto f = world.mission.inverse[cell]; // 0x77b770
                            const auto index = std::int32_t(f & 0xfff) * 128 + std::int16_t(f >> 16);
                            if (index < 0 || std::size_t(index) >= s.grid_85a760.size())
                                throw std::runtime_error("Forward cell outside 0x85a760 at 0x418f08");
                            s.grid_85a760[std::size_t(index)] = s.grid_6e0e80[std::size_t(index)];
                        }
                    target = 0;
                }
                // 0x418f58: the placement command.
                auto& order = step.command_773410;
                order.bytes.fill(0); // rep stosl x9, stosw
                step.field_9e2d80 = 0x26;
                order.set16(0, std::uint16_t((s.field_7fbe44 << 12) | std::uint16_t(v + 0x384)));
                order.set16(2, std::uint16_t((std::uint32_t(target) & 0xfff) | (std::uint32_t(step.field_9e2574) << 12)));
                const auto head = std::int32_t(std::int16_t(c.field_66ccf0));
                if (((head + 2) & 0x3f) != std::int32_t(std::int16_t(c.field_834f94))) {
                    const auto base = unsigned(head) * 42;
                    if (head < 0 || base + 2 + 0x26 > c.field_671a20.bytes.size())
                        throw std::runtime_error("Command ring entry outside 0x671a20 at 0x418fd3");
                    c.field_671a20.bytes[base] = 0xb;
                    for (unsigned i = 0; i < 0x26; ++i) c.field_671a20.bytes[base + 2 + i] = order.bytes[i];
                    c.field_66ccf0 = std::uint16_t((c.field_66ccf0 + 1) & 0x3f);
                    c.field_668910 = 0xb;
                    ++c.field_4af798;
                    ++c.field_4af79c;
                }
                if (step.field_9e2574 != player && shown.at(p)) shown.at(p) = 0;
            }
        }
    }
    if (reset_pick) s.field_7fbe44 = 0xffffffff;
    return false;
}

void computer_pass(StepContext& context) {
    record(context.loop, "UpDateComputerPlayers()."); // 0x419049
    if (context.s.field_4aee00 == 1) run_computer_players(context);
}
// 0x41fb20 DrawMessage: types the message 0x6df1b0 out at speed
// 0x6df0f8 (1 counts as 2) and fades it with 0x4b5b40.
void draw_message(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto speed = std::int16_t(s.field_6df0f8);
    if (speed == 1) speed = 2;
    auto& fade = s.field_4b5b40;
    if (std::int32_t(fade) < 0) fade = 0;
    if (std::int32_t(fade) > 15) fade = 15;
    if (!s.field_773408) return;
    const auto length = std::int32_t(crt_strlen(s.field_6df1b0.bytes));
    if (length > 0x1ff || length < 2) {
        s.field_773408 = 0;
        return;
    }
    auto& line = step.message_4ddb68.bytes;
    const CrtArg args[]{CrtArg(std::span<const std::uint8_t>(s.field_6df1b0.bytes))};
    crt_sprintf(line, "%s  ", args); // 0x4b8114
    const auto typed = std::int16_t(s.field_79fde4);
    if (length > typed && typed < 0x270f && typed < 0x1fe) {
        s.field_79fde4 = std::uint16_t(typed + speed);
        if (typed < 0) throw std::runtime_error("Typed count before 0x4ddb68 at 0x41fbee");
        line[std::size_t(typed)] = '-';
        line[std::size_t(typed) + 1] = 0;
        step.field_4b5b44 = 1 - step.field_4b5b44;
    }
    // 0x41fc12 calls 0x494990, which returns at once.
    queue.text(step.fonts, line, step.bank_6683e0, std::int16_t(std::uint16_t(fade << 10) + 4), 0x196);
    world.mark_rectangle(std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e + 12), 10, 1); // 0x41e900
    fade -= std::uint32_t(std::int32_t(std::int16_t(s.field_6df0f8)));
    if (std::int32_t(fade) < 0) fade = 0;
    auto timer = std::int16_t(s.field_805a54);
    if (timer < 0 || std::int16_t(s.field_79fde4) < length) return;
    timer = std::int16_t(timer - speed);
    s.field_805a54 = std::uint16_t(timer);
    if (timer > 0) return;
    s.field_773408 = 0;
    s.field_79fde4 = 0;
}
// 0x41fd80 DrawMajorMessage: the boxed line 0x66d1a0 of 0x8350e0
// characters. 0x834f80 counts up and 0x859526 down by 0x6df0f8.
void draw_major_message(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (!s.field_83a3f0) return;
    auto& m = step.message;
    const auto n = std::int32_t(std::int16_t(m.length_8350e0));
    const auto width = 0x10 + n * 8;
    const auto top = std::int32_t(std::int16_t(screen.field_85e768)) + (std::int32_t(std::int16_t(screen.field_7166a4)) << 5);
    queue.bottom(std::int16_t(top - 0xf + 0xe)); // 0x493090
    const auto left = ((std::int32_t(std::int16_t(screen.field_80315c)) << 5) - width) / 2 + std::int16_t(screen.field_85e76a);
    world.mark_rectangle(std::int16_t((left >> 5) + s.field_7168ce),
                         std::int16_t(screen.field_7166a4 + s.field_71693e - 1), std::int16_t((width >> 5) + 2), 2); // 0x41e900
    auto box = [&](std::int16_t h) {
        queue.box(std::int16_t(left), std::int16_t(top - h), std::int16_t(width), h, -1); // 0x493670
    };
    const auto rising = std::int16_t(m.timer_834f80);
    if (rising <= 12) {
        box(rising);
    } else if (auto falling = std::int16_t(m.duration_859526); falling <= 12) {
        if (falling < 0) falling = 0;
        m.duration_859526 = std::uint16_t(falling);
        box(falling);
    } else {
        queue.box(std::int16_t(left), std::int16_t(top - 0xc), std::int16_t(width), 0xc, -1); // 0x493670
        const auto x = std::int16_t(left + (width - n * 8) / 2);
        const auto y = std::int16_t(top - 0xc + 1);
        std::int32_t shown;
        bool typing = false;
        if (n * 2 + 0xc >= falling) {
            shown = ((falling - 0xc) >> 1) + 1;
        } else {
            shown = ((rising - 0xd) >> 1) + 1;
            if (shown < n && shown >= 0) {
                if (!step.field_4b5b48) play_sample(context, 26); // 0x46f640 with 0x8595f8, 0x71a038, 0x40
                step.field_4b5b48 = 1 - step.field_4b5b48;
            }
        }
        if (shown < n && shown >= 0) typing = true;
        auto& line = m.text_66d1a0.bytes;
        if (typing) {
            const auto i = std::size_t(shown);
            const auto a = line.at(i), b = line.at(i + 1);
            line[i] = '-';
            line[i + 1] = 0;
            queue.text(step.fonts, line, step.bank_6683e0, x, y);
            line[i] = a;
            line[i + 1] = b;
        } else {
            queue.text(step.fonts, line, step.bank_6683e0, x, y);
        }
    }
    // 0x41ffc0
    const auto speed = std::int16_t(s.field_6df0f8);
    m.timer_834f80 = std::uint16_t(m.timer_834f80 + speed);
    m.duration_859526 = std::uint16_t(m.duration_859526 - speed);
    if (std::int16_t(m.duration_859526) < 0) s.field_83a3f0 = 0;
}
// 0x419c7d DrawConsoleMessages: the report lines from 0x9d5a44 up to
// 0x92ab58 & 3; the oldest fades from age 0x1d1 and retires after 0x1e0.
void draw_console_messages(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& a = step.alerts;
    auto& age = step.field_4b5b4c;
    if (a.read_9d5a44 == a.write_92ab58) {
        age = 0;
        return;
    }
    auto row = a.read_9d5a44;
    std::int32_t y = 2;
    if ((a.write_92ab58 & 3) != row) {
        do {
            std::int32_t x = 0x88;
            if (a.read_9d5a44 == row && std::int32_t(age) >= 0x1d1) x = std::int32_t(age << 10) - 0x74378;
            if (row > 3) throw std::runtime_error("Console row outside 0x90a5c0 at 0x419ce6");
            queue.text(step.fonts, std::span<const std::uint8_t>(a.ring_90a5c0.bytes).subspan(256 * row),
                       step.bank_6683e0, std::int16_t(x), std::int16_t(y)); // 0x4945a0
            y += 9;
            if (settings.field_5474a4 == 1) y += 3;
            row = (row + 1) & 3;
        } while (std::uint8_t(a.write_92ab58 & 3) != std::uint8_t(row));
    }
    world.mark_rectangle(std::int16_t(s.field_7168ce + 4), std::int16_t(s.field_71693e), 10, 2); // 0x41e900
    age += s.commands.field_90a26c;
    if (std::int32_t(age) > 0x1e0) {
        age -= 0x1e0;
        a.read_9d5a44 = (a.read_9d5a44 + 1) & 3;
    }
}
// 0x419e73 "Update Credits": clamps the credits, moves the displayed
// amount 0x6ccad8 toward the local team's and draws its digits.
void update_credits(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& credits = s.team_rows.field_834a00;
    for (auto& c : credits) {
        if (std::int32_t(c) > 999999) c = 999999;
        if (std::int32_t(c) < 0) c = 0;
    }
    auto& shown = s.field_6ccad8;
    const auto p = std::size_t(std::int16_t(s.field_668ccc));
    auto tick = [&](std::int32_t difference) {
        // 0x419ef6: SAR 4, AND AL with 0xc0, then a word add of 0x32.
        auto v = std::uint32_t(difference >> 4);
        v = (v & ~0xffu) | (v & 0xc0u);
        step.field_9de400 = std::uint16_t(step.field_9de400 + std::uint16_t(v + 0x32));
        return std::int16_t(step.field_9de400) > 100;
    };
    auto target = std::int32_t(credits.at(p));
    if (std::int32_t(shown) < target && std::int16_t(s.field_803c40) >= 1) {
        shown += std::uint32_t((std::int32_t((std::uint32_t(target) - shown) & 0xfffffc0f) >> 4) + 0x32);
        if (std::int32_t(shown) > target) shown = std::uint32_t(target);
        s.field_803160 = 3;
        if (tick(target - std::int32_t(shown))) {
            step.field_9de400 = 0;
            play_sample(context, 8, 40); // 0x46f640 with 0x8595b0, 0x719ff0, 0x28
        }
    }
    target = std::int32_t(credits.at(p));
    if (std::int32_t(shown) > target && std::int16_t(s.field_803c40) >= 1) {
        shown -= std::uint32_t((std::int32_t((shown - std::uint32_t(target)) & 0xfffffc0f) >> 4) + 0x32);
        if (std::int32_t(shown) < target) shown = std::uint32_t(target);
        s.field_803160 = 3;
        if (tick(std::int32_t(shown) - target)) {
            step.field_9de400 = 0;
            play_sample(context, 8, 40, 11000); // 0x46f720 with 0x8595b0, 0x719ff0, 0x28, 0x2af8, 0
        }
    }
    step.field_4d858c = 0x1e;
    s.field_803160 = 1;
    // 0x419fe9 calls 0x494990, which returns at once.
    std::array<std::uint8_t, 16> digits{};
    const CrtArg args[]{CrtArg(shown)};
    crt_sprintf(digits, "%d", args); // 0x4b7d68
    std::int16_t x = 4;
    for (std::size_t i = 0; digits.at(i); ++i) {
        queue.animation(step.bank_66d904, std::int16_t(std::uint8_t(digits[i] - '0')), x, 0x1a4); // 0x4932f0
        x = std::int16_t(x + 0x10);
    }
    s.field_803160 = std::uint16_t(s.field_803160 - 1);
}
// 0x41a097..0x41a543: the power gauge, the selected unit under the
// pointer, the pointer sprite, 0x9094ac and the per-team timers.
void draw_power(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    const auto p = std::size_t(std::int16_t(s.field_668ccc));
    auto& used = step.field_90a274;
    auto& made = step.field_92ab54;
    auto approach = [](std::int32_t& value, std::int32_t target) {
        if (value < target) ++value;
        if (value > target) --value;
    };
    approach(used, std::int16_t(s.team_rows.field_6683d0.at(p)));
    approach(made, std::int16_t(s.team_rows.field_763380.at(p)));
    if (used == 0 && made > 0) made = -1;
    std::int32_t frame = 0;
    if (made <= used || !(world.field_6df3b0 & 4)) {
        if (used) {
            const auto scaled = std::int32_t(std::uint32_t(made) * 21u);
            if (used == -1 && scaled == INT32_MIN) throw std::runtime_error("Divide overflow at 0x41a151");
            frame = scaled / used;
        }
        if (frame > 0x15) frame = 0x15;
    }
    queue.animation(step.bank_7f7e20, std::int16_t(frame), 0x73,
                    std::int16_t((screen.field_7166a4 << 5) + 3)); // 0x4932f0
    record(loop, "Draw Pointer");
    queue.bottom(std::int16_t(screen.field_85e774)); // 0x493090
    step.field_4d858c = 0xe;
    if (s.field_7fbe44 != 0xffffffff) {
        auto v = std::int32_t(std::int16_t(s.field_75ba20.at(s.field_7fbe44 + std::uint32_t(step.field_9e2574) * 8)));
        if (v >= 0x19) --v;
        queue.animation7(step.bank_6ccad0, std::int16_t(v), std::int16_t(s.input.x - 0xf),
                         std::int16_t(s.input.y - 0x10)); // 0x4939c0
    }
    // 0x41a225: the pointer sprite by 0x77b762, with its hot spot 0x4b95fc.
    auto& bank = display.pointer_bank_4c4e70;
    auto& shown = display.pointer_frame_4c4e74;
    auto& hot = display.adjustment;
    const auto animation = step.field_9d5ae0;
    switch (s.field_77b762) {
    case 0: shown = 0; hot = {0, 0}; bank = step.bank_83a4c0; break;
    case 1: hot = {0xfffffff9, 0xfffffff9}; shown = 0; bank = step.bank_77b450; break;
    case 2: shown = animation; bank = step.bank_7ffed4; hot = {0xffffffe8, 0xffffffea}; break;
    case 3: shown = animation; bank = step.bank_8532d0; hot = {0xffffffda, 0xffffffea}; break;
    case 4: shown = animation; bank = step.bank_671a10; hot = {0xffffffec, 0xffffffe8}; break;
    case 5: shown = animation; bank = step.bank_66cdc4; hot = {0xffffffec, 0xffffffe8}; break;
    case 9: hot = {0xffffffe8, 0xffffffea}; shown = (animation & 7) == 7 ? 0 : animation & 7; bank = step.bank_716670; break;
    default: break;
    }
    step.field_9d5ae0 = (animation + 1) & 0xf;
    queue.bottom(std::int16_t(screen.field_85e774)); // 0x493090
    step.field_4d858c = 0xe;
    record(loop, "After Draw Pointer");
    const auto dt = std::int32_t(std::int16_t(s.field_6df0f8));
    if (s.reset.field_9094ac != -1) {
        step.field_4d858c = 0x1e;
        s.field_90a9c0 += std::uint32_t(dt);
        if (std::int32_t(s.field_90a9c0) > 4) {
            s.field_90a9c0 -= 4;
            if (++s.reset.field_9094ac == 0x4b) s.reset.field_9094ac = -1;
        }
        world.mark_rectangle(std::int16_t(s.field_7168ce + 4), std::int16_t(s.field_71693e), 3, 3); // 0x41e900
    }
    step.field_4d858c = 0xe;
    for (std::size_t i = 0; i < 8; ++i) {
        auto& delay = s.reset.counters_40f5f6[1][i]; // 0x9d5a70
        if (std::int32_t(delay) > 0) {
            delay -= std::uint32_t(dt);
            if (std::int32_t(delay) < 0) delay = 0;
        }
        auto& timer = s.team_rows.field_7533e0[i];
        if (std::int32_t(timer) > 0) {
            timer -= std::uint32_t(dt);
            if (p == i) {
                const CrtArg args[]{CrtArg(timer)};
                crt_sprintf(step.message.scratch_4dc128.bytes, text.rows[13].data(), args); // 0x85f370
                queue.text(step.fonts, step.message.scratch_4dc128.bytes, step.bank_6683e0, 0x23f,
                           std::int16_t((screen.field_7166a4 << 5) + screen.field_85e768 - 0xe)); // 0x4945a0
                world.mark_rectangle(std::int16_t(s.field_7168ce + 0x11), std::int16_t(s.field_71693e + 0xc), 4, 2);
            }
        }
        if (std::int32_t(timer) < 0) timer = 0;
    }
}
// 0x41a543..0x41a7b4: the local time-out clock, then the quit (0x9e2d84
// = -1) and surrender (1) notices with their music fade.
void draw_timers(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    const auto p = std::size_t(std::int16_t(s.field_668ccc));
    const auto elapsed = std::int32_t(s.reset.counters_40f5f6[9].at(p)); // 0x90a210
    if (elapsed > 0) {
        const auto seconds = (0x6270 - elapsed) / 60;
        const auto minutes = seconds / 60;
        const CrtArg args[]{CrtArg(std::uint32_t(minutes)), CrtArg(std::uint32_t(seconds - minutes * 60))};
        crt_sprintf(step.message.scratch_4dc128.bytes, "%d.%02d", args); // 0x4b7d30
        queue.digits(step.fonts, step.message.scratch_4dc128.bytes, step.bank_66cd10, 8,
                     std::int16_t(((screen.field_7166a4 - 1) << 5) + screen.field_85e768)); // 0x4947d0
        world.mark_rectangle(std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e + 0xb), 4, 3); // 0x41e900
    }
    step.field_4d858c = 0xe;
    auto& timer = step.field_4b56f8;
    if (s.field_9e2d84 == 0) timer = 0;
    auto notice = [&](unsigned row, std::int16_t w, std::int16_t h) {
        const auto line = text_row(text, row);
        const auto x = (0x280 - std::int32_t(text_width(step.fonts, line))) / 2; // 0x4941f0
        queue.text(step.fonts, line, step.bank_66cdb8, std::int16_t(x), 0x1473); // 0x4945a0
        world.mark_rectangle(std::int16_t(s.field_7168ce + 8), std::int16_t(s.field_71693e + 7), w, h);
    };
    auto fade = [&] { music.set(std::uint8_t(std::int16_t(step.music_507368 / 2)), 0); }; // 0x489d51
    if (s.field_9e2d84 == 0xffffffff) {
        notice(14, 2, 4); // 0x85f3c0
        if (timer == 0) fade();
        timer += std::int32_t(s.commands.field_90a26c);
    }
    if (s.field_9e2d84 == 1) {
        if (timer >= 0xf0) notice(15, 5, 2); // 0x85f410
        if (timer > 0 && !step.field_90a270) {
            fade();
            play_sample(context, 46); // 0x46f640 with 0x859648, 0x71a088, 0x40
            step.field_90a270 = 1;
        }
        if (timer >= 0xf0 && !step.field_90aaf0) step.field_90aaf0 = 1;
        if (timer >= 0x136 && !step.field_9dbbf0) step.field_9dbbf0 = 1;
        timer += std::int32_t(s.commands.field_90a26c);
    }
    step.field_4d858c = 0xe;
}
// 0x4178fb and 0x41aa35: the rank string pointer 0x4baf08[rank], GameText
// rows 205 to 210, null past the table's text pointers.
CrtArg rank_name(const GameText& text, std::uint32_t rank) {
    static constexpr std::array<std::uint32_t, 12> ranks{205, 206, 207, 208, 209, 210, 210, 210, 0, 0, 0, 0};
    if (rank >= ranks.size()) throw std::runtime_error("Rank pointer outside 0x4baf08");
    return ranks[rank] ? CrtArg(text_row(text, ranks[rank])) : CrtArg::null_pointer();
}

// The major message pattern at 0x41b0d0, 0x41b246, 0x41b6a9 and 0x41b8ca:
// a showing power-up message 0x864640 is kept unless the new text is one.
void post_major(StepContext& context, std::span<const std::uint8_t> line) {
    auto& s = context.s;
    auto& message = context.step.message;
    const auto power_up = text_row(context.text, 278); // 0x864640
    if (s.field_83a3f0 == 1 && crt_strncmp(line, power_up, 8) && !crt_strncmp(message.text_66d1a0.bytes, power_up, 8))
        return;
    s.field_83a3f0 = 1;
    message.timer_834f80 = 0;
    const auto length = crt_strlen(line);
    if (length + 1 > message.text_66d1a0.bytes.size()) throw std::runtime_error("Major message outside 0x66d1a0");
    std::copy_n(line.begin(), length + 1, message.text_66d1a0.bytes.begin());
    message.length_8350e0 = std::uint16_t(length);
    message.duration_859526 = std::uint16_t(length * 2 + 0x12c);
}

// strcpy into the report ring 0x90a5c0, cut at 45 bytes, then 0x909500.
void add_report(StepContext& context, std::span<const std::uint8_t> line) {
    auto& a = context.step.alerts;
    const auto length = crt_strlen(line);
    const auto at = (a.write_92ab58 << 8) & 0xffffffff;
    if (at + length + 1 > a.ring_90a5c0.bytes.size() || at + 0x2e > a.ring_90a5c0.bytes.size())
        throw std::runtime_error("Report line outside 0x90a5c0");
    std::copy_n(line.begin(), length + 1, a.ring_90a5c0.bytes.begin() + at);
    a.ring_90a5c0.bytes[at + 0x2d] = 0;
    a.write_92ab58 = (a.write_92ab58 + 1) & 3;
    if (a.write_92ab58 == a.read_9d5a44) a.read_9d5a44 = (a.read_9d5a44 + 1) & 3;
    a.text_909500 = game_text_base + 80 * (236 + (context.world.field_6df3b0 & 3)); // 0x4afbf0
}

// 0x41b7bb, 0x42c245 and 0x42c616. Each call crosses at most one threshold.
void advance_tech(StepContext& context, unsigned ti, int points, unsigned message) {
    auto& rows = context.s.team_rows;
    auto& step = context.step;
    const auto& text = context.text;
    if (ti >= rows.names.size()) throw std::runtime_error("Team outside 0x7f7e00 at 0x42c619");
    static constexpr std::array<std::int32_t, 8> thresholds{5, 13, 23, 35, 49, 99, 99, 99};
    auto& progress = rows.field_7f7e00[ti];
    auto& tech = rows.field_835260[ti];
    progress += points;
    if (tech >= thresholds.size()) throw std::runtime_error("Tech level outside 0x4af830 at 0x41b7d3");
    if (thresholds[tech] <= std::int32_t(progress)) {
        if (std::int32_t(++tech) > 5) {
            tech = 5;
        } else {
            auto& scratch = step.alerts.scratch_90a9d0.bytes;
            const auto level = text_row(text, 197 + tech); // 0x4baee8
            const CrtArg args[]{CrtArg(std::span<const std::uint8_t>(rows.names[ti].bytes)), CrtArg(level)};
            crt_sprintf(scratch, format_row(text, message), args); // 0x85f8c0
            add_report(context, scratch);
            if (context.s.field_668ccc == ti) {
                const CrtArg own[]{CrtArg(level)};
                crt_sprintf(scratch, format_row(text, message + 1), own); // 0x85f910
                post_major(context, scratch);
            }
        }
    }
}

} // namespace

// 0x41a9cd..0x41abc3. The player list formats a name first, then
// overwrites it with the kill count in mode 2.
void draw_player_list(StepContext& c) {
    const auto& s = c.s;
    const auto& rows = s.team_rows;
    const bool roster = std::int16_t(s.field_803c40) > 1 &&
                        !s.reset.counters_40f5f6[10].at(s.field_668ccc);
    const bool kills = c.world.mode_83e4d0 == 2;
    if (!roster && !kills) return;
    auto& scratch = c.step.alerts.scratch_90a9d0.bytes;
    int y = std::int16_t(c.screen.field_66d194) + 0x84;
    static constexpr std::array<std::uint8_t, 8> frames{0, 5, 0, 4, 1, 3, 2, 0}; // 0x4afbd8
    for (int i = 1; i <= std::int16_t(s.field_834f88); ++i) {
        c.queue.animation(c.step.bank_83a340, frames.at(i), 4, std::int16_t(y));
        const CrtArg args[]{rank_name(c.text, rows.field_835260.at(i)),
                            CrtArg(std::span<const std::uint8_t>(rows.names.at(i).bytes)),
                            CrtArg(s.reset.counters_40f5c0[6].at(i))};
        if (roster) crt_sprintf(scratch, "%s %s", std::span(args).first(2)); // 0x4b7d28
        if (kills) crt_sprintf(scratch, "%s %s %d", args); // 0x4b7d1c
        c.queue.text(c.step.fonts, scratch, c.step.bank_6683e0, 16, std::int16_t(y));
        y += c.settings.field_5474a4 == 1 ? 12 : 9;
    }
    c.world.mark_rectangle(std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e + 5), 5, 3);
}

namespace {
// 0x41a9a3..0x41bb08: the kill list (0x83e4d0 = 2) and, for each human
// player, the mercenary contract 0x9d6340 and the tech advance 0x7f7e00.
void draw_contracts(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    const auto r0 = std::int32_t(cursors.main.mask(7)); // 0x41a9a3
    const auto p = std::int32_t(std::int16_t(s.field_668ccc));
    auto& state = s.reset.counters_40f5f6[10]; // 0x9d6340
    auto& g = step.globals;
    auto& rows = s.team_rows;
    const bool wide = settings.field_5474a4 == 1;
    auto team = [](std::int32_t t, const char* where) {
        if (t < 0 || t > 7) throw std::runtime_error(std::string("Team outside its row at ") + where);
        return std::size_t(t);
    };
    auto name = [&](std::int32_t t) { return std::span<const std::uint8_t>(rows.names.at(team(t, "0x78b770")).bytes); };
    draw_player_list(context);
    if (std::int16_t(s.field_803c40) < 1) return;
    const auto alive = [&](std::int32_t t) { return std::int16_t(rows.field_85e7d0[team(t, "0x85e7d0")]); };
    const auto units = std::int32_t(std::int16_t(s.field_6e5b38));
    auto has_special = [&](std::int32_t i) { // a live type 0x2a unit of team i
        for (std::int32_t k = 0; k <= units; ++k) {
            if (std::size_t(k) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x41b065");
            const auto& u = world.units[std::size_t(k)];
            if (u.u16(0) && u.u16(0xc) && std::int16_t(u.u16(0)) == i && u.u16(2) == 0x2a) return true;
        }
        return false;
    };
    for (std::int32_t i = 1; i <= std::int16_t(s.field_803c40); ++i) {
        if (world.mode_83e4d0 == 2) break;
        const auto ti = team(i, "0x41abfe");
        auto& st = state[ti];
        auto& offer = g.field_9dbbd0[ti];
        auto& countdown = g.field_9e2550[ti];
        auto& pay = g.field_9e2520[ti];
        auto& target = g.field_90aad0[ti];
        auto& kind = g.field_9e2d90[ti];
        const auto players = std::int32_t(std::int16_t(s.field_803c40));
        if (!st && std::int32_t(s.profile.tech_level) > 0) {
            // 0x41ac19: a new offer every 0x800 frames after 0xfa0.
            const auto cash = std::int32_t(rows.field_834a00[ti]);
            const bool rich = cash >= 0x124f8 && rows.field_716d70[ti] != 0xffff;
            if ((world.field_6df3b0 & 0x7ff) == 0x7ff && !rich && world.field_6df3b0 > 0xfa0) {
                countdown = 0x7e90;
                const auto r1 = std::int32_t(cursors.main.mask(7));
                static constexpr std::array<std::uint32_t, 8> types{1, 2, 1, 2, 2, 1, 1, 3}; // 0x4afbb8
                const auto type = types[std::size_t(r1)];
                st = type;
                const auto r2 = (2 * r1 + r0) & 7;
                const auto teams = std::int32_t(std::int16_t(s.field_834f88));
                const auto value = cash / 1024 + r1 + r0;
                if (!teams || (teams == -1 && value == INT32_MIN)) throw std::runtime_error("Divide error at 0x41acc9");
                auto t = value % teams + 1;
                auto wrap = [&] {
                    if (t > teams) t = i == 1 ? 2 : 1;
                };
                if (t == i) {
                    ++t;
                    wrap();
                }
                if (!alive(t)) {
                    for (std::int32_t k = 0; k < 9;) {
                        ++t;
                        if (t == i) ++t;
                        wrap();
                        ++k;
                        if (alive(t)) break;
                    }
                }
                if (t == i) {
                    st = 0;
                    continue;
                }
                target = std::uint32_t(t);
                pay = 0x7530;
                if (type == 3 && (cash < 0xc350 || !s.profile.buildings[11])) st = 2; // 0x70db96
                const auto now = st;
                if (now == 3) pay = 0x249f0;
                pay += std::uint32_t(10000 * (r2 & 1));
                bool refuse = false;
                if (now == 1) {
                    // 0x41adf0: a building of the target team, not type 0 or 6.
                    std::int32_t found = -1;
                    for (std::int32_t k = 0; k <= std::int32_t(std::int16_t(s.field_83a402)); ++k) {
                        if (std::size_t(k) >= world.buildings.size())
                            throw std::runtime_error("Building outside 0x805df0 at 0x41ae15");
                        const auto& b = world.buildings[std::size_t(k)];
                        const auto owner = b.u32(0);
                        if (!owner || !b.u32(8) || std::int32_t(owner) != t) continue;
                        const auto what = b.u32(4);
                        if (!what || what == 6) continue;
                        found = k;
                        if (((r2 + k) & 3) == 2) break;
                    }
                    offer = 1;
                    if (found == -1) refuse = true; // reads 0x805d14, then 0x41aeb9 clears it
                    else kind = world.buildings[std::size_t(found)].u32(4);
                } else if (now == 2) {
                    kind = 0;
                    offer = std::uint32_t((r2 & 3) + 7);
                } else if (now == 3) {
                    if (alive(t) > 1) offer = 1;
                    else refuse = true;
                }
                if (refuse) {
                    st = 2;
                    kind = 0;
                    pay = 0x7530;
                    offer = std::uint32_t((r2 & 3) + 7);
                }
                if (st && rows.field_716d70[ti] == 0xffff && players > 1 && !has_special(i)) pay = 1; // 0x41aee3
            }
        }
        // 0x41af93: offers whose building or team has gone.
        if (st == 1) {
            const auto index = std::uint64_t(target) * 80 + kind;
            if (index >= rows.field_834a80.size()) throw std::runtime_error("Building count outside 0x834a80 at 0x41afb5");
            if (std::int16_t(rows.field_834a80[std::size_t(index)]) <= 0) st = countdown = 0;
        }
        if (st == 3 && !alive(std::int32_t(target))) st = countdown = 0;
        if (!st) continue;
        if (pay == 1) {
            // 0x41b1e7: every special unit posts row 19 again.
            for (std::int32_t k = 0; k <= units; ++k) {
                if (std::size_t(k) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x41b20f");
                const auto& u = world.units[std::size_t(k)];
                if (!u.u16(0) || !u.u16(0xc) || std::int16_t(u.u16(0)) != i || u.u16(2) != 0x2a) continue;
                post_major(context, text_row(text, 19)); // 0x85f550
                add_report(context, text_row(text, 19));
                pay = 0x3a98;
            }
        } else if (rows.field_716d70[ti] == 0xffff && players > 1 && !has_special(i)) {
            pay = 1; // 0x41b0be
            if (p == i) {
                post_major(context, text_row(text, 19));
                add_report(context, text_row(text, 19));
            }
        }
        // 0x41b378: the offer panel.
        if (std::int32_t(offer) > 0 && p == i) {
            const auto x = std::int16_t(screen.field_66cdc8);
            const auto top = std::int32_t(std::int16_t(screen.field_66d194));
            queue.text(step.fonts, text_row(text, 20), step.bank_6683e0, x, std::int16_t(top + 0x84)); // 0x85f5a0
            std::array<std::uint8_t, 0xac> line{}; // EBP-0xe8
            if (st == 1) {
                const CrtArg args[]{CrtArg(name(std::int32_t(target))), building_name(text, kind)};
                crt_sprintf(line, format_row(text, 21), args); // 0x85f5f0
            } else if (st == 2) {
                const CrtArg args[]{CrtArg(offer), CrtArg(name(std::int32_t(target)))};
                crt_sprintf(line, format_row(text, 22), args); // 0x85f640
            } else if (st == 3) {
                const CrtArg args[]{CrtArg(name(std::int32_t(target)))};
                crt_sprintf(line, format_row(text, 23), args); // 0x85f690
            } else {
                throw std::runtime_error("Uninitialised offer text at 0x41b47e");
            }
            queue.text(step.fonts, line, step.bank_6683e0, x, std::int16_t(top + (settings.field_5474a4 ? 0x90 : 0x8d)));
            world.mark_rectangle(std::int16_t((std::int32_t(x) >> 5) + 1 + std::int16_t(s.field_7168ce)),
                                 std::int16_t(std::int16_t(s.field_71693e) + ((top + 0x8d + (wide ? 1 : 0)) >> 5)), 4, 1);
            if (pay == 1) {
                crt_sprintf(line, format_row(text, 24), {}); // 0x85f6e0
            } else {
                const CrtArg args[]{CrtArg(pay)};
                crt_sprintf(line, format_row(text, 25), args); // 0x85f730
            }
            auto y = top + 0x96 + (wide ? 6 : 0);
            queue.text(step.fonts, line, step.bank_6683e0, x, std::int16_t(y));
            if (std::int16_t(s.field_803c40) > 1) {
                y += 9 + (wide ? 3 : 0);
                const CrtArg args[]{CrtArg(name(std::int32_t(target))),
                                    CrtArg(text_row(text, 240 + unsigned(team(std::int32_t(target), "0x4b0ca8"))))};
                crt_sprintf(line, format_row(text, 26), args); // 0x85f780
                queue.text(step.fonts, line, step.bank_6683e0, x, std::int16_t(y));
            }
            const auto seconds = std::int32_t(countdown) / 60;
            const auto minutes = seconds / 60;
            const CrtArg args[]{CrtArg(std::uint32_t(minutes)), CrtArg(std::uint32_t(seconds - minutes * 60))};
            crt_sprintf(line, format_row(text, 27), args); // 0x85f7d0
            if (minutes <= 1) crt_sprintf(line, format_row(text, 28), args); // 0x85f820
            queue.text(step.fonts, line, step.bank_6683e0, x, std::int16_t(top + (settings.field_5474a4 ? 0xb4 : 0xa8)));
            world.mark_rectangle(std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e + 5), 6, 2);
        }
        if (std::int32_t(offer) <= 0) {
            // 0x41b699: the contract ends.
            if (p == i) {
                post_major(context, text_row(text, 29)); // 0x85f870
                add_report(context, text_row(text, 29));
            }
            // 0x41b7bb uses the same thresholds as combat.
            advance_tech(context, i, 3, 30);
            if (pay != 1) {
                rows.field_834a00[ti] += pay;
            } else {
                // 0x41b983: the first free 1 x 3 column right of the team's
                // start box, then 0x424c20 for the local player.
                auto x = std::int32_t(std::int16_t(s.field_773440[ti]));
                x += (std::int32_t(std::int16_t(s.field_77b460[ti])) - x) / 2 - 6;
                auto y = std::int32_t(std::int16_t(s.field_77b470[ti]));
                y += (std::int32_t(std::int16_t(s.field_77b480[ti])) - y) / 2 - 6;
                if (x < 0xf) x = 0xf;
                if (y < 0xf) y = 0xf;
                if (x >= 0x70) x = 0x6f;
                if (y >= 0x70) y = 0x6f;
                std::int32_t step_x = 0;
                bool blocked = true;
                while (blocked) {
                    blocked = false;
                    for (std::int32_t r = 0; r < 3; ++r) {
                        const auto cell = (step_x + x - 1 + r) * 128 + y;
                        if (cell < 0 || cell >= 0x4000) throw std::runtime_error("Spawn search outside 0x8352f0 at 0x41ba0a");
                        if (s.grid_8352f0[std::size_t(cell)] != 1 || world.mission.grids.coordinate_types[std::size_t(cell)])
                            blocked = true;
                    }
                    if (++step_x > 15) {
                        step_x = 0;
                        ++y;
                    }
                }
                // 0x41ba61 pushes five arguments: type 0x2a, team i, the
                // shifted words and a zero cost.
                if (p == i)
                    world.create_unit(s, 0x2a, std::int16_t(i), std::int16_t((x + step_x) << 5),
                                      std::int16_t(y << 5), 0, options.mode, text, &context);
            }
            st = 0;
            countdown = 0xffffffff;
            pay = 0;
        }
        if (std::int32_t(countdown) <= 0) {
            countdown = 0;
            st = 0;
            pay = 0;
            world.mark_rectangle(std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e + 4), 0xf, 5);
        }
    }
}

// Units 0..0x6e5b38 with a team word and a nonzero +0xc word.
template <typename Test> std::int32_t count_units(MissionStart& s, ObjectWorld& world, Test test) {
    std::int32_t found = 0;
    for (std::int32_t u = 0; u <= std::int16_t(s.field_6e5b38); ++u) {
        if (std::size_t(u) >= world.units.size()) throw std::runtime_error("Unit row outside 0x67fe10 at 0x41c2a3");
        const auto& unit = world.units[std::size_t(u)];
        if (unit.i16(0) && unit.i16(0xc) && test(unit)) ++found;
    }
    return found;
}

// 0x41bb12..0x41c81e, the end of 0x416fe0.
void finish_step(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& c = s.commands;
    auto& rows = s.team_rows;
    // 0x41bb12: a positive 0x9d5a24[team - 1] wrecks every 15th building
    // of the team from row count - 1, then counts on to 0x11 and stops.
    for (std::int32_t i = 1; i <= 7; ++i) {
        ObjectView view(s, world, screen);
        auto& left = world.field_9d5a20[std::size_t(i)];
        if (left <= 0) continue;
        for (std::int32_t j = left - 1; j <= std::int16_t(s.field_83a402); j += 15) {
            if (std::size_t(j) >= world.buildings.size())
                throw std::runtime_error("Building row outside 0x805df0 at 0x41bb50");
            auto& b = world.buildings[std::size_t(j)];
            if (!b.i32(0) || !b.i32(8) || b.i32(0) != i) continue;
            b.set32(0x7c, 0xffffffff);
            b.set32(0x80, 0xffffffff);
            if (b.i32(4) != 6) {
                const auto made = world.create(0x1d, std::int16_t(i), std::int16_t(b.u32(0x18) << 5),
                                               std::int16_t(b.u32(0x1c) << 5), -1, -1);
                if (made != -1) {
                    if (made < 0 || std::size_t(made) >= world.slots.size())
                        throw std::runtime_error("Object slot outside 0x71b600 at 0x41bbab");
                    world.slots[std::size_t(made)].set32(0x88, 0xffffffff);
                }
            }
            apply_damage(context, j, -1, 0x13880000);
        }
        if (++left == 0x11) left = 0;
    }
    step.field_4d858c = 0xe;

    // 0x41bc0f: the mission-end countdown 0x90a264.
    auto& ending = s.reset.field_90a264;
    if (ending > 0) {
        step.field_4afbb4 = 0x1388;
        if (ending > 0xb4) {
            queue.command_13(0, std::int16_t((0xf0 - ending) / 4));
            world.flag_6df3d4 = 1;
        } else if (ending < 0x3c) {
            // 0x41bc6d visits all 180 and 800 rows, even inactive rows
            // beyond the high indices. Every fourth row skips its flash.
            ObjectView view(s, world, screen);
            for (int i = 0; i < 180; ++i) {
                const auto& u = world.units[i];
                if (!u.u16(0)) continue;
                if (i & 3) world.create(4, 1, u.i16(0x1a), u.i16(0x1e), -1, -1);
                remove_unit(context, std::int16_t(i));
            }
            for (int i = 0; i < 800; ++i) {
                auto& b = world.buildings[i];
                if (!b.i32(0)) continue;
                if (b.i32(4)) {
                    if (i & 3) world.create(4, 1, std::int16_t(b.u32(0x18) << 5), std::int16_t(b.u32(0x1c) << 5), -1, -1);
                    clear_building_tiles(context, std::int16_t(i));
                    remove_building(context, std::int16_t(i));
                    continue;
                }
                // 0x41bd4c retains the HQ and reuses the previous loop's
                // stack coordinates for the sound, usually (128..131) >> 5.
                b.set32(0x54, 0x200000);
                if (world.audio.active()) {
                    if (!step.ebp_14 || !step.ebp_10)
                        throw std::runtime_error("Unwritten sound coordinates at 0x41bd4c");
                    world.audio.positional_effect(3, world.camera_x, world.camera_y,
                        std::int16_t(*step.ebp_14 >> 5), std::int16_t(*step.ebp_10 >> 5));
                }
                const auto team = b.u32(0);
                s.field_773440.at(team) = std::uint16_t(b.u16(0x18) - 1);
                s.field_77b470.at(team) = std::uint16_t(b.u16(0x1c) - 1);
                s.field_77b460.at(team) = std::uint16_t(b.u16(0x18) + b.u16(0x20));
                s.field_77b480.at(team) = std::uint16_t(b.u16(0x1c) + b.u16(0x24));
            }
            s.field_6e5b38 = 0;
            queue.command_13(0, std::int16_t(ending / 4));
            world.flag_6df3d4 = 1;
        } else {
            queue.command_13(0, 0xf);
        }
        ending = std::int32_t(std::uint32_t(ending) - c.field_90a26c);
        if (ending < 0) {
            step.field_4afbb4 = 0;
            ending = 0;
        }
    }

    record(loop, "SendCurrentPackets().");
    c.send_packets(s.field_4aee00, s.field_668ccc, std::int16_t(s.field_803c40));
    record(loop, "UpDatePackets().");
    mark_frame(s);
    ++world.field_6df3b0;
    step.field_753414 += c.field_90a26c;
    mark_frame(s);

    step.capture.keys(context);
    auto& m = s.input;
    // 0x41c210: shift with Escape pauses instead of opening the options.
    if (m.keys_71b3e0[1] && m.field_716632) {
        palette.field_7ffe50 = 1;
        m.keys_71b3e0[1] = 0;
    }

    record(loop, "Update num left...");
    const auto team = std::int32_t(world.field_6df3b0 & 0xf) + 1;
    if (std::int16_t(s.field_834f88) >= team) {
        step.field_4dee74 = 0;
        step.field_4dee74 = count_units(s, world, [&](const Unit& u) { return u.i16(0) == team; });
        auto& units_left = rows.field_804700.at(std::size_t(team));
        if (std::int16_t(units_left) != step.field_4dee74) units_left = std::uint16_t(step.field_4dee74);
        step.field_4e0080 = 0;
        for (std::int32_t j = 0; j <= std::int16_t(s.field_83a402); ++j) {
            if (std::size_t(j) >= world.buildings.size())
                throw std::runtime_error("Building row outside 0x805df0 at 0x41c2ff");
            const auto& b = world.buildings[std::size_t(j)];
            if (b.i32(0) && b.i32(8) && b.i32(0) == team && b.i32(4) != 6 && b.i32(4) != 0xe) ++step.field_4e0080;
        }
        auto& buildings_left = rows.field_85e7d0.at(std::size_t(team));
        if (std::int16_t(buildings_left) != step.field_4e0080) buildings_left = std::uint16_t(step.field_4e0080);
    }

    record(loop, "Update winlose...");
    const auto players = std::int32_t(std::int16_t(s.field_803c40));
    const auto local = std::int32_t(std::int16_t(s.field_668ccc));
    auto& warned = s.reset.counters_40f5f6[9]; // 0x90a210
    if (players > 1) {
        for (std::int32_t i = 1; i <= players; ++i) {
            auto& flag = warned.at(std::size_t(i));
            if (world.mode_83e4d0 == 2) {
                flag = 0;
            } else if (local == i) {
            } else if (rows.field_85e7d0.at(std::size_t(i)) || world.field_6df3b0 <= 0xfa0) {
                flag = 0;
            } else if (std::int16_t(rows.field_804700.at(std::size_t(i))) > 0 && !step.field_672504.at(std::size_t(i)) && !flag) {
                flag = 1;
            }
        }
    }
    const auto own = std::size_t(std::int16_t(s.field_75ba10));
    const auto own_buildings = rows.field_85e7d0.at(own);
    if (own_buildings) {
        warned.at(own) = 0;
    } else if (std::int16_t(rows.field_804700.at(own)) > 0 && players > 1 && !step.field_672504.at(std::size_t(local)) &&
               world.mode_83e4d0 != 2 && !warned.at(own)) {
        warned.at(own) = 1;
    }
    if (!own_buildings && !rows.field_804700.at(own)) {
        // 0x41c481: half a second without units or buildings loses.
        ++step.field_92ab20;
        if (world.mode_83e4d0 != 2 && step.field_92ab20 > 0x1e) {
            s.field_9e2d84 = 0xffffffff;
            step.field_92ab20 = 0x1f;
        }
    } else {
        step.field_92ab20 = 0;
        step.field_4e0080 = 0;
        step.field_4dee74 = 0;
        for (std::int32_t k = 1; k <= std::int16_t(s.field_834f88); ++k) {
            if (k == local) continue;
            if (rows.field_85e7d0.at(std::size_t(k))) step.field_4e0080 = 1;
            if (std::int16_t(rows.field_804700.at(std::size_t(k))) > 0) step.field_4dee74 = 1;
        }
        if (world.mission.terrain == 3 && std::int16_t(s.field_6e5b38) >= 0 &&
            count_units(s, world, [&](const Unit& u) { return u.u16(0) != s.field_668ccc; }))
            step.field_4dee74 = 1;
        step.field_4deea0 = std::uint32_t(rows.field_834a00[std::size_t(local)]);
        auto& how = s.profile.how_to_win; // 0x835250
        if (players > 1 || options.mode == 1) how = 3;
        const auto goal = std::int32_t(s.profile.win_data[0]); // 0x71a168
        bool won = false;
        switch (how) {
        case 0: won = std::int32_t(step.field_4deea0) >= goal; break;
        case 1:
            step.field_4dee74 = 0;
            step.field_4dee74 = count_units(s, world, [&](const Unit& u) { return u.u16(0) != s.field_668ccc; });
            won = !step.field_4dee74;
            break;
        case 2: won = !step.field_4e0080; break;
        case 3: won = !step.field_4dee74 && !step.field_4e0080; break;
        case 4: {
            // Escorted units: any loss loses; all at full strength wins.
            std::int32_t full = 0;
            for (std::int32_t k = 0; k < std::int16_t(s.field_8349f0); ++k) {
                const auto index = std::int16_t(s.field_835040.at(std::size_t(k)));
                if (index < 0 || std::size_t(index) >= world.units.size())
                    throw std::runtime_error("Unit row outside 0x67fe10 at 0x41c67c");
                const auto& u = world.units[std::size_t(index)];
                if (!u.i16(0) || !u.i16(0xc)) {
                    s.field_9e2d84 = 0xffffffff;
                    break;
                }
                if (std::int32_t(std::uint32_t(std::int32_t(u.i16(0x14))) << 16) == u.i32(0x10)) ++full;
            }
            won = std::int16_t(s.field_8349f0) == full && s.field_9e2d84 != 0xffffffff;
            break;
        }
        case 5: won = std::int32_t(s.reset.counters_40f5c0[5].at(std::size_t(local))) >= goal; break; // 0x9d5ff0
        default: break;
        }
        if (won) s.field_9e2d84 = 1;
        if (world.mode_83e4d0 == 2) {
            s.field_9e2d84 = 0;
            if (std::int32_t(s.reset.counters_40f5c0[6].at(std::size_t(local))) >= 10) s.field_9e2d84 = 1; // 0x9d6b70
        }
    }

    // 0x41c71a: the quit/surrender timer ends the mission.
    if (!std::int16_t(s.field_803c40)) step.field_4b56f8 = 0;
    if (step.field_4b56f8 > 0x1e0) {
        if (players == 1 && !options.mode) {
            if (s.field_9e2d84 == 1) ++step.globals.mission_8574f8;
            step.field_835034 = 0xffff;
            step.field_4b95e8 = 0x7b;
            step.field_4b95e4 = 0;
            s.field_6e5a60 = 0;
        } else if (s.field_9e2d84 == 0xffffffff && !step.field_994978) {
            world.mission.grids.grid_66da10.fill(1);
            world.mission.grids.grid_672d80.fill(0xff);
            step.field_994978 = 0xffffffff;
            world.flag_6df3d4 = 1;
            s.field_83a3f2 = 1;
        }
    }
    // 0x41c7d4: a started 0x9d6310 count ends the mission past 50.
    auto& count = s.reset.counters_40f5f6[8].at(std::size_t(local));
    if (count) {
        ++count;
        if (std::int32_t(count) > 0x32) {
            step.field_4b95e8 = 0x141;
            step.field_835034 = 0xffff;
            step.field_4b95e4 = 0;
            s.field_6e5a60 = 0;
        }
    }
}

// 0x4191d6..0x4199a7: the radar overlay. 0x49c540 is CRT rand.
void radar_overlay(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& rows = s.team_rows;
    const auto left = std::int32_t(std::int16_t(screen.field_66cdc8));
    const auto top = std::int32_t(std::int16_t(screen.field_66d194));
    queue.bottom(0x1e0); // 0x493090(0, 0, 0x280, 0x1e0)
    step.field_4d858c = 0xe;
    queue.image(0x85a760, std::int16_t(left), std::int16_t(top), 0x80, 0x80); // 0x4934c0
    auto unit = [&](std::int32_t index, const char* where) -> Unit& {
        if (index < 0 || std::size_t(index) >= world.units.size()) throw std::runtime_error(where);
        return world.units[std::size_t(index)];
    };
    auto building = [&](std::int32_t index, const char* where) -> Building& {
        if (index < 0 || std::size_t(index) >= world.buildings.size()) throw std::runtime_error(where);
        return world.buildings[std::size_t(index)];
    };
    auto cell_of = [&](std::int32_t cell) {
        const auto packed = world.mission.inverse.at(std::size_t(cell)); // 0x77b770
        auto x = std::int32_t(std::int16_t(packed >> 16)) + left;
        auto y = std::int32_t(std::int16_t(packed)) + top;
        if (std::int32_t(s.field_4af678) > 0) {
            x = std::int32_t((world.random.draw() & 0x3f) + std::uint32_t(x)) & 0x7f;
            y = std::int32_t((world.random.draw() & 0x3f) + std::uint32_t(y)) & 0x7f;
        }
        return std::pair{x, y};
    };

    // 0x41921c: the selected unit's distance to its order target.
    if (s.field_668cce == 1 && std::int16_t(s.field_78bd70) != -1) {
        bool shown = false;
        std::optional<std::int32_t> tx, ty, px, py; // EBP-0xec, -0x2c, -0x8, -0x18
        auto aim = [&](const Unit& u, bool use_own_building, const Unit& building_source) {
            tx = u.i16(0x40);
            px = u.i32(0x18) >> 16;
            py = u.i32(0x1c) >> 16;
            ty = u.i16(0x42);
            if (*tx != -1) return;
            tx = *px;
            ty = *py;
            if (u.i16(0x48) != -1) {
                const auto& t = unit(u.i16(0x48), "Unit row outside 0x67fe10 at 0x4192c0");
                tx = t.i32(0x18) >> 16;
                ty = t.i32(0x1c) >> 16;
            }
            // 0x4193d7 tests unit row 0's +0x46, not the selected unit's.
            if ((use_own_building ? u : building_source).i16(0x46) != -1) {
                const auto& b = building(u.i16(0x46), "Building row outside 0x805df0 at 0x4192f5");
                tx = std::int32_t(std::uint32_t(b.i32(0x18) + 1) << 5);
                ty = std::int32_t(std::uint32_t(b.i32(0x1c) + 1) << 5);
            }
        };
        const auto count = std::int32_t(std::int16_t(rows.field_6dd208));
        if (count == 0) {
            const auto& u = unit(std::int16_t(s.field_78bd70), "Unit row outside 0x67fe10 at 0x419262");
            aim(u, true, u);
            if (u.i16(0x66e) > 0) shown = true;
        } else {
            for (std::int32_t i = 0; i < count; ++i) {
                const auto& u = unit(std::int16_t(s.selection(i)), "Unit row outside 0x67fe10 at 0x41935b");
                if (i == 0) aim(u, false, unit(i, "Unit row outside 0x67fe10 at 0x4193d7"));
                if (u.i16(0x66e) > 0) {
                    shown = true;
                    break;
                }
            }
        }
        if (shown && !(world.field_6df3b0 & 1)) {
            queue.text(step.fonts, text_row(text, 7), step.bank_6683e0, std::int16_t(left + 2),
                       std::int16_t(top + 0x76)); // 0x85f190
        }
        if (!tx || !ty || !px || !py) throw std::runtime_error("Uninitialised radar distance at 0x419482");
        auto dx = std::int32_t(std::int16_t(*tx)) - std::int32_t(std::int16_t(*px));
        auto dy = std::int32_t(std::int16_t(*ty)) - std::int32_t(std::int16_t(*py));
        if (dx < 0) dx = -dx;
        if (dy < 0) dy = -dy;
        if (dy > dx) std::swap(dx, dy);
        const auto distance = std::int16_t(std::uint16_t(dx) + std::uint16_t(dy >> 2));
        std::array<std::uint8_t, 0x98> line{};
        const CrtArg args[]{CrtArg(std::uint32_t(std::int32_t(distance)))};
        crt_sprintf(line, format_row(text, 8), args); // 0x85f1e0
        queue.text(step.fonts, line, step.bank_6683e0, std::int16_t(left + 2), std::int16_t(top + 2));
    }
    step.field_4d858c = 0xe;

    if (!s.field_668cce) {
        // 0x419511: unit dots.
        const auto local = std::int16_t(s.field_668ccc);
        for (std::int32_t k = 0; k <= std::int16_t(s.field_6e5b38); ++k) {
            const auto& u = unit(k, "Unit row outside 0x67fe10 at 0x41952d");
            const auto team = u.i16(0);
            if (!team || !u.i16(0xc)) continue;
            const auto flags = u.u32(0x688);
            const bool cloaked = flags & 8;
            const auto spotted = s.reset.counters_40f5f6[2].at(std::size_t(std::uint16_t(local))); // 0x9094c0
            if (!cloaked && u.i16(0x652) == 1 && team != local && u.i16(0x654) > 0x78 && !spotted) continue;
            if (!cloaked && (flags & 4) && team != local && !spotted) continue;
            std::uint16_t colour;
            if (team == 0x63) colour = 0x75;
            else if (team > 0x5a) {
                if (std::size_t(team - 0x5a) >= world.teams.bytes.size())
                    throw std::runtime_error("Team colour outside 0x4b0ca0 at 0x4195d3");
                colour = world.teams.bytes[std::size_t(team - 0x5a)];
            } else {
                colour = world.teams.bytes[std::size_t(team & 7)];
            }
            const auto cx = u.i32(0x18) >> 21;
            const auto cy = u.i32(0x1c) >> 21;
            if (cx < 0 || cy < 0 || cx >= 0x80 || cy >= 0x80) continue;
            const auto cell = cx * 128 + cy;
            const auto seen = world.mission.grids.grid_66da10[std::size_t(cell)];
            bool show = seen & 1;
            if (team == 0x63) show = true;
            if (seen == 5) show = false;
            if (world.mode_83e4d0 == 2) show = true;
            if (!show) continue;
            auto [x, y] = cell_of(cell);
            if (cloaked) {
                if ((world.field_6df3b0 & 0x7f) <= 6)
                    queue.pixel(x, y, (world.field_6df3b0 & 2) ? 1 : 0x9f);
            } else {
                queue.pixel(x, y, colour);
            }
            if ((world.field_6df3b0 & 3) != std::uint32_t(k & 1)) {
                queue.pixel(x + 1, y, colour);
                queue.pixel(x + 1, y + 1, colour);
                queue.pixel(x, y + 1, colour);
            }
        }
        // 0x419753: the radar view box moves while 0x9d6300 runs.
        auto& moving = s.field_9d6300;
        if (std::int32_t(moving) > 0) {
            for (auto n = std::int32_t(s.commands.field_90a26c); n > 0; --n) {
                if (std::int32_t(moving) > 0x1e) {
                    step.field_909530 += step.field_90a9c8;
                    step.field_909534 += step.field_90a9c4;
                    step.field_994970 += step.field_9d6b5c;
                    step.field_994974 += step.field_9d6b58;
                }
                --moving;
            }
            if (std::int32_t(moving) < 0) moving = 0;
            queue.rectangle(std::int16_t((step.field_909530 >> 16) + left), std::int16_t((step.field_994970 >> 16) + top),
                            std::int16_t((step.field_909534 >> 16) + left), std::int16_t((step.field_994974 >> 16) + top), 8);
        }
    }

    // 0x419830: live type 0x1b objects in seen cells.
    for (std::int32_t k = 0; k <= std::int16_t(s.field_804310); ++k) {
        if (std::size_t(k) >= world.slots.size()) throw std::runtime_error("Object slot outside 0x71b600 at 0x41984a");
        const auto& o = world.slots[std::size_t(k)];
        if (world.mode_83e4d0 != 2 && (world.field_6df3b0 & 0xc0)) continue;
        if (o.i32(4) != 0x1b || !o.i32(0) || s.field_668cce) continue;
        const auto cx = o.i32(0x10) >> 21;
        const auto cy = o.i32(0x14) >> 21;
        if (cx < 0 || cy < 0 || cx >= 0x80 || cy >= 0x80) continue;
        if (!screen.field_71a2d8) continue;
        const auto cell = cx * 128 + cy;
        if (!(world.mission.grids.grid_66da10[std::size_t(cell)] & 1) && world.mode_83e4d0 != 2) continue;
        auto [x, y] = cell_of(cell);
        // INC AL keeps bits 8..15 of 0x6df3b0 in the pushed colour.
        queue.pixel(x, y, std::uint16_t((world.field_6df3b0 & 0xff00) | ((world.field_6df3b0 & 0xf) + 1)));
    }
    step.field_4d858c = 0x1f;
    queue.animation9(step.bank_7166a8, 0, std::int16_t(left - 2), std::int16_t(top - 2)); // 0x493ab0
    world.mark_rectangle(std::int16_t(s.field_7168ce), std::int16_t(s.field_71693e), 5, 5); // 0x41e900
}
} // namespace

void pickup_message(StepContext& c, unsigned row) {
    if (row == 79) add_report(c, text_row(c.text, row));
    else post_message(c.s, c.step.message, c.text, text_row(c.text, row), 400);
}

// 0x441f89, 0x444397, 0x4443df and 0x44461c. The additional
// resistance report does not replace the line on the screen.
void announce_card(StepContext& c, unsigned row, int team, int card, int victim) {
    const auto& r = c.s.team_rows;
    auto& line = c.step.scratch_4dd968.bytes;
    if (row == 337) {
        crt_sprintf(line, format_row(c.text, row), {});
    } else {
        const auto speaker = row == 341 ? victim : team;
        const CrtArg args[]{rank_name(c.text, r.field_835260.at(speaker)),
                            CrtArg(r.names.at(speaker).bytes), CrtArg(text_row(c.text, name_row(card))),
                            CrtArg(r.names.at(victim).bytes)};
        crt_sprintf(line, format_row(c.text, row), args);
    }
    add_report(c, line);
    if (row != 341) post_major(c, line);
}

void kill_progress(StepContext& c, int team, const Building* building) {
    if (!building) return advance_tech(c, team, 1, 286);
    // 0x42c145. For a building alone the owner comparison at
    // 0x42c0f4 skips this path. A second target overwrites the owner.
    auto& a = c.step.alerts;
    const auto& rows = c.s.team_rows;
    auto name = [&](int t) { return CrtArg(std::span<const std::uint8_t>(rows.names.at(t).bytes)); };
    auto verb = a.text_909500 ? CrtArg(text_row(c.text, (a.text_909500 - game_text_base) / 80)) : CrtArg::null_pointer();
    const CrtArg args[]{rank_name(c.text, rows.field_835260.at(team)), name(team), verb, name(building->i16(0)),
                        building_name(c.text, building->u32(4))};
    crt_sprintf(a.scratch_90a9d0.bytes, "%s%s %s %ss %s", args);
    add_report(c, a.scratch_90a9d0.bytes);
    const auto type = building->i32(4);
    advance_tech(c, team, type == 6 ? 0 : type ? 2 : 4, 284);
}

// 0x420330, 0x42050a. Both notices use a local string. The major
// message has a shorter timer for the loss of the headquarters.
void loss_report(StepContext& c, int team, bool base) {
    const auto& r = c.s.team_rows;
    Record<256> line;
    const auto name = CrtArg(r.names.at(team).bytes);
    if (base) {
        const CrtArg args[]{rank_name(c.text, r.field_835260.at(team)), name};
        crt_sprintf(line.bytes, format_row(c.text, 279), args);
    } else {
        const CrtArg args[]{name};
        crt_sprintf(line.bytes, format_row(c.text, 280), args);
    }
    add_report(c.step.alerts, c.world, line.bytes);
    post_message(c.s, c.step.message, c.text, line.bytes, base ? 240 : 300);
}

void detonation_report(StepContext& c, std::int16_t team) {
    const auto& rows = c.s.team_rows;
    auto& alerts = c.step.alerts;
    const auto t = std::size_t(team);
    const CrtArg args[]{rank_name(c.text, rows.field_835260.at(t)), CrtArg(rows.names.at(t).bytes)};
    crt_sprintf(alerts.scratch_90a9d0.bytes, format_row(c.text, 38), args);
    add_report(alerts, c.world, alerts.scratch_90a9d0.bytes);
}

void self_destruct_report(StepContext& c, std::int16_t team) {
    const auto& rows = c.s.team_rows;
    auto& alerts = c.step.alerts;
    const auto t = std::size_t(team);
    c.world.field_9d5a20.at(t) = 1;
    const CrtArg args[]{rank_name(c.text, rows.field_835260.at(t)), CrtArg(rows.names.at(t).bytes)};
    crt_sprintf(alerts.scratch_90a9d0.bytes, format_row(c.text, 283), args);
    add_report(alerts, c.world, alerts.scratch_90a9d0.bytes);
}

void keep_vehicle_order(StepContext& context, std::int16_t unit, std::int16_t order, std::int16_t a, std::int16_t b,
                        std::int16_t x, std::int16_t y) {
    queue_order(context, unit, order, a, b, x, y);
}

void order_vehicle(StepContext& context, std::int16_t unit, std::int16_t order, std::int16_t a, std::int16_t b,
                   std::int16_t x, std::int16_t y) {
    vehicle_orders(context, unit, order, a, b, x, y);
}

void finish_step(StepContext& context, bool update_player) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (update_player) {
        update_local_player(context);
        queue.remap(0);
    }
    if (!palette.field_7ffe50) computer_pass(context);
    mark_frame(s); // 0x4190bc: 0x4011a0
    if (palette.field_7ffe50) step.editor.update(context); // 0x4190cb
    // 0x4190d0: the radar jamming countdown scrambles six rows of 0x85a760.
    auto& jam = s.field_4af678;
    if (std::int32_t(jam) > 0) {
        jam -= s.commands.field_90a26c;
        if (std::int32_t(jam) <= 0) {
            jam = 0;
            s.field_83a3f2 = 2;
        } else {
            s.field_668cce = 0;
            auto& seen = s.grid_85a760;
            for (int n = 0; n < 6; ++n) {
                const auto target = world.random.draw() & 0x7f;
                const auto source = world.random.draw() & 0x7f;
                const auto shift = world.random.draw() & 0x3f;
                for (std::uint32_t k = 0; k < 128; ++k)
                    seen[target * 128 + k] = s.field_aa2820.bytes[seen[source * 128 + ((k + shift) & 0x7f)]];
            }
        }
    }
    record(loop, "Drawing radar stuff...");
    if (screen.field_71a2d8 && screen.field_762f54) radar_overlay(context); // 0x4191d6
    mark_frame(s); // 0x4199a7: 0x4011a0
    if (loop.pause == 1) {
        // 0x4199ba: the pause menu, GameText rows 9..12 centred on 0x13c in
        // the large font.
        queue.rectangle(0xd0, 0xc0, 0x1a8, 0x118, -1);
        for (unsigned i = 0; i < 4; ++i) {
            const auto line = text_row(text, 9 + i);
            const auto width = std::int32_t(text_width(step.fonts, line));
            queue.text(step.fonts, line, step.bank_66cdb8, std::int16_t(0x13c - std::int16_t(width / 2)),
                       std::int16_t(0x1450 + 20 * i));
        }
        world.flag_6df3d4 = 1;
        auto& input = s.input;
        const auto x = std::int16_t(input.x);
        if (input.pressed == 1 && x >= 0xdc && x <= 0x1b4) {
            const auto choice = (std::int32_t(std::int16_t(input.y)) - 0xdc) / 20; // truncates toward zero
            if (choice == 0) loop.pause = 0;
            if (choice == 1) s.field_9e2d84 = 0xffffffff;
            if (choice == 2) {
                s.reset.counters_40f5f6[8].at(std::size_t(std::int16_t(s.field_668ccc))) = 1; // 0x9d6310
                if (std::int16_t(s.field_803c40) > 1)
                    throw std::runtime_error("Unported unit dump at 0x419b3b");
            }
        }
    }
    mark_frame(s); // 0x419bc0: 0x4011a0
    record(loop, "DrawMessage().");
    draw_message(context); // 0x41fb20
    record(loop, "DrawMajorMessage().");
    draw_major_message(context); // 0x41fd80
    record(loop, "DrawConsoleMessages().");
    draw_console_messages(context); // 0x419c7d
    queue.bottom(std::int16_t(screen.field_85e774)); // 0x493090
    step.field_4d858c = 0xe;
    if (screen.field_71a2d8 && s.field_668cce != 1) {
        // 0x419da8: the view outline on the radar, from the 0x77b770 cells
        // at the camera and 129 cells before the far corner.
        const auto camx = std::int32_t(std::int16_t(s.field_7168ce)), camy = std::int32_t(std::int16_t(s.field_71693e));
        const auto near_cell = camx * 128 + camy;
        const auto far_cell = (std::int32_t(std::int16_t(screen.field_80315c)) + camx) * 128 +
                              std::int16_t(screen.field_7166a4) + camy - 129;
        auto cell = [&](std::int32_t index) {
            if (index < 0 || std::size_t(index) >= world.mission.inverse.size())
                throw std::runtime_error("Radar view cell outside 0x77b770 at 0x419dc9");
            return world.mission.inverse[std::size_t(index)];
        };
        const auto a = cell(near_cell), b = cell(far_cell);
        const auto x1 = std::int16_t(a >> 16), y1 = std::int16_t(a);
        const auto x2 = std::int16_t(b >> 16), y2 = std::int16_t(b);
        if (x1 >= 0 && y1 >= 0 && x2 <= 0x80 && y2 <= 0x80)
            queue.rectangle(std::int16_t(screen.field_66cdc8 + x1), std::int16_t(screen.field_66d194 + y1),
                            std::int16_t(screen.field_66cdc8 + x2), std::int16_t(screen.field_66d194 + y2), 1); // 0x493550
    }
    record(loop, "Update Credits");
    update_credits(context); // 0x419e73
    step.field_4d858c = 0xe;
    record(loop, "Draw Power");
    draw_power(context); // 0x41a097
    draw_timers(context); // 0x41a543
    if (std::int16_t(s.field_803c40) >= 1 && s.field_4aee00 == 1) power_up_drop(context); // 0x41a7d0
    draw_contracts(context); // 0x41a9a3
    step.field_4d858c = 0xe;
    finish_step(context); // 0x41bb12
}

void lights(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto& count = step.field_4b5664;
    auto add = [&](std::int32_t x, std::int32_t y, std::int32_t b, std::int32_t c, std::int32_t d) {
        if (count >= step.lights_9e0c10.size()) throw std::runtime_error("Light outside 0x9e0c10 at 0x425bb4");
        auto& light = step.lights_9e0c10[count];
        light.set32(0, std::uint32_t(x));
        light.set32(4, std::uint32_t(y));
        light.set32(0xc, std::uint32_t(b));
        light.set32(0x10, std::uint32_t(c));
        light.set32(0x14, std::uint32_t(d));
        light.set32(8, 0);
        if (++count > 199) count = 199;
        step.lights_9e0c10[count].set32(0, 0xffffffff);
    };
    const auto camx = std::int32_t(std::int16_t(s.field_7168ce)), camy = std::int32_t(std::int16_t(s.field_71693e));
    const auto half_w = std::int32_t(std::int16_t(std::int16_t(screen.field_80315c) / 2));
    const auto half_h = std::int32_t(std::int16_t(std::int16_t(screen.field_7166a4) / 2));
    // Within 14 cells of the view centre.
    auto near = [&](std::int32_t x, std::int32_t y) {
        auto dx = (x >> 5) - half_w - camx, dy = (y >> 5) - half_h - camy;
        if (dx < 0) dx = -dx;
        if (dy < 0) dy = -dy;
        return dx <= 14 && dy <= 14;
    };
    // 0x4259e4: eight rows of eight, each entry once, while the first is
    // still at its initial 30.
    if (step.field_4b5c20[0] == 0x1e)
        for (unsigned i = 0; i < 64; ++i) {
            step.field_4b5c20[i] += step.field_4b5c20[i] / 2;
            step.field_4b5d20[i] += step.field_4b5d20[i] / 2;
        }
    if (step.field_4afbb4 > 0 && !--step.field_4afbb4) {
        step.field_66cd60 = std::uint16_t(step.field_9094b0);
        if (step.palette_66cd44.size() < 0x300) throw std::runtime_error("Palette block missing at 0x425a4c");
        for (unsigned i = 0; i < 0x300; ++i) step.palette_66cd44[i] = std::uint8_t(step.palette_66cd44[i] >> 2);
        // 0x494ac0 is a bare RET.
        world.flag_6df3d4 = 1;
        for (unsigned i = 0; i < 0x300; ++i) step.palette_66cd44[i] = std::uint8_t(step.palette_66cd44[i] << 2);
    }
    const auto variant = std::int16_t(step.field_66cd60);
    const bool dark = variant == 2 || variant == 3;
    queue.tint(dark ? 6 : 0, 0x10); // 0x493110
    if (dark)
        for (std::int32_t i = 0; i <= std::int16_t(s.field_83a402); ++i) {
            world.random.draw(); // 0x425ad8, unused
            if (std::size_t(i) >= world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x425add");
            const auto& b = world.buildings[std::size_t(i)];
            if (!b.i32(0) || b.i32(4) == 6 || b.i32(4) == 14) continue;
            auto px = (b.i32(0x20) << 5) / 2 + (b.i32(0x18) << 5);
            auto py = (b.i32(0x24) << 5) / 2 + (b.i32(0x1c) << 5);
            if (!near(px, py)) continue;
            add(px - camx * 32, py - camy * 32, 0x20, 0x3c, 0x1c);
        }
    if (!(world.field_6df3b0 & 1))
        for (unsigned i = 0; i < 3; ++i) {
            const auto vx = step.field_4b5bf0[i], vy = step.field_4b5c08[i];
            const auto x = step.field_4b5bc0[i] += vx;
            const auto y = step.field_4b5bd8[i] += vy;
            if (x < -192 || x > 0x10c0) step.field_4b5bf0[i] = -vx;
            if (y < -192 || y > 0x10c0) step.field_4b5c08[i] = -vy;
        }
    if (dark)
        for (std::int32_t i = 0; i <= std::int16_t(s.field_6e5b38); ++i) {
            const auto r = std::int32_t(world.random.draw() & 3);
            if (std::size_t(i) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x425cdd");
            const auto& u = world.units[std::size_t(i)];
            if (!u.i16(0) || !u.i16(0xc) || !u.i16(0x65c) || u.i16(0) != std::int16_t(s.field_668ccc)) continue;
            auto x = u.i32(0x18) >> 16, y = u.i32(0x1c) >> 16;
            if (!near(x, y)) continue;
            x -= camx * 32;
            y -= camy * 32;
            add(x, y, 0x20, 0x30, 0x18 - r);
            redraw_area(loop, world, std::int16_t(std::int16_t(s.field_7168ce) + ((x - 0x30) >> 5)),
                        std::int16_t(std::int16_t(s.field_71693e) + ((y - 0x30) >> 5)), 3, 3);
        }
    bool stopped = false; // 0x42625a leaves the object loop
    for (std::int32_t i = 0; !stopped && i <= std::int16_t(s.field_804310); ++i) {
        if (std::size_t(i) >= world.slots.size()) throw std::runtime_error("Object outside 0x71b600 at 0x425e76");
        const auto& o = world.slots[std::size_t(i)];
        if (!o.i32(0) || o.i32(0xac) > 0) continue;
        const auto type = o.i32(4);
        auto x = o.i32(0x10) >> 16, y = o.i32(0x14) >> 16;
        auto relative = [&] {
            if (!near(x, y)) return false;
            x -= camx * 32;
            y -= camy * 32;
            return true;
        };
        if (type == 29) {
            const auto phase = o.i32(0x8c);
            if (phase >= 0 && phase <= 7) {
                auto& light = step.lights_9e0c10[0];
                light.set32(0, std::uint32_t(half_w << 5));
                light.set32(0xc, 0x20);
                light.set32(4, std::uint32_t(half_h << 5));
                light.set32(0x10, std::uint32_t(((std::int16_t(screen.field_80315c) + 2) / 2) << 5));
                auto d = phase - 3;
                if (d < 0) d = -d;
                light.set32(8, 2);
                light.set32(0x14, std::uint32_t(4 - d));
                if (!count) {
                    count = 1;
                    step.lights_9e0c10[1].set32(0, 0xffffffff);
                }
            }
            stopped = true;
        } else if (type == 11 || type == 4) {
            const auto a = std::min(o.i32(0x30), 0x4b);
            if (!relative()) continue;
            world.random.draw(); // 0x4261d1, unused
            if (a / 2 < 0x18) queue.boom(step.bank_66cdc0, std::int16_t(a / 2), std::int16_t(x - 0x40), std::int16_t(y - 0x50));
            redraw_area(loop, world, std::int16_t(std::int16_t(s.field_7168ce) + ((x - 0x4b) >> 5)),
                        std::int16_t(std::int16_t(s.field_71693e) + ((y - 0x4b) >> 5)), 4, 4);
        } else if (type == 2 || type == 39 || type == 35) {
            if (!relative()) continue;
            const auto r = std::int32_t(world.random.draw() & 1);
            if (type == 35) queue.glow(std::int16_t(x), std::int16_t(y), std::int16_t(r + 8), std::int16_t(8 - r), 7);
        } else if (type == 3) {
            const auto a = std::min(o.i32(0x30), 0x4b);
            if (!relative()) continue;
            world.random.draw(); // 0x425f70, unused
            queue.glow(std::int16_t(x), std::int16_t(y), 8, std::int16_t(std::max(10 - a, 0)), 2);
        } else if (type == 41) {
            const auto a = std::min(o.i32(0x30), 14);
            if (!relative()) continue;
            queue.glow(std::int16_t(x), std::int16_t(y), 0x11, std::int16_t(std::clamp(30 - a, 0, 12)), 5);
        }
    }
    for (std::int32_t i = 0; i <= std::int16_t(s.field_6e5b38); ++i) {
        if (std::size_t(i) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x426326");
        auto& u = world.units[std::size_t(i)];
        if (!u.i16(0)) continue;
        const auto v = u.u32(0x9c);
        if (!v || u.i16(2) == 37) continue;
        u.set32(0x9c, 0);
        if (!u.i16(0x65c)) continue;
        add((std::int32_t(v) >> 16) - camx * 32, std::int32_t(v & 0xffff) - camy * 32, 0x20, 0x2a, 0x24);
    }
}

// 0x426600: a unit's frame with its marker, shading and name. The marker
// is drawn only for the first call per unit (0x4af900 holds the last unit);
// x and y are words and may be moved by the recoil at 0x4268e6.
void draw_unit_sprite(StepContext& context, std::int16_t id, std::uint32_t bank, std::int16_t frame,
                      std::int16_t x, std::int16_t y) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (id < 0 || std::size_t(id) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x42661d");
    auto& u = world.units[std::size_t(id)];
    const auto lift = std::int16_t((u.i32(0x38) >> 13) + 1);
    const auto flags = u.u32(0x688);
    if ((flags & 4) && !(flags & 8)) {
        if (step.field_4af900 != std::uint32_t(std::int32_t(id))) {
            const auto sx = std::int32_t(x) - ((0x40 - std::int32_t(u.i16(0x662))) >> 1);
            const auto sy = std::int32_t(u.i16(0x664)) + std::int32_t(y) - 0x60;
            queue.animation(std::uint32_t(panels.overlays.banks[0]), 0, std::int16_t(sx), std::int16_t(sy)); // 0x70e360
            const auto tx = (sx - 16) >> 5, ty = (sy - 16) >> 5;
            redraw_area(loop, world, std::int16_t(s.field_7168ce) + tx - 1, std::int16_t(s.field_71693e) + ty - 1, 4, 7);
        }
        step.field_4af900 = std::uint32_t(std::int32_t(id));
        return;
    }
    u.set16(0x660, std::uint16_t(u.i16(0x660) - lift));
    const bool same = step.field_4af900 == std::uint32_t(std::int32_t(id));
    if (!same) {
        // 0x4266ec: the marker under the unit, by type (0x426e8c/0x426ec8).
        std::int32_t dx = -8, dy = -6, marker_frame = 0;
        std::uint32_t marker = 0;
        const auto type = std::int32_t(u.i16(2));
        auto standard = [&] { marker = step.bank_66d900; dx = -999; };
        switch (type) {
        case 2: case 3: case 4: case 6: case 8: case 10: standard(); break;
        case 13: case 14: case 15: dx = 2; dy = -15; marker = step.bank_804064; break;
        case 16: dx = -7; dy = 6; marker = step.bank_804064; break;
        case 17: dx = -16; dy = 8; marker = step.bank_804064; break;
        case 19: dx = -18; dy = -4; marker = step.bank_8046e0; break;
        case 20: dx = -999; break;
        case 21: dx = -8; dy = 4; marker = step.bank_804064; break;
        case 33: case 34: case 35: case 36: case 37: case 38: dx = -24; dy = -10; marker = step.bank_8046e0; break;
        case 42:
            if (s.team_rows.field_6df140.at(std::size_t(u.u16(0) & 7))) standard();
            break;
        default: standard(); break;
        }
        if (marker) {
            auto px = (u.i32(0x18) >> 16) - std::int32_t(std::int16_t(s.field_7168ce)) * 32 + dx;
            auto py = (u.i32(0x1c) >> 16) - std::int32_t(std::int16_t(s.field_71693e)) * 32 + dy;
            if (dx == -999) {
                px = std::int32_t(x) + 2;
                py = std::int32_t(y) + 2;
                marker = bank;
                marker_frame = frame;
            }
            auto put = [&] { queue.animation4(marker, std::int16_t(marker_frame), std::int16_t(px), std::int16_t(py)); }; // 0x493790
            if (!u.i16(0x652)) {
                put();
            } else {
                if (u.i16(0x654) < 20) put();
                if (u.i16(0x654) > 20 && u.u16(0) == s.field_75ba10) put();
            }
        }
    }
    step.field_4af900 = std::uint32_t(std::int32_t(id));
    if (same) {
        if (u.i16(0x6cc)) return;
        // 0x4268d2: recoil along the turret direction.
        auto shots = u.i32(0x67c);
        if (shots > 0 && u.i16(2) < 0x21) {
            const auto at = std::size_t(u.i32(0x50) >> 16) * 16;
            if (at + 4 > world.tables.sine.bytes.size()) throw std::runtime_error("Direction outside 0x4b9e88 at 0x4268f2");
            const auto cx = std::int32_t(world.tables.sine.u32(unsigned(at)) << 2) >> 16;
            const auto cy = std::int32_t(world.tables.cosine.u32(unsigned(at)) << 2) >> 16;
            --shots;
            x = std::int16_t(x - cx);
            u.set32(0x67c, std::uint32_t(shots));
            y = std::int16_t(y + cy / 2);
        }
    }
    const auto raised = std::int16_t(y - lift);
    const bool moving = u.i32(0x2c) || u.i32(0x30);
    const auto ox = std::int32_t(u.i32(0x2c) << 3) >> 16, oy = std::int32_t(u.i32(0x30) << 3) >> 16;
    auto trail = [&](std::int32_t first, std::int32_t second, bool lifted) {
        // Two shaded copies behind a fast unit (flags 0x401).
        if (!(u.u32(0x688) & 0x401) || !moving) return false;
        auto bx = std::int32_t(x) - ox;
        auto by = std::int32_t(y) - oy - (lifted ? lift : 0);
        queue.shaded(bank, frame, std::int16_t(bx), std::int16_t(by), std::int16_t(first));
        bx -= ox;
        by -= oy;
        queue.shaded(bank, frame, std::int16_t(bx), std::int16_t(by), std::int16_t(second));
        return true;
    };
    if (!u.i16(0x652)) {
        const auto f = u.u32(0x688);
        if (f & 0x40) {
            if (!moving) {
                queue.animation(bank, frame, x, raised);
                queue.animation4(bank, frame, x, raised);
            } else {
                queue.animation4(bank, frame, x, raised);
            }
        } else if (f & 0x4000) {
            queue.animation(bank, frame, x, raised);
            queue.animation4(bank, frame, x, raised);
        } else if (f & 0x8000) {
            queue.animation4(bank, frame, x, raised);
        } else {
            queue.animation(bank, frame, x, raised);
        }
        trail(5, 2, true);
    } else {
        const auto f = u.u32(0x688);
        if (f & 0x40) {
            if (!moving) queue.animation(bank, frame, x, raised);
            queue.animation4(bank, frame, x, raised);
            return;
        }
        const auto fade = u.i16(0x654);
        if (fade < 20) {
            if (f & 0x8000) {
                queue.animation4(bank, frame, x, raised);
            } else {
                queue.animation(bank, frame, x, raised);
                if (u.u32(0x688) & 0x4000) queue.animation4(bank, frame, x, raised);
            }
            trail(5, 2, false);
            return;
        }
        if (fade >= 0x7f) {
            const auto local = std::size_t(std::int16_t(s.field_668ccc));
            if (u.u16(0) != s.field_75ba10 && !s.reset.counters_40f5f6[2].at(local)) return; // 0x9094c0
            queue.shaded(bank, frame, x, raised, 6);
            trail(3, 1, true);
            return;
        }
        auto c = std::int32_t(fade) - 20;
        if (c > 100) c = 100;
        if (c < 0) c = 0;
        auto level = (100 - c) / 7;
        if (u.u16(0) == s.field_668ccc && level < 6) level = 6;
        queue.shaded(bank, frame, x, raised, std::int16_t(level));
        trail(level / 2, level / 4, true);
    }
    // 0x426e05: the owner's name over the unit in mode 2.
    const auto team = u.i16(0);
    if (world.mode_83e4d0 != 2 || team <= 0 || team > 6) return;
    if (u.i16(0x652) && u.i16(0x654) >= 20) return;
    const auto& name = s.team_rows.names[std::size_t(team & 7)].bytes;
    const auto end = std::find(name.begin(), name.end(), 0);
    if (end == name.end() || end - name.begin() > 35) throw std::runtime_error("Team name overflows the buffer at 0x426e4a");
    if (end == name.begin()) throw std::runtime_error("Uninitialized byte after an empty name at 0x4945a0");
    if (x <= 0 || x >= 600) return;
    std::vector<std::uint8_t> buffer(name.begin(), end + 1);
    queue.text(step.fonts, buffer, step.bank_6683e0, x, std::int16_t(y - lift - 16)); // 0x4945a0
}

void unit_smoke(StepContext& context, std::int16_t id) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    if (id < 0 || std::size_t(id) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x425839");
    auto& u = world.units[std::size_t(id)];
    if (!u.i16(0) || !u.i16(0xc) || !u.i16(0x65c)) return;
    const auto type = u.i16(2);
    if (type < 0 || std::size_t(type) >= world.tables.units.size()) throw std::runtime_error("Unit type outside 0x4c0858 at 0x425873");
    if (!world.tables.units[std::size_t(type)].i16(0x1c)) return;
    if (!u.i16(0x6cc)) {
        // 0x425890: at a third of full strength the damage rectangle goes
        // to 0x494990 and 0x494970, which are both a bare RET.
        const auto third = std::int16_t(u.i16(0x14) / 3);
        if (std::int32_t(std::uint32_t(std::int32_t(third)) << 16) < u.i32(0x10)) return;
        return;
    }
    auto si = std::int16_t(u.i16(0x664) / 2);
    si = std::int16_t(si - std::int16_t((u.u32(0x10) >> 6) & 7));
    si = std::int16_t(si + u.i16(0x660));
    auto cx = std::int16_t(u.i16(0x65e) + u.i16(0x662) / 2);
    cx = std::int16_t(cx + std::int16_t(world.field_6df3b0 & 7));
    cx = std::int16_t(cx + (si & 3) - 5);
    if (cx < -32 || si < -32 || cx >= 640 || si >= 480) return;
    cx = std::int16_t(cx + (s.field_7168ce << 5));
    si = std::int16_t(si + (s.field_71693e << 5));
    world.create(0x1a, 1, cx, si, -1, -1);
}

namespace {
struct SelectionFrame {
    std::int32_t left, top, right, bottom;

    void corners(DrawQueue& queue, std::uint32_t bank) const {
        queue.animation(bank, 0, std::int16_t(left), std::int16_t(top));
        queue.animation(bank, 1, std::int16_t(right - 12), std::int16_t(top));
        queue.animation(bank, 2, std::int16_t(left), std::int16_t(bottom - 5));
        queue.animation(bank, 3, std::int16_t(right - 12), std::int16_t(bottom - 5));
    }

    // 0x430e90(maximum, current, left, top, right, bottom). The bar uses
    // the bottom coordinate only. The two divisions are signed, after the
    // low dword of IMUL. Only the arguments to 0x4935e0 narrow to words.
    std::uint32_t health(DrawQueue& queue, std::int32_t maximum, std::int32_t current) const {
        const auto x = left + 10;
        const auto y = bottom - 3;
        const auto width = right - x - 15;
        auto box = [&](int dx, int dy, std::int32_t w, int h, int colour) {
            queue.box(std::int16_t(x + dx), std::int16_t(y + dy), std::int16_t(w),
                      std::int16_t(h), std::int16_t(colour));
        };
        box(0, 0, width + 2, 4, 1);
        box(1, 1, width, 2, 0x8c);
        box(1, 1, width, 1, 0x96);
        box(0, 4, width + 2, 1, 0x9f);
        const auto product = std::int32_t(std::uint32_t(current) * std::uint32_t(width));
        if (!maximum || (product == INT32_MIN && maximum == -1))
            throw std::runtime_error("Divide error at 0x430f34");
        const auto filled = product / maximum;
        const bool high = filled > (2 * width) / 3;
        const bool low = filled < width / 3;
        const auto edge = high ? 0x35 : low ? 0x10 : 0x36;
        box(1, 1, filled, 2, high ? 6 : low ? 12 : 10);
        box(1, 1, filled, 1, edge);
        box(1, 1, 1, 2, edge);
        // Return address left by the last CALL 0x4935e0.
        return high ? 0x430f8c : low ? 0x430fe7 : 0x431033;
    }
};

// 0x431e7c..0x4321df, after every building's cached label X was cleared.
void draw_selected_building(StepContext& context, Building& b) {
    auto& s = context.s;
    auto& step = context.step;
    const auto& screen = context.screen;
    auto& queue = context.queue;
    const auto ox = std::int16_t(screen.field_85e76a), oy = std::int16_t(screen.field_85e768);
    const auto camx = std::int16_t(s.field_7168ce), camy = std::int16_t(s.field_71693e);
    const auto x = (b.i32(0x18) - camx) * 32 + ox;
    const auto y = (b.i32(0x1c) - camy) * 32 + oy;
    const SelectionFrame frame{x, y - 2, x + b.i32(0x20) * 32 - 4, y + b.i32(0x24) * 32 - 2};
    frame.corners(queue, step.bank_834f8c);
    step.drag.building = frame.health(queue, b.i32(0x58), b.i32(0x54) >> 16);

    auto& label = step.label_4dc498.bytes;
    const CrtArg args[]{building_name(context.text, b.u32(4))};
    const auto own = b.i32(0) == std::int16_t(s.field_668ccc);
    crt_sprintf(label, own ? "%s" : format_row(context.text, 291), args);
    if (std::int16_t(step.field_4c1db8) > 0) {
        const unsigned n = step.field_4c1db8;
        if (n + 1 >= label.size()) throw std::runtime_error("Building label outside 0x4dc498 at 0x43208a");
        label[n] = '-';
        label[n + 1] = 0;
    }
    auto visible = [&](int px, int py, int margin) {
        return px >= ox && px + margin < std::int16_t(screen.field_762f60) &&
               py >= oy && py + 10 < oy + std::int16_t(screen.field_7166a4) * 32;
    };
    auto draw = [&](int px, int py, int dy, int columns, std::uint32_t esi) {
        // 0x43212e and 0x4321d7 both reach PUSH ESI at 0x41e92b.
        step.drag.building = esi;
        queue.text(step.fonts, label, step.bank_6683e0, std::int16_t(px), std::int16_t(py + dy));
        redraw_area(context.loop, context.world, camx + (px >> 5), camy + (py >> 5), columns, 2);
    };
    if (visible(x, y - 8, 20)) {
        b.set32(0xb8, x);
        b.set32(0xbc, y - 8);
        if (b.i32(0x20) > 2) draw(x, y - 8, -3, 5, s.field_66d418 * 0xe0u);
    }
    if (b.i32(0x5c)) {
        crt_sprintf(label, format_row(context.text, 292), {});
        const auto px = frame.right - 72; // EBP-4 keeps the right tile edge minus 10.
        if (visible(px, y + 4, 10)) draw(px, y + 4, 0, 3, std::uint32_t(px >> 5));
    }
}
}

void draw_sorted(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    queue.bottom(std::int16_t((screen.field_7166a4 << 5) + screen.field_85e768)); // 0x493090
    s.field_4d857c = 1;
    const auto local = std::int16_t(s.field_668ccc);
    const auto players = std::int16_t(settings.field_5474a0);
    const auto multi = std::int16_t(s.field_803c40) > 1;
    const auto mode = options.mode; // 0x719fa4
    const auto camx = std::int32_t(std::int16_t(s.field_7168ce)), camy = std::int32_t(std::int16_t(s.field_71693e));
    const auto width = std::int32_t(std::int16_t(screen.field_80315c)), height = std::int32_t(std::int16_t(screen.field_7166a4));
    const auto ox = std::int32_t(std::int16_t(screen.field_85e76a)), oy = std::int32_t(std::int16_t(screen.field_85e768));
    for (std::int32_t n = 0; n < list.count; ++n) {
        const auto entry = list.order.at(std::size_t(n));
        if (entry < 0 || entry >= 450) throw std::runtime_error("Draw list entry outside 450 at 0x4310b3");
        const auto id = list.index[std::size_t(entry)];
        const auto kind = list.kind[std::size_t(entry)];
        if (kind == 0) {
            if (id < 0 || std::size_t(id) >= world.slots.size()) throw std::runtime_error("Object outside 0x71b600 at 0x4310e9");
            auto& o = world.slots[std::size_t(id)];
            if (o.i32(0x98)) {
                if (o.i32(0)) {
                    ObjectView view(s, world, screen);
                    world.draw_callback(id, queue, settings.field_5474a0, &context); // 0x431102
                    const auto type = o.i32(4);
                    if (type != 11 && type != 32 && type != 4) world.mark_cells(o);
                }
                if (o.i32(0x98)) continue;
            }
            if (!o.i32(0)) continue;
            const auto height_px = o.i32(0x5c) >> 18;
            auto x = (o.i32(0x10) >> 16) - camx * 32;
            auto y = (o.i32(0x14) >> 16) - camy * 32 - height_px;
            if (x < 0 || y < 0 || (width - 1) * 32 <= x || (height - 1) * 32 <= y) continue;
            x += ox;
            y += oy;
            queue.pixel(x, y, std::uint16_t(o.u32(0x30))); // 0x493700
            if (players == 3) {
                // 0x431232: the shadow test compares screen positions with the view size.
                const auto ground = y + height_px;
                if (x >= 0 && ground >= 0 && (width - 1) * 32 > x && (height - 1) * 32 > ground)
                    queue.pixel(x, ground, 0x10);
            }
            redraw_area(loop, world, std::int16_t(o.i32(0x10) >> 21),
                        std::int16_t(((o.i32(0x14) >> 16) - height_px) >> 5), 1, std::int16_t((height_px >> 5) + 2));
        } else if (kind == 1) {
            if (id < 0 || std::size_t(id) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x4312a4");
            auto& u = world.units[std::size_t(id)];
            const auto team = u.i16(0);
            if (team == local) step.field_4d8580 = players != 2 && step.field_66cd60 == 1;
            else step.field_4d8580 = players > 1;
            if (step.field_66cd60 == 4) step.field_4d8580 = 1;
            if (multi || mode) {
                const bool flagged = (u.u32(0x688) & 0x2000) && u.i16(0x26);
                bool colour = multi || mode == 1;
                std::int32_t base = team;
                if (flagged && (team != local || (world.field_6df3b0 & 8))) base = u.i16(0x26);
                if (colour) queue.remap(std::int16_t((base & 7) + (u.i16(4) & 1) * 8)); // 0x4930d0
            }
            u.set16(0x65c, 0);
            if (u.i16(0)) {
                unit_smoke(context, id); // 0x425820
                draw_unit(context, id);
            }
            queue.remap(0);
            if (u.i16(0) > 0 && u.i16(0) <= 6 && u.i16(0xc) && u.i16(0x65c)) {
                // 0x431449: bars and status markers from 0x83a340 (0x493920 has the
                // layout of 0x493970), hidden for a faded or cloaked enemy unless
                // 0x9094c0 is set for the local team.
                const auto marks = step.bank_83a340;
                const auto me = s.field_668ccc;
                auto hidden = [&] {
                    const auto reveal = s.reset.counters_40f5f6[2].at(std::size_t(std::int16_t(me)));
                    bool h = u.i16(0x654) > 0x78 && u.u16(0) != me && !reveal;
                    if ((u.u32(0x688) & 4) && u.u16(0) != me && !reveal) h = true;
                    return h;
                };
                auto put = [&](std::int32_t frame, std::int32_t px, std::int32_t py) {
                    queue.animation(marks, std::int16_t(frame), std::int16_t(px), std::int16_t(py));
                };
                auto eighth = [](std::int16_t v) { return std::int32_t(std::int16_t(v >> 3)); };
                std::int32_t left = u.i16(0x65e);
                if (u.i16(2) == 0x14) left += 0x20;
                const std::int32_t top = std::int32_t(u.i16(0x660)) - 9;
                if (!hidden()) {
                    const auto level = u.i16(0xae);
                    if (level > 0)
                        put(std::int32_t(level) + 8, eighth(u.i16(0x662)) + u.i16(0x666) + left + 1,
                            eighth(u.i16(0x664)) + top + 9);
                    if ((u.u32(0x688) & 0x21f00) || u.i16(0x676) > 0)
                        put(0x11, eighth(u.i16(0x662)) + left, eighth(u.i16(0x664)) + top + 10);
                    if ((u.u32(0x688) & 0x2000) && !u.i16(0x26))
                        put(0x11, eighth(u.i16(0x662)) + left, eighth(u.i16(0x664)) + top + 10);
                }
                if (!hidden()) {
                    // 0x431626: the status icons in a row.
                    const std::int32_t row_y = eighth(u.i16(0x664)) + u.i16(0x660);
                    std::int32_t xs = std::int32_t(std::int16_t(u.i16(0x666) / 8)) + eighth(u.i16(0x662)) + u.i16(0x65e);
                    if (u.i16(2) == 0x14) xs += 0x20;
                    const auto f = u.u32(0x688) & 0xff;
                    const bool dim = (world.field_6df3b0 & 3) >= 2;
                    if (f & 8) put(6, xs, row_y);
                    if (f & 1) put(8, xs + 7, row_y);
                    if (f & 2) put(7, xs + 14, row_y);
                    if ((f & 0x10) && (u.i16(0x694) > 1000 || !dim)) put(0xd, xs + 0x15, row_y);
                    if ((f & 0x20) && (u.i16(0x696) > 1000 || !dim)) put(0xe, xs + 0x1c, row_y);
                    const auto ty = row_y >> 5;
                    auto h = ((row_y + 8) >> 5) - ty + 1;
                    if (f & 0x80) {
                        if (u.i16(0x69a) > 600 || !dim) put(0x10, xs, std::int16_t(row_y + 7));
                        h = ((row_y + 16) >> 5) - ty + 1;
                    }
                    redraw_area(loop, world, std::int16_t(std::int16_t(xs >> 5) + std::int16_t(s.field_7168ce)),
                                std::int16_t(std::int16_t(ty) + std::int16_t(s.field_71693e)), 3, h);
                }
            }
            if (u.i16(0x65c) && u.i16(0x66a) >= 3) {
                // 0x4317e3: redraw the cells under the drawn frame.
                const auto x0 = std::int32_t(std::int16_t(u.i16(0x65e) >> 5)) + std::int16_t(s.field_7168ce);
                const auto y0 = std::int32_t(std::int16_t(u.i16(0x660) >> 5)) + std::int16_t(s.field_71693e) - 1;
                const auto h = ((std::int32_t(u.i16(0x664)) + 0x1f) >> 5) + (u.i32(0x38) >> 18) + 2;
                const auto w = ((std::int32_t(u.i16(0x662)) + 0x1f) >> 5) + 2;
                redraw_area(loop, world, x0, y0, w, h);
            }
            step.field_9d65b0.at(std::size_t(id)) = u.i32(0x1c) >> 16;
            s.reset.field_9d6880.at(std::size_t(id)) = u.i32(0x18) >> 16;
            s.reset.field_9d6010.at(std::size_t(id)) = std::int32_t(((u.u32(0x50) & 0xffff0000u) << 8) |
                std::uint32_t(std::int32_t(u.i16(0x656))) | (u.u32(0x34) & 0xff0000u));
            step.field_4d8580 = players > 1;
        } else if (kind == 2) {
            const auto bank = list.bit_bank[std::size_t(entry)];
            const auto x = list.bit_x[std::size_t(entry)], y = list.bit_y[std::size_t(entry)];
            const auto frame = list.bit_frame[std::size_t(entry)];
            if (id == -2) queue.animation4(bank, frame, x, y); // 0x493790
            else queue.animation(bank, frame, x, y);          // 0x493970
            if (bank == step.bank_853024 && step.field_753854 == 1) queue.animation4(bank, 1, x, y);
        }
    }
    s.field_4d857c = 0;
    for (std::int32_t i = 0; i <= std::int16_t(s.field_6e5b38); ++i) {
        if (std::size_t(i) >= world.units.size()) throw std::runtime_error("Unit outside 0x67fe10 at 0x431970");
        auto& u = world.units[std::size_t(i)];
        if (!u.i16(0) || !u.i16(0xc) || !u.i16(0x65c)) continue;
        // 0x431993: the frame's corners (0x4932f0 has the layout of 0x493970).
        auto eighth = [](std::int16_t v) { return std::int32_t(std::int16_t(v / 8)); };
        std::int32_t left = eighth(u.i16(0x662)) + u.i16(0x65e);
        std::int32_t right = std::int32_t(u.i16(0x666)) + left;
        const std::int32_t top = eighth(u.i16(0x664)) + u.i16(0x660);
        const std::int32_t bottom = std::int32_t(u.i16(0x668)) + top;
        const auto inset = eighth(u.i16(0x666));
        left += inset;
        right -= inset;
        if (u.i16(2) == 0x14) {
            left += 0x20;
            right -= 0x20;
        }
        const SelectionFrame frame{left, top, right, bottom};
        auto selected = [&](bool label) {
            if (u.i16(0) == 0x63) u.set16(0, s.field_668ccc);
            frame.corners(queue, step.bank_834f8c);
            frame.health(queue, u.i16(0x14), u.i32(0x10) >> 16);
            if (!label || u.u16(0) != s.field_668ccc || u.u16(2) > 1 || u.i16(0xc4) <= 0) return;
            const auto x = u.i16(0x65e);
            const auto y = u.i16(0x660) + u.i16(0x668) - 6;
            if (x > 0 && x + 50 < 640 && y > 0 && y + 10 < 480)
                queue.text(step.fonts, literal("Loaded"), step.bank_6683e0, x, std::int16_t(y)); // 0x4b8220
        };
        if (!s.team_rows.field_6dd208) {
            if (std::int16_t(s.field_78bd70) == i && s.field_834f90 == 3) selected(true);
        } else {
            for (std::int32_t k = 0; k < std::int16_t(s.team_rows.field_6dd208); ++k) {
                const auto v = s.selection(k);
                if (v != 0xffff && std::int16_t(v) == i && s.field_834f90 == 3) selected(false);
            }
        }
        // 0x431d68: the blinking corners while +0x66c counts down.
        const auto blink = u.u16(0x66c);
        if (!blink) continue;
        if (!(blink & 8)) frame.corners(queue, step.bank_834f8c);
        const auto left_time = std::int16_t(blink - s.field_6df0f8);
        u.set16(0x66c, left_time < 0 ? 0 : std::uint16_t(left_time));
    }
    for (std::int32_t i = 0; i <= std::int16_t(s.field_83a402); ++i) {
        if (std::size_t(i) >= world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x431e33");
        world.buildings[std::size_t(i)].set32(0xb8, 0xffffffffu);
    }
    const auto selected = std::int16_t(s.field_66d418);
    if (selected == -1 || s.field_834f90 != 1) return;
    if (selected < 0 || std::size_t(selected) >= world.buildings.size()) throw std::runtime_error("Building outside 0x805df0 at 0x431e6e");
    if (!world.buildings[std::size_t(selected)].i32(0)) return;
    draw_selected_building(context, world.buildings[std::size_t(selected)]);
}

void draw_bits(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    const auto& h = panels.overlays.horizontal;
    const auto& v = panels.overlays.vertical;
    auto bank = [&](unsigned slot) { return std::uint32_t(panels.overlays.banks[slot]); };
    const auto terrain = std::int16_t(world.mission.terrain);
    // 0x430ab0 writes the index and kind 2 only below 450 entries; DrawBits
    // then writes its own arrays at 0x77b4d8 and counts on regardless, past
    // the arrays into neighbouring globals, which the port does not model.
    auto add = [&](std::int16_t index, std::uint32_t image, std::int16_t x, std::int16_t y, std::int16_t w,
                   std::int16_t hh, std::int16_t sort_x, std::int16_t sort_y, std::int16_t frame) {
        const auto n = list.count;
        if (n < 0 || n >= 450) throw std::runtime_error("Unported overlay entry past 450 draw-list entries at 0x430634");
        list.index[std::size_t(n)] = index;
        list.kind[std::size_t(n)] = 2;
        list.bit_x[std::size_t(n)] = x;
        list.bit_y[std::size_t(n)] = y;
        list.bit_w[std::size_t(n)] = w;
        list.bit_h[std::size_t(n)] = hh;
        list.x[std::size_t(n)] = sort_x;
        list.y[std::size_t(n)] = sort_y;
        list.bit_frame[std::size_t(n)] = frame;
        list.bit_bank[std::size_t(n)] = image;
        list.count = std::int16_t(n + 1);
    };
    std::int32_t px = std::int16_t(screen.field_85e76a) - 0x60;
    for (std::int32_t a = -3; a < std::int16_t(screen.field_80315c) + 3; ++a, px += 32) {
        const auto cx = std::int16_t(s.field_7168ce) + a;
        if (cx < 0 || cx >= 128) continue;
        std::int32_t py = std::int16_t(screen.field_85e768) - 0x60;
        for (std::int32_t b = -3; b < std::int16_t(screen.field_7166a4) + 4; ++b, py += 32) {
            const auto cy = std::int16_t(s.field_71693e) + b;
            if (cy < 0 || cy >= 128) continue;
            const auto cell = std::size_t(cx * 128 + cy);
            const auto word = std::uint32_t(world.layers.ovl.at(2 * cell) | world.layers.ovl.at(2 * cell + 1) << 8);
            const auto low = word & 0xff;
            std::uint32_t image;
            std::int32_t frame, w, hh, x, y;
            bool single = false; // EBP-0x28
            if (low == 0xff && terrain == 3) {
                // A vent: slot 8 with the heat as frame.
                image = bank(8);
                frame = std::int32_t(word >> 8 & 0xff);
                x = px + 4;
                y = py;
                single = true;
                w = h.i16(2 * 8);
                hh = v.i16(2 * 8);
            } else {
                if (!low) continue;
                const auto dx = std::int32_t((word & 0xf000) >> 11), dy = std::int32_t((word & 0xf00) >> 7);
                if (terrain < 0 || terrain >= 11) throw std::runtime_error("Terrain outside 0x71b350 at 0x430540");
                image = bank(0);
                w = h.i16(2 * unsigned(terrain));
                hh = v.i16(2 * unsigned(terrain));
                frame = std::int32_t(low) - 1;
                if (terrain == 3) {
                    if (frame == 0x98) {
                        image = bank(10);
                        frame = std::int32_t(world.field_6df3b0 & 7);
                        single = true;
                        w = h.i16(2 * 10);
                        hh = v.i16(2 * 10);
                    }
                } else if (frame > 0) {
                    if (frame <= 12) {
                        frame -= 2;
                        image = bank(9);
                        w = h.i16(2 * 9);
                        hh = v.i16(2 * 9);
                    } else {
                        frame -= 14;
                        image = bank(7);
                        w = h.i16(2 * 7);
                        hh = v.i16(2 * 7);
                    }
                }
                x = px - w / 2 + 16 + dx;
                y = py - hh + 0x20 + dy;
            }
            const auto sort_x = std::int16_t(cx * 32 + 0x10), sort_y = std::int16_t(cy * 32 + 0x30);
            const auto wide = std::int16_t(w + 0x20), tall = std::int16_t(hh + 0x20);
            add(-1, image, std::int16_t(x), std::int16_t(y), wide, tall, sort_x,
                image == bank(10) ? std::int16_t(sort_y - 500) : sort_y, std::int16_t(frame));
            // 0x4306ab: a second entry one frame on, for unflagged terrain 3
            // cells and every slot 9 image.
            if ((terrain == 3 && !single) || image == bank(9))
                add(-2, image, std::int16_t(x), std::int16_t(y), wide, tall, sort_x, sort_y, std::int16_t(frame + 1));
        }
    }
}

void draw_vehicles(StepContext& context) {
    auto& [s, world, cursors, loop, display, step, sounds, events, options, text, screen, queue, tiles, palette, settings, list, samples, panels, music] = context;
    auto last = [&] { return std::int32_t(std::int16_t(s.field_6e5b38)); };
    if (last() < 0) return;
    constexpr std::uint32_t base = 0x67fe10, stride = 0x6d0;
    auto unit = [&](std::int32_t i) -> Unit& {
        if (i < 0 || std::size_t(i) >= world.units.size())
            throw std::runtime_error("Unit index outside the table at 0x426410");
        return world.units[std::size_t(i)];
    };
    auto row = [&](std::uint32_t address) -> Unit& {
        if (address < base || (address - base) % stride) throw std::runtime_error("Unit row address at 0x426491");
        return unit(std::int32_t((address - base) / stride));
    };
    step.field_4af900 = 999;
    for (std::int32_t i = 0; i <= last(); ++i) {
        step.order_71a170.at(std::size_t(i)) = std::uint16_t(i);
        step.rows_66d620.at(std::size_t(i)) = base + std::uint32_t(i) * stride;
    }
    // 0x426477: bubble sort by altitude, swapping the order with the rows.
    if (last() > 0) {
        const auto n = last();
        for (bool swapped = true; swapped;) {
            swapped = false;
            for (std::int32_t j = 0; j < n; ++j) {
                auto& a = step.rows_66d620.at(std::size_t(j));
                auto& b = step.rows_66d620.at(std::size_t(j + 1));
                if (row(b).i32(0x38) >= row(a).i32(0x38)) continue;
                std::swap(a, b);
                swapped = true;
                std::swap(step.order_71a170.at(std::size_t(j)), step.order_71a170.at(std::size_t(j + 1)));
            }
        }
    }
    queue.bottom(std::int16_t((screen.field_7166a4 << 5) + screen.field_85e768)); // 0x493090
    for (std::int32_t k = 0; k <= last(); ++k) {
        const auto i = std::int32_t(std::int16_t(step.order_71a170.at(std::size_t(k))));
        auto& u = unit(i);
        if (!u.i16(0) || !u.i16(0xc)) continue;
        u.set16(0x65c, 0);
        const auto x = std::int16_t(u.i32(0x18) >> 21), y = std::int16_t(u.i32(0x1c) >> 21);
        const auto camera_x = std::int16_t(s.field_7168ce), camera_y = std::int16_t(s.field_71693e);
        if (x < camera_x || y < camera_y || std::int16_t(screen.field_80315c) + camera_x < x ||
            std::int16_t(screen.field_7166a4) + camera_y < y)
            continue;
        if (!u.u16(0x66a)) continue;
        // 0x430ab0 with kind 1: the pixel position, lowered by half of +0x668 except type 20.
        auto py = std::int16_t(u.i32(0x1c) >> 16);
        if (u.i16(2) != 20) py = std::int16_t(py + u.i16(0x668) / 2);
        list.append(1, std::int16_t(i), std::int16_t(u.i32(0x18) >> 16), py);
        u.set16(0x66a, std::uint16_t(u.u16(0x66a) - 1));
    }
}
}
