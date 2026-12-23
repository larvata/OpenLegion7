#pragma once
#include "mixer.hpp"
#include "map_editor.hpp"
#include "screen_capture.hpp"
#include "draw_list.hpp"
#include "loading_display.hpp"
#include "mission_effects.hpp"
#include "mission_loop.hpp"
#include "objects.hpp"
#include "panels.hpp"
#include "state_checksum.hpp"
#include "game_text.hpp"
#include <optional>
#include <utility>
#include <span>

namespace legion {
// The message line shown over the battlefield. 0x83a3f0 marks it active
// and stays in MissionStart.
struct MessageLine {
    Record<256> scratch_4dc128; // sprintf buffer
    Record<512> text_66d1a0;
    std::uint16_t timer_834f80{}, length_8350e0{}, duration_859526{};
};

// Attack alerts and the four-line report ring, 0x41781c..0x417a23.
struct AlertState {
    std::int32_t field_773400{}, field_7ffee0{}; // base alarm level and cooldown
    std::uint32_t sample_85964c{}, field_71a08c{}; // alarm sample (zero: none) and level
    std::array<std::int32_t, 8> field_719fb0{}, field_859560{}; // per team row
    Record<256> scratch_90a9d0;
    Record<1024> ring_90a5c0; // four 256-byte lines
    std::uint32_t write_92ab58{}, read_9d5a44{};
    std::uint32_t text_909500{}; // address of a GameText row
    std::uint32_t field_7733f8{};
    std::uint16_t field_8464ec{};
};

// Globals first written by the simulation step at 0x416fe0.
struct MissionStep {
    MapEditor editor;
    ScreenCapture capture;
    // DrawVehicles: the unit order 0x71a170, the row addresses 0x66d620 in
    // the same order, and 0x4af900.
    std::array<std::uint16_t, 180> order_71a170{};
    std::array<std::uint32_t, 180> rows_66d620{};
    std::uint32_t field_4af900{};
    std::uint32_t field_4b6528{}; // 0x42dcf9 alternate respawn selection
    std::array<std::uint32_t, 180> field_4dea60{}; // mortar firing pose, 0x428934
    std::uint16_t field_6dd174{}; // ticks taken by the turn at 0x4553f7
    std::array<std::uint32_t, 8> active_87ac90{}; // first dword of each 0x10d00-byte work area
    std::array<std::uint16_t, 128 * 128> field_9014a0{}; // unit reservations
    std::uint16_t field_9d59f0{}; // 0x459551 refinery position
    std::uint32_t field_71b5f4{}, field_4b5664{}, field_4afbe8{};
    // Light sources 0x9e0c10 (+0 x, +4 y, +8 kind, +0xc, +0x10, +0x14),
    // count 0x4b5664 (at most 199), ended by x = -1.
    std::array<Record<32>, 200> lights_9e0c10{};
    std::uint32_t active_4aea54{}, inactive_4aea50{};
    std::uint32_t field_a820e4{}, field_a820dc{};
    std::int32_t frame_4ad440{};
    std::uint32_t crc_a239e8{}, crc_a54bf4{};
    StateChecksum checksum;    // 0x4b6530 and 0x4b6534
    ChecksumGlobals globals;
    MessageLine message;
    AlertState alerts;
    std::uint32_t field_4b9d48{}; // type 9 pickup result at 0x45dfa5
    std::uint16_t sound_4d85a0{};  // samples loaded
    std::uint32_t sound_4c4620{1}; // sound enabled
    // Flame texture and its palette indices. 0x8528f0 is the flame's bottom row.
    Record<1024> fire_852510, fire_716940;
    // EBP-4 of 0x416fe0 through the key comparison at 0x417d05.
    // Later loops reuse this stack slot for unrelated counters.
    std::optional<std::int32_t> key_operand;
    // 0x41bd4c reuses the last pair of loop indices as sound coordinates.
    std::optional<std::int32_t> ebp_14, ebp_10;
    Record<38> status_order; // EBP-0x98, only the first 1 or 3 words are assigned
    Record<256> scratch_4dbd28;
    std::uint32_t field_4d858c{}, field_4d8580{};
    // Read by DrawSortedDrawList 0x431040: unit screen positions and
    // the unit word 0x9d65b0, the bar bank 0x83a340 (id.bim), the
    // selection bank 0x834f8c, capital.bim 0x853024 with its flag
    // 0x753854, and the terrain variant word 0x66cd60.
    std::array<std::int32_t, 180> field_9d65b0{};
    std::uint32_t bank_83a340{}, bank_834f8c{}, bank_853024{}, field_753854{};
    std::uint16_t field_66cd60{};
    // 0x43206f truncates the selected building's label as it appears.
    std::uint16_t field_4c1db8{};
    Record<48> label_4dc498;
    Record<256> scratch_4e0b98; // formatted construction notices
    // Read by 0x493840 and 0x4259d0: the fog bank 0x763370, the boom bank
    // 0x66cdc0, the palette block behind 0x66cd44, the countdown 0x4afbb4
    // with its variant 0x9094b0, cloud positions and velocities
    // (0x4b5bc0, 0x4b5bd8, 0x4b5bf0, 0x4b5c08) and the arrays 0x4b5c20 and
    // 0x4b5d20, with their initial .data values.
    std::uint32_t bank_763370{}, bank_66cdc0{};
    std::span<std::uint8_t> palette_66cd44{};
    const std::filesystem::path* app{}; // borrowed for in-game resource reloads
    GraphicMemory* graphics_memory{};
    std::int32_t field_4afbb4{}, field_9094b0{};
    // UpDateVisible 0x41ded0: the time 0x753414 and its last light decay 0x4af7a4.
    std::uint32_t field_753414{}, field_4af7a4{};
    // UpDateBuildingPanel 0x41f090: panel banks, the icon banks 0x9d5a54..
    // 0x9d5a68, the icon frame 0x4af82c, the menu state 0x4c1dd4, the
    // queue owner 0x9e2574 and the .data font tables.
    std::uint32_t bank_719fa0{}, bank_803438{}, bank_6ce120{}, bank_7733a0{};
    std::uint32_t bank_6724a4{}, bank_6ccad0{}, bank_6683e0{};
    std::array<std::uint32_t, 6> banks_9d5a54{};
    std::uint32_t field_4af82c{};
    // 0x463550, order menu anchor, displayed position and selected state.
    std::uint16_t field_4e0d5c{}, field_4e1578{}, field_4e1080{}, field_4e0c10{}, field_4e12d4{}, field_4e164c{};
    std::int32_t field_4c1fc0{}, field_4c1fc4{};
    std::uint16_t field_4e157c{}, field_4e0d38{}, field_4e1748{}, field_4e1084{};
    std::uint16_t field_4e1468{}; // repeated message key
    Record<24> message_4e0d88;
    Record<24> sent_834a20;
    Record<80> scratch_4e1030;
    Record<240> scratch_4e1658;
    Record<80> scratch_4e1750;
    std::uint16_t field_4c1dcc{}, field_4c1dd0{}; // last preview tile
    std::uint16_t field_4c1fc8{1}, field_4c1fcc{22}; // headquarters page
    std::int32_t field_4c1fd0{}; // opening slide offset
    std::array<std::uint16_t, 20> field_4e1180{}, field_4e1230{}, field_4e0f88{};
    Record<40> scratch_4e0d10;
    Record<40> scratch_4e0ce0;
    Record<44> scratch_4e10b0;
    Record<40> scratch_4e0f60;
    std::uint32_t bank_6dd204{};
    std::int32_t field_4e0d08{}, field_4e146c{}, field_4e0d44{}, field_4e0eb0{}, field_4c1fd4{};
    std::array<std::uint16_t, 80> field_4e0eb8{}, field_4e1498{}, field_4e10e0{};
    std::array<std::uint16_t, 60> tail_668308{}; // last 60 of the 80 words cleared at 0x465f7c
    // 0x41df01 and 0x49d4ca leave these in two of the stack slots
    // read at 0x460f10. The intervening PE calls preserve both registers.
    std::uint32_t visible_edi{}, visible_ebx{};
    // A restored index can address commands even in a different frame.
    std::span<DrawQueue> display_queues{};
    Record<128 * 96> preview_8319f0;
    // 0x460f10 reads one dword as two words. The stack address
    // depends on which caller entered 0x460680. Offsets are measured
    // below ESP in 0x416fe0, before the call at 0x418c2f.
    struct DragStack {
        using Slot = std::optional<std::uint32_t>;
        Slot player;        // -0x4c, 0x45fc2b
        Slot building;      // -0x78, 0x462639
        Slot headquarters;  // -0x94, 0x462583 then 0x465ec1
        Slot unit;          // -0x98, 0x462d27
        Slot pinned;        // -0x68, 0x45fa82 then 0x465ec1
    } drag;
    std::int32_t field_4c1dd4{}, field_4c1dd8{}, field_9e2574{};
    // UpDateLocalPlayer 0x45f3a0, building picker, group recall and chat.
    std::int32_t field_4c1db4{};
    std::uint16_t field_6682d6{}, field_4c1db0{}, field_6dd230{}, field_83a3f4{};
    std::uint16_t field_4e1088{}, field_4e1224{}, field_4e0d40{}, field_4e1650{}, field_4e15e4{};
    std::uint16_t field_4e1228{}, field_4e10dc{}, field_4e0f58{}, field_4e0d3c{}, field_4e1654{}, field_859524{};
    FontTables fonts;
    // 0x418f58: the placement command 0x773410, its length 0x9e2d80 and
    // the word 0x8564e0.
    Record<0x26> command_773410;
    std::uint32_t field_9e2d80{};
    std::uint16_t field_8564e0{};
    // 0x419089 saves the table cursors 0x90a27c and 0x9d49c0 here around
    // 0x447d80 and restores them after it.
    std::array<std::uint16_t, 51> base_x_4e0ae0{}, base_y_4e0938{};
    std::array<std::uint32_t, 51> base_scores_4e0a00{};
    std::uint32_t field_9d5ae8{}, field_90a2bc{};
    std::uint32_t bank_66cdb8{}; // the pause menu text
    // DrawMessage 0x41fb20: the typed line 0x4ddb68 and the cursor blink
    // 0x4b5b44.
    Record<0x202> message_4ddb68;
    std::uint32_t field_4b5b44{};
    std::uint32_t field_4b5b48{}; // DrawMajorMessage's typing sound toggle
    std::uint32_t field_4b5b4c{}; // DrawConsoleMessages: age of the oldest line
    // Update Credits: the counter tick 0x9de400 and the digit bank 0x66d904.
    std::uint16_t field_9de400{};
    std::uint32_t bank_66d904{};
    // Unit sprites (0x426600 and the draw callbacks): marker banks 0x804064,
    // 0x8046e0, 0x66d900; tank hulls and turrets 0x762f58/0x66cdb4 and
    // 0x75ed44/0x66cda8.
    std::uint32_t bank_804064{}, bank_8046e0{}, bank_66d900{};
    std::uint32_t bank_762f58{}, bank_66cdb4{}, bank_75ed44{}, bank_66cda8{};
    // Draw Power: shown use 0x90a274 and supply 0x92ab54, gauge bank 0x7f7e20.
    std::int32_t field_90a274{}, field_92ab54{};
    std::uint32_t bank_7f7e20{};
    // Draw Pointer: the pointer animation 0x9d5ae0 and the pointer banks
    // for 0x77b762 = 0..5 and 9.
    std::uint32_t field_9d5ae0{};
    std::uint32_t bank_83a4c0{}, bank_77b450{}, bank_7ffed4{}, bank_8532d0{}, bank_671a10{}, bank_66cdc4{},
        bank_716670{};
    // 0x41a543..0x41a7b4: the time-out clock bank, the quit/surrender
    // timer 0x4b56f8, its once-only flags and the music option 0x507368.
    std::uint32_t bank_66cd10{};
    std::int32_t field_4b56f8{};
    std::uint32_t field_90a270{}, field_90aaf0{}, field_9dbbf0{};
    std::int16_t music_507368{};
    // 0x41c236..0x41c81e: the census counts 0x4dee74/0x4e0080, the defeat
    // delay 0x92ab20, the local cash copy 0x4deea0, the defeat fill flag
    // 0x994978, the end requests 0x835034/0x4b95e8/0x4b95e4 and word +0 of
    // each 0xa0-byte player row at 0x672504.
    std::int32_t field_4dee74{}, field_4e0080{}, field_92ab20{};
    std::uint32_t field_4deea0{}, field_994978{};
    std::uint16_t field_835034{}, field_4b95e8{}, field_4b95e4{};
    std::array<std::uint16_t, 9> field_672504{};
    // 0x419753: the radar view box corners 0x909530/0x994970 (left, top)
    // and 0x909534/0x994974 (right, bottom), 16.16, their steps
    // 0x90a9c8/0x9d6b5c/0x90a9c4/0x9d6b58, and the frame bank 0x7166a8.
    Record<512> scratch_4dd968; // 0x441ec0 card announcements
    std::int32_t field_9d6338{}, field_9d6334{};
    std::int32_t field_909530{}, field_909534{}, field_994970{}, field_994974{};
    std::int32_t field_90a9c8{}, field_90a9c4{}, field_9d6b5c{}, field_9d6b58{};
    std::uint32_t bank_7166a8{};
    std::array<std::int32_t, 3> field_4b5bc0{0, 2144, 2880}, field_4b5bd8{2560, 1952, 960};
    std::array<std::int32_t, 3> field_4b5bf0{1, 1, -1}, field_4b5c08{-1, 1, 1};
    std::array<std::int32_t, 64> field_4b5c20{30, 14, 7, 0, -4, -9, -16, -26, 10, 12, 9, 2, -6, -12, -19, -23, 23, 20, 13, -3, 0, -9, -13, -19, 14, 10, 9, 8, -1, -4, -8, -12, 22, 19, 15, -3, -8, -9, -11, -16, 26, 8, 12, 5, -4, -12, -20, -26, 12, 4, 7, 3, -4, -2, -16, -18, 26, 18, 13, 5, -1, -7, -12, -20};
    std::array<std::int32_t, 64> field_4b5d20{10, 5, 17, 8, 20, 4, 12, 26, 7, 8, 10, 8, 12, 16, 6, 20, 4, 2, 6, 6, 8, 12, 6, 10, 0, 0, 3, 3, 5, 7, 1, 5, -2, -6, 0, -5, 3, 2, -1, -5, -5, -8, -6, -9, 0, -1, -13, -8, -7, -9, -8, -14, -5, -7, -20, -11, -8, -7, -12, -20, -8, -10, -26, -12};
};

struct StepEvents {
    virtual ~StepEvents() = default;
    virtual std::uint32_t ticks() = 0;       // timeGetTime
    virtual void sleep(std::uint32_t ms) = 0; // Sleep, which may let the window activate
    virtual void poll() = 0; // PeekMessageA, dispatching any message
};

struct StepContext {
    MissionStart& s;
    ObjectWorld& world;
    TableRandom& cursors;
    MissionLoop& loop;
    LoadingDisplay& display;
    MissionStep& step;
    const MissionSoundList& sounds;
    StepEvents& events;
    const SetupOptions& options; // side 0x5474b4, mode 0x719fa4
    const GameText& text;        // rows at 0x85ef60
    MissionScreen& screen;
    DrawQueue& queue;            // the active display buffer at 0x4d7dd4
    const TerrainTiles& tiles;   // bank pointer 0x859520
    MissionPalette& palette;     // shade tables at 0x7568d0, pause word 0x7ffe50
    const MissionSettings& settings; // 0x5474a0
    DrawList& list;                  // collected objects, count 0x77b4d8
    const std::array<std::uint32_t, 100>& samples; // sample handles 0x859590
    const MissionPanels& panels;                  // unit banks and overlay banks 0x70e360
    VolumeRamp& music;                              // 0x5492cf: current, step, target
};

// 0x4011a0 on entering the loop and between passes.
void mark_frame(MissionStart&);
// 0x416fe0 through the step epilogue.
void run_step(StepContext&, std::uint32_t draw);
void wait_for_display(MissionStart&, MissionStep&, MissionLoop&, LoadingDisplay&,
                      MissionPalette&, StepEvents&, std::int16_t terrain);
// 0x416fe0 from entry up to 0x41731e, before the economy pass.
void begin_step(StepContext&);
// 0x41731e..0x41781c: budget allotment and battle card refills.
void economy_pass(StepContext&);
// 0x41781c..0x417ad9: attack alerts, 0x4011a0, the 0x7733f8 timer and
// palette jitter.
void alert_pass(StepContext&);
// 0x417ad9..0x417d32: flame texture, redraw countdown, mouse and keys.
void input_pass(StepContext&);
// 0x417d32..0x418110: the message queue and the time-out counter, up to ScrollMap.
void message_pass(StepContext&);
void execute_messages(StepContext&); // 0x445930
// 0x41d750, ScrollMap.
void scroll_map(StepContext&);
// 0x418115..0x4181bd: the map animation stub and ReDrawRadar (0x41e0e0).
void redraw_radar(MissionStart&, ObjectWorld&, MissionLoop&, const MissionPalette&);
void radar_pass(StepContext&);
// 0x4181bd..0x41866f: the first active mission trigger, map memory decay and the frame mark.
void objective_pass(StepContext&);
// 0x41866f..0x4188e7 (or 0x418b2e when paused): game speed, the three
// update routines and the frame mark.
void update_pass(StepContext&);
// 0x4188e7 up to 0x418b2e: the draw passes (only with a nonzero step
// argument, EBP+8), the lights and UpDateVisible; nothing when paused.
void draw_pass(StepContext&, std::uint32_t draw);
// 0x41eab0: building sprites, radar footprints and smoke.
void draw_buildings(StepContext&);
// 0x426410: units sorted by altitude, the visible ones listed for drawing.
void draw_vehicles(StepContext&);
// 0x4303f0: overlay cells around the view listed for drawing.
void draw_bits(StepContext&);
// 0x431040: the sorted draw list queued for display.
void draw_sorted(StepContext&);
// 0x4313fa dispatches unit +0xcc, which may call 0x426600 more than once.
void draw_unit(StepContext&, std::int16_t id);
void draw_unit_sprite(StepContext&, std::int16_t id, std::uint32_t bank, std::int16_t frame,
                      std::int16_t x, std::int16_t y);
// 0x425820: smoke from a damaged unit drawn this frame.
void unit_smoke(StepContext&, std::int16_t id);
// 0x4259d0: light sources, cloud drift and glows.
void lights(StepContext&);
// 0x41ded0 UpDateVisible: redraw countdown and light decay.
void update_visible(StepContext&);
// 0x418b2e..0x418b78: 0x4011a0, then UpDateBuildingPanel 0x41f090.
void panel_pass(StepContext&);
void establish_computer_base(StepContext&); // 0x448e00
void update_computer_players(StepContext&); // 0x447d80
void run_computer_players(StepContext&); // 0x416a2c and 0x41906c
void draw_player_list(StepContext&); // 0x41a9cd..0x41abc3
// The two halves of 0x416fe0. A true result reaches the call at 0x418c2f.
bool step_to_player(StepContext&, std::uint32_t draw);
void finish_step(StepContext&, bool update_player);
// 0x424fd2: type 166 bypasses the unit table and posts the player's report.
void self_destruct_report(StepContext&, std::int16_t team);
// 0x423710 VehicleOrders(unit, order, a, b, x, y).
void order_vehicle(StepContext&, std::int16_t unit, std::int16_t order, std::int16_t a, std::int16_t b,
                   std::int16_t x, std::int16_t y);
void update_building_panel(StepContext&);
// 0x457bf0 UpDateBuildings, with the building callbacks it reaches.
void update_buildings(StepContext&);
void unlock_production(MissionStart&, const GameTables&, int owner, int type);
void reveal_building(StepContext&, const Building&, bool impact);
void draw_projectile(StepContext&, std::int16_t index, DrawQueue&);
void check_impact(StepContext&, std::int16_t index);
void kill_progress(StepContext&, int team, const Building* building);
void receive_damage(StepContext&, int building, int unit, std::uint32_t amount, std::uint32_t remaining);
void unlink_member(StepContext&, int team, int building, int unit);
// 0x441ec0, reached by message 11 when the first word is >= 900.
void reveal_reward(StepContext&, int cx, int cy, bool card);
void update_power_up(StepContext&, int slot, std::int16_t delta);
void pickup_message(StepContext&, unsigned row);
void apply_card(StepContext&, int target, int card, int team);
void announce_card(StepContext&, unsigned row, int team, int card, int victim);
std::uint32_t production_exit(const StepContext&, const Building&, int radius);
void remove_unit(StepContext&, std::int16_t id);
void loss_report(StepContext&, int team, bool base);
void clear_building_tiles(StepContext&, std::int16_t id);
void remove_building(StepContext&, std::int16_t id);
void destroy_building(StepContext&, std::int16_t id);
void destroy_unit(StepContext&, std::int16_t id);
void apply_damage(StepContext&, int building, int unit, std::uint32_t amount);
void update_emplacement(StepContext&, std::int32_t index);
void building_callback(StepContext&, std::int32_t index, std::uint32_t site);
// 0x451b00 UpDateVehicles, with the unit callbacks it reaches.
void update_vehicles(StepContext&);
}
