#pragma once
#include "game_tables.hpp"
#include "draw_list.hpp"
#include "mission.hpp"
#include "loading_display.hpp"
#include <span>
#include <functional>
#include <utility>
#include <vector>

namespace legion {
class MusicPlayback;
struct MissionGraphics;
struct StepContext;
struct Battlefield;
using Building = Record<0xe0>; // 0x805df0
using Unit = Record<0x6d0>;    // 0x67fe10
using Object = Record<0x410>;  // 0x71b600

// 0x40f504..0x40f742. Keep previously identified fields in ObjectWorld.
struct MissionReset {
    std::uint32_t field_4aede8{}, field_9d6b6c{};
    std::uint16_t field_a06fd0{}, field_71667c{};
    std::uint32_t progress_90a278{}, field_4af8f8{}, field_4af8fc{};
    using Counters = std::array<std::uint32_t, 8>;
    // 0x92ab30, 0x9d5a00, 0x994980, 0x9d49a0, 0x9094e0, 0x9d5ff0, 0x9d6b70, 0x9d5aa0
    std::array<Counters, 8> counters_40f5c0{};
    // 0x9d5ac0, 0x9d5a70, 0x9094c0, 0x909510, 0x92ab00, 0x90a240, 0x9d62e0,
    // 0x9d49d0, 0x9d6310, 0x90a210, 0x9d6340
    std::array<Counters, 11> counters_40f5f6{};
    std::int32_t field_9e2514{}, field_4af814{}, field_9094ac{}, field_90a264{};
    std::array<std::int32_t, 180> field_9d6880{}, field_9d6010{};
    Record<32> field_8042d0;
    Record<80> field_87a3a0;
};

struct MissionSettings {
    std::int16_t difficulty; // 0x507484
    std::uint16_t field_507490, field_5474a0, field_507358, field_4e7350;
    std::uint32_t field_5474a4 = 0; // options toggle 0xc: wider console line spacing
    std::uint32_t field_50748c = 0; // pixel depth selector
};

struct GameText;

struct TeamRows {
    std::array<Record<128>, 8> names{}; // 0x78b770
    std::array<Record<32>, 8> player_names{}; // 0x9e6e60
    std::array<std::uint16_t, 8> field_70db60{}, field_6dd2a0{}, field_719f90{}, field_6dd180{};
    std::array<std::uint16_t, 8> field_8046d0{}, field_66d8f0{}, field_7534c0{}, field_66d3b0{};
    std::array<std::uint16_t, 8> field_7fbe30{}, field_7f7df0{}, field_716d70{}, field_716640{};
    std::array<std::uint16_t, 8> field_716660{}, field_70d860{}, field_804320{}, field_834fa0{};
    std::array<std::uint16_t, 8> field_7533d0{}, field_804700{}, field_85e7d0{}, field_71b330{};
    std::array<std::uint16_t, 8> field_803180{}, field_70db20{}, field_716d50{}, field_672d60{};
    std::array<std::uint16_t, 8> field_77b490{}, field_6df3c0{}, field_6df140{}, field_8030f0{};
    std::array<std::uint16_t, 8> field_803100{}, field_859720{};
    std::array<std::uint32_t, 8> field_835260{}, field_7f7e00{}, field_834a00{}, field_7533e0{};
    std::array<std::uint32_t, 8> field_7ffe60{};
    // Cleared by 0x435580; read by UpDateComputerPlayers 0x447d80.
    std::array<std::uint16_t, 8> field_8350d0{}, field_70d840{}, field_6e5c30{};
    // Cleared and summed by UpDateBuildings (0x457c6f): power used and
    // produced per team, then two dwords nothing else in it touches.
    std::array<std::uint16_t, 8> field_763380{}, field_6683d0{};
    std::array<std::uint32_t, 8> field_754f80{}, field_66d3d0{};
    std::array<std::uint8_t, 8> field_70db50{};
    std::array<std::uint16_t, 64> field_753440{};
    std::uint16_t field_66ccf2{}, field_6df700{}, field_6df702{}, field_66cda4{};
    std::uint16_t field_66cda6{}, field_835150{}, field_66ccf4{}, field_6dd208{};
    std::array<std::uint16_t, 80> field_83a410{};
    std::array<std::uint16_t, 640> field_6724b0{};
    std::array<std::uint16_t, 640> field_834a80{};
    std::array<std::uint16_t, 640> field_6683f0{};
    std::array<std::uint16_t, 640> field_754fb0{};
    std::array<std::uint16_t, 640> field_852b20{};
    std::array<std::uint16_t, 40> field_6df160{};
    std::array<std::uint16_t, 12> field_67fde0{};
    std::array<std::uint16_t, 480> field_66cdd0{};
    std::array<std::uint16_t, 96> field_6cc880{};
    std::array<std::uint16_t, 320> field_77b4e0{};
    std::array<std::uint16_t, 3840> field_6dd2f0{};
    std::array<std::uint16_t, 8> field_66cd30{};
    std::array<std::uint16_t, 8> field_6dd280{};
    std::array<std::uint16_t, 8> field_6dd2c0{};
    std::array<std::uint16_t, 8> field_7ffec0{};
    std::array<std::uint16_t, 8> field_7ffeb0{};
    std::array<std::uint16_t, 8> field_66cd90{};
    std::array<std::uint16_t, 8> field_668cd0{};
    std::array<std::uint16_t, 8> field_7733c0{};
    std::array<std::uint16_t, 8> field_7733e0{};
    std::array<std::uint16_t, 8> field_67fe00{};
    std::array<std::uint16_t, 8> field_6dd240{};
    std::array<std::uint16_t, 320> field_853050{};
    std::array<std::uint16_t, 400> field_6df3e0{};
    std::array<Record<0x510>, 10> field_75baa0{};
};

struct MissionCommands {
    std::uint16_t field_66ccf0{}, field_834f94{}, field_668910{}, field_83a3f6{}, field_67fd94{};
    std::uint32_t field_4af798{}, field_4af79c{}, field_9e2540{}, field_a239dc{}, field_a239d4{};
    std::uint32_t field_a239d8{}, field_a54bf0{}, field_a56000{}, field_4aea58{}, field_90a26c{};
    Record<256> field_66d910;
    Record<512> field_9d63b0;
    Record<4096> field_9d49f0;
    Record<4096> field_67ad90; // 0x435f41, also sampled by fog in column 128
    Record<64 * 42> field_671a20;
    Record<128 * 64 * 44> field_79fdf0;
    Record<512> field_a55c00, field_a549f0;
    Record<4096> field_a539f0, field_a54c00;
    Record<128 * 0x600> field_a239f0;
    Record<512> field_a55e00;
    Record<4096> field_a56010;
    Record<512> field_9e2db0;
    Record<0x2a> field_9e6400; // header bytes 0..10, payload 4..0x29 of the last entry
    Record<128 * 8 * 44> field_92ab60; // per-turn copies of the sent entries

    void reset_history(); // 0x4010d0
    // 0x401930 SendCurrentPackets. Multiplayer sending (0x40c170) is not ported.
    void send_packets(std::uint16_t mode, std::uint16_t local, std::int16_t players);
};

void push_command(MissionCommands&, const Record<0x26>& order, std::uint8_t type, const char* where);

struct SetupOptions {
    std::uint16_t side; // 0x5474b4
    std::int16_t number;
    std::uint32_t mode, tech, cash, variant; // 0x719fa4, 0x9d6330, 0x9d5ae4, 0x92ab5c
    std::uint32_t difficulty{}; // 0x9d6b64
    std::uint32_t language{}; // 0x4b9608
    struct PlacementAttempt { unsigned x, y, ai, copy, type; };
    std::function<void(PlacementAttempt)> observe_placement{};
};

struct SetupView {
    std::uint16_t width, height; // 0x80315c and 0x7166a4
    std::uint32_t scratch_x, scratch_y; // incoming ESP+0xc4 and ESP+0x54 after prologue
};

struct MissionProfile {
    std::uint32_t roll_28{}, roll_e4{};
    std::uint16_t placement_x{}, placement_y{}; // ESP+0x18/+0x1a after layout
    std::uint32_t field_8046e8{}, field_8046f0{}, field_85e76c{};
    std::array<char, 80> section{}; // ESP+0x74 up to the first X scratch slot
    std::array<std::uint32_t, 7> shuffled_x{}, shuffled_y{};
    std::uint16_t start_x{}, start_y{}; // ESP+0x18 and ESP+0x1a
    std::array<std::uint32_t, 7> x{}, y{}; // 0x6dd210 and 0x6dd250
    std::uint16_t map_6cdf10{}, map_50747c{}, difficulty_8046ec{}, difficulty_507484{};
    std::array<std::uint16_t, 80> buildings{}, vehicles{}; // 0x70db80, 0x83a350
    std::uint32_t tech_level{}, how_to_win{};
    std::array<std::uint32_t, 4> win_data{};
    std::array<std::uint32_t, 3> trigger_type{}, trigger_val{}, trigger_effect{};
    std::array<std::uint32_t, 3> trigger_data{}, trigger_time{};
};

struct MissionInput {
    std::int16_t raw_x{}, raw_y{}, origin_x{}, origin_y{}; // 0x4aea3c, 0x4aea40
    std::uint16_t raw_left{}, raw_right{}, field_5474a8{};  // 0x4aea44, 0x4aea48
    std::uint32_t field_507364{}, field_aa2244{};
    // 0x754fa0, 0x7733a4, 0x7733ac, 0x66d3f0, 0x66d3f2, 0x66cd84, 0x66d3f4, 0x7167de
    std::uint16_t previous_left{}, previous_x{}, previous_y{}, x{}, y{}, left{}, right{}, pressed{};
    std::uint16_t previous_right_8056c0{}, previous_key_763390{}, field_70e354{};
    // Key states by scan code. 0x71b3e2 (Escape) is also MissionLoop::options_request.
    std::array<std::uint16_t, 256> keys_71b3e0{};
    std::uint16_t field_716632{}, field_803154{}, field_67fdbc{};
    std::array<std::array<std::uint16_t, 256>, 12> history{};

    // One PeekMessageA, with TranslateMessage and DispatchMessageA when it
    // returns a message.
    using Poll = std::function<void()>;
    void batch(unsigned count, const Poll& poll); // count polls while 0x507364 is one
    std::uint16_t read_x(const Poll& poll);     // 0x406000
    std::uint16_t read_y(const Poll& poll);     // 0x406140
    std::uint16_t read_left(const Poll& poll);  // 0x406280
    std::uint16_t read_right(const Poll& poll); // 0x4062e0
    std::uint16_t modifier_shift() const { return keys_71b3e0[0x36] | keys_71b3e0[0x2a]; }
    std::uint16_t modifier_control() const { return keys_71b3e0[0x9d] | keys_71b3e0[0x1d]; }
};

struct MissionStart {
    MissionInput input;
    std::uint16_t field_7533c6{}, field_6df138{}, field_5bbcda{}, field_859580{};
    std::uint16_t field_7167e0{}, field_6e5b3a{}, field_75ed40{};
    Record<16> time_a134e0;
    std::array<std::uint32_t, 100> field_6cc940{};
    std::array<std::uint16_t, 20> field_6682e0{};
    std::uint16_t field_90a280{}, field_4d8574{};
    std::uint32_t field_4af6c4{};
    void initialize_input(std::uint32_t mode, MissionGraphics& graphics, LoadingDisplay& display,
                          const std::function<void(unsigned)>& sleep_ms, const std::function<void()>& poll,
                          StepContext* context = nullptr);
    MissionProfile profile;
    MissionCommands commands;
    void initialize_commands(MissionGraphics& graphics);
    TeamRows team_rows;
    MissionReset reset;
    MissionOffsets offsets;
    Record<1024> palette_9d5af0; // 0x40d448, also aliased by 0x46850f
    std::uint16_t field_6df0f8{}, field_7ffed0{}, field_507478{}, field_80315e{};
    std::uint16_t field_71b5f8{}, field_7168ce{}, field_71693e{}, field_859528{};
    std::uint16_t field_85952a{}, field_716676{}, field_6dd270{};
    std::uint16_t field_7533c4{}, field_83a3f2{}, field_668cce{}, field_803160{};
    std::uint16_t field_852b14{}, field_762f62{}, field_85e776{}, field_773408{};
    std::uint16_t field_83a3f0{}, field_805a54{}, field_79fde4{}, field_83a402{};
    std::uint16_t field_6e5b38{}, field_804310{}, field_83a400{}, field_7733b0{};
    std::uint16_t field_77b762{}, field_8351d0{}, field_834fb0{}, field_716d64{};
    std::uint16_t field_7733fc{}, field_7554b0{}, field_66d908{}, field_8042fc{};
    std::uint16_t field_834f88{}, field_803c40{}, field_839330{}, field_83a344{};
    std::uint16_t field_71b300{};
    std::uint16_t field_85e778{}, field_78fdd4{}, field_7733fe{}; // local power totals and deficit
    Record<64 * 64 * 2> field_79dde0; // influence being summed, copied to 0x78fde0 every fifth pass
    std::uint16_t field_4b97e8{};     // attack alarm hold-off
    std::uint32_t field_90a9c0{};
    std::uint32_t field_4afbe0{}, field_4af678{}, field_9d6300{};
    std::uint16_t field_87aa30{}, field_8750f0{}, field_879cb0{}, field_5bd156{};
    std::uint16_t field_87aa32{}; // computer teams, set by 0x447e5a
    std::uint16_t field_878200{}; // building type of the last 0x448390 call
    // 0x4e08a8..0x4e0ad0: per-team state of the site search 0x448730 (bss,
    // touched only by 0x448730 and 0x448e00, so it outlives a mission).
    std::array<std::uint16_t, 8> site_phase_4e08a8{}, site_x_end_4e08b8{}, site_h_4e08c8{}, site_x0_4e08d8{},
        site_x1_4e08e8{}, site_y1_4e08f8{}, site_best_x_4e0908{}, site_w_4e0918{}, site_y_4e0928{}, site_y0_4e09a0{},
        site_y_end_4e09b0{}, site_cand_x_4e09c0{}, site_best_y_4e09d0{}, site_x_4e09e0{}, site_cand_y_4e09f0{},
        site_ring_4e0ad0{};
    std::array<std::uint8_t, 8 * 81> footprint_8031a0{}; // 9 x 9 per team, 8 x 8 used
    std::array<std::uint16_t, 8> field_803c10{}, field_803c20{}; // the last site found
    std::array<std::uint16_t, 7> field_666610{}, field_8750d0{}, field_8753d0{}, field_875160{};
    std::array<std::uint32_t, 7> field_665660{}, field_8781e0{}, field_6665f0{};
    std::array<std::int32_t, 7> field_5bb500{};
    // 0x4b8b28 (.data, zero in the image): a per-team counter of 0x46bec0's
    // turn 1. Only 0x448390 resets it, so the original keeps it from one
    // mission to the next; here it lives as long as MissionStart.
    std::array<std::uint32_t, 8> field_4b8b28{};
    // 0x4c2350 (.data, 0xf54 bytes, saved with the game): the node list
    // 0x4697b0 builds, zero-terminated.
    std::array<std::uint32_t, 0xf54 / 4> list_4c2350{};
    // 0x666cc0 / 0x5bd440: the team's unit nodes nearest first and their
    // distances, built by 0x4687e0 (bss; 984 words fit before the pool).
    std::array<std::uint32_t, 985> list_666cc0{};
    // 0x666c60: the weight of each building type, set by 0x469e80.
    std::array<std::int32_t, 23> weight_666c60{};
    // 0x468920/0x469020 (bss; sizes are the gaps to the next known globals):
    // enemy nodes near a node (0x665690, count 0x5bb520), their distances
    // (0x5bcd80) and taken flags (0x667f00); attacker nodes (0x5bbe20) and
    // their targets (0x5bb530).
    std::uint16_t count_5bb520{}, field_4c4204{};
    // The computer card play (0x44da70): chosen cards (0x8750c0, count
    // 0x8750e0), the target node 0x8753c8 and the 50 rows at 0x875170 whose
    // +8 card 11 clears.
    std::array<std::uint16_t, 8> field_8750c0{};
    std::uint16_t field_8750e0{};
    std::uint32_t field_8753c8{};
    std::array<Record<12>, 50> rows_875170{};
    std::array<std::uint32_t, 984> enemies_665690{}; // up to 0x6665f0
    std::array<std::uint8_t, 1728> distance_5bcd80{};
    std::array<std::uint8_t, 1000> taken_667f00{};
    std::array<std::uint16_t, 984> targets_5bb530{};
    std::array<std::uint32_t, 981> attackers_5bbe20{};
    std::array<std::uint16_t, 984> distance_5bd440{};
    std::array<Record<12>, 7> rolls{}; // 0x5bbce0
    // 0x666620: 50 remembered threat positions (x, y, value at +8, copy at +0x1c).
    std::array<Record<32>, 50> rows_666620{};
    std::uint32_t field_5bcd74{}, head_665680{};
    std::uint16_t field_803c48{}, field_6e5a60{};
    std::int32_t field_4b5650{-1}, field_4b5bb0{-1}, field_4b5bb4{-1};
    std::uint32_t field_4b5bb8{}, field_4b5b3c{}, field_4b5b40{};
    Record<500> field_6df1b0;
    // The count from 0x460f15 can exceed the forty selection slots.
    std::uint16_t selection(unsigned index) const;
    void set_selection(unsigned index, std::uint16_t id);
    std::uint16_t field_8349f0{}, field_4adb30{};
    std::array<std::uint16_t, 10> field_835040{};
    std::array<Record<100>, 6867> pool{}; // 0x5bdbf0
    std::array<Record<32>, 7> rows_5bbd40{};

    std::uint32_t field_4d857c{};
    std::array<std::uint16_t, 55> field_716770{}, field_835060{};
    std::array<Record<0x2ef4>, 13> rows_6e75c0{};
    CellBytes grid_83a4d0{}, grid_7f7e30{}, grid_7fbe50{}, grid_78bdd0{};
    CellBytes grid_8464f0{}, grid_6e0e80{}, grid_85a760{};
    CellBytes grid_8352f0{}; // terrain class per cell, written from 0x420986
    std::uint32_t field_9e2d84{}; // set by trigger effect 7
    // Influence words, 64 x 64 per team, written from 0x452cee.
    Record<7 * 64 * 64 * 2> field_78fde0;
    // Radar jamming remap. The image holds no writer for it, so it stays
    // zero (inferred from the absence of any reference besides three reads).
    Record<256> field_aa2820;
    std::array<std::uint16_t, 8> field_773440{}, field_77b460{}, field_77b470{}, field_77b480{}, field_70db40{};
    std::uint16_t field_4b5b78{};
    std::int32_t field_6cc850{};
    std::array<std::uint32_t, 200> field_9098b0{}, field_909bd0{}, field_909590{}, field_909ef0{};
    std::uint16_t field_753410{};
    std::int32_t field_4b5654{-1};

    std::uint16_t field_77b760{}, field_6dd17c{}, field_6df0f0{}, field_6df130{}, field_6df132{}, field_6df0f2{};
    std::uint16_t field_668ccc{}, field_75ba10{}, field_4aee00{};
    std::uint32_t field_834f84{}, field_7fbe44{};
    std::array<std::uint32_t, 128> field_9e37c0{};
    Record<128 * 128 * 2> grid_83e4e0;
    std::array<std::uint16_t, 64> field_75ba20{};
    std::array<std::uint16_t, 10> field_71b5e0{};
    std::uint16_t field_834f90{}, field_858514{}, field_66d418{}, field_78bd70{};
    std::uint16_t field_6729b0{}, field_8464ee{}, field_716674{};
    std::array<std::uint16_t, 8> field_803e60{}, field_803c50{}, field_67fda0{}, field_803170{};
    std::array<std::uint16_t, 8> field_6cc860{}, field_7ffe90{}, field_668900{}, field_6e5c10{};
    std::uint32_t field_6ccad8{}, difficulty_band{}, field_ebp_24{};

    void initialize_pool(std::int16_t difficulty, TableCursor& main);
};

struct MissionLoop;

// Globals 0x42de70 reads besides ObjectWorld's own.
struct EffectsView {
    std::uint16_t radar_mode{};  // 0x668cce
    std::uint16_t radar_shown{}; // 0x71a2d8
    std::uint16_t radar_x{}, radar_y{}; // 0x66cdc8, 0x66d194
    std::uint16_t players{};     // 0x5474a0
};

struct ObjectWorld {
    // The indoor weapon selector can write into the saved VDEPEND
    // table when the restored index is 1104.
    GameTables& tables;
    MapLayers& layers;
    PreparedMission& mission;
    Random& random;
    MusicPlayback& audio;
    // Include the signed high index, even when the last row is inactive.
    std::span<Building> buildings;
    std::span<Unit> units;
    std::array<Object, 220> slots{};
    std::int16_t last{}, flag_6df3d4{};
    std::int32_t flag_9d6304{}, mode_83e4d0{};
    std::array<std::int32_t, 9> field_9d5a20{};
    std::uint32_t field_6df3b0{}, field_4b652c{};
    std::int16_t camera_x{}, camera_y{}, origin_x{}, origin_y{}, width{}, height{};
    std::int32_t field_4e0c08{}, field_4e0c0c{};
    std::uint32_t animation_4afbe4{};
    std::int16_t win_direct{};
    // The call trace at 0x4e7358 that ReDrawArea (0x41e900) records in;
    // null where no mission loop runs.
    MissionLoop* calls{};
    Battlefield* renderer{};
    Record<28> field_71b230{}; // 0x45ad39, velocity and angle writes through effect id -1
    Record<128> deck = tables.initial_deck;
    std::uint32_t field_4afad8{}, field_4afadc{};

    Record<40> teams = tables.initial_teams;
    void set_team_defaults(MissionStart& state, std::int16_t difficulty, unsigned side,
                           std::uint32_t field_719fa4);
    void setup_profile(const std::filesystem::path& app, MissionStart& state, TableCursor& main,
                       const SetupOptions& options, const SetupView& view);
    void link_member(MissionStart& state, std::int16_t team, std::int16_t building,
                     std::int16_t unit);
    std::uint16_t create_unit(MissionStart& state, std::uint16_t type, std::int16_t team,
                              std::int16_t x, std::int16_t y, std::int32_t cost,
                              std::uint32_t mode, const GameText& text, StepContext* frame = nullptr);
    std::int16_t create_building(MissionStart& state, std::int16_t type, std::int16_t team,
                                 std::int16_t x, std::int16_t y);
    struct Footprint {
        std::int16_t slot{-1}, width{}, height{};
    };
    Footprint place_footprint(MissionStart& state, std::int16_t type, std::int16_t team,
                              std::int16_t x, std::int16_t y);
    Footprint place_tail(MissionStart& state, std::int16_t type, std::int16_t team,
                              std::int16_t x, std::int16_t y);
    std::int16_t finish_building(MissionStart& state, std::int16_t type, std::int16_t team, std::int16_t x,
                                 std::int16_t y, Footprint footprint);
    std::int16_t reserve_building(MissionStart& state, std::int32_t team);
    unsigned place_campaign_ai(const std::filesystem::path& app, MissionStart& state,
                               const SetupOptions& options, const GameText& text);
    void place_starting_objects(const std::filesystem::path& app, MissionStart& state,
                                const SetupOptions& options, const GameText& text);
    void finish_setup(const std::filesystem::path& app, MissionStart& state,
                      const SetupOptions& options, const GameText& text, unsigned building_calls);
    void place_vehicles(const std::filesystem::path& app, MissionStart& state,
                        const SetupOptions& options, const GameText& text);
    void initialize_teams(MissionStart& state, const GameText& text, TableCursor& main,
                          std::int16_t map_difficulty, std::int16_t field_507480,
                          std::uint16_t side, std::uint32_t field_719fa4);
    void shuffle_deck(TableCursor& main);
    struct DealScratch {
        std::array<std::int32_t, 80> counts{}; // EBP-0x2b0
        std::uint32_t candidate{}; // EBP-0x24
    };
    DealScratch deal_cards(MissionStart& state, unsigned side, unsigned mission_number,
                           unsigned terrain, std::uint32_t field_719fa4);

    std::int16_t create(std::int16_t type, std::int16_t owner, std::int16_t x, std::int16_t y,
                        std::int16_t building = -1, std::int16_t unit = -1);
    void start_after_briefing(const std::filesystem::path& app, MissionStart& state,
                              TableRandom& cursors, std::uint16_t flag_4aebe0,
                              const MissionSettings& input, LoadingDisplay* display = nullptr);
    void set_mission_variables(MissionStart& state, MissionGraphics& graphics, TableRandom& cursors,
                               const MissionSettings& input, std::uint32_t field_719fa4,
                               std::uint32_t tick_count, std::uint32_t epoch_seconds);
    void draw_radar_map(MissionStart& state, std::uint16_t terrain);
    void initialize_radar(MissionStart& state, MissionGraphics& graphics,
                          const MissionSettings& input, const std::function<void()>& restore_slot);
    std::uint16_t finish_initialization(MissionStart& state, MissionGraphics& graphics,
                                        const Record<16>& local_time, const std::function<void()>& restore_slot);
    void clear_mission_records(MissionStart& state, LoadingDisplay* display = nullptr);
    void reset_after_briefing(MissionReset& state, TableRandom& cursors,
                              std::uint16_t flag_4aebe0, LoadingDisplay* display = nullptr);
    bool reduce_health(Unit&, std::int32_t amount);
    void release(std::int16_t index);
    void update(std::int16_t delta, StepContext* frame = nullptr);
    void collect(DrawList& list, DrawQueue& queue, const EffectsView& view);
    void draw(const DrawList& list, DrawQueue& queue, std::uint16_t players = 0, StepContext* frame = nullptr);
    // The draw callback +0xa0 of slot `index`, called from 0x431102;
    // `players` is word 0x5474a0.
    void draw_callback(std::int16_t index, DrawQueue& queue, std::uint16_t players = 0, StepContext* frame = nullptr);
    // Values of the bank pointers that object rows name at +0x98
    // (table 0x4c1730 +16), keyed by their address.
    std::vector<std::pair<std::uint32_t, std::uint32_t>> bank_variables{};
    // 0x431120: the redraw around an object after its draw callback.
    void mark_cells(const Object& object);
    void update_type29(int index, std::int16_t delta, StepContext* frame = nullptr);
    // 0x42bd90. Only isolated, attacker-free direct hits can run
    // without a mission's order ring and team state.
    void damage(StepContext* frame, int building, int unit, std::uint32_t amount);
    // 0x41e900 without its call trace entry.
    void mark_rectangle(std::int16_t x, std::int16_t y, std::int16_t w, std::int16_t h);

private:
    void delayed(int index, std::int16_t delta);
    void update_type4(int index, std::int16_t delta);
    void update_type11(int index, std::int16_t delta);
    void draw_type29(Object& object, DrawQueue& queue);
    void draw_type4(const Object& object);
    void draw_type13(const Object& object, DrawQueue& queue, std::uint16_t players);
    void draw_type27(const Object& s, DrawQueue& queue);
    void change_tiles(const Object& object);
    void targets(const Object& object, int phase, StepContext* frame);
};
}
