#pragma once
#include "record.hpp"
#include "direction.hpp"
#include "loading_display.hpp"
#include <filesystem>
#include <string_view>

namespace legion {
struct GameTables {
    enum class Rules { load, defer };
    explicit GameTables(const std::filesystem::path& app, Rules rules = Rules::load);
    void load_rules(const std::filesystem::path& app); // 0x402390
    void load_stuff(const std::filesystem::path& data); // 0x4716e0

    DirectionTable direction;
    // Empty indoor selections 2576 and 2608 reach .rsrc and .reloc.
    Record<32> resource_ac8b10, reloc_ad6510;
    // 0x4b4ce8, 0x4b4f40, 0x4b5198 and 0x4b53f0
    std::array<std::array<Record<40>, 15>, 4> movies;
    Record<54> scan; // 0x4c1d70, DirectInput key index to message character
    Record<192> abilities; // 0x4c1ed0, eight 20-byte names, level and cost words
    Record<48> fire_colors; // 0x4d8aa0, sixteen 8-bit RGB triples
    Record<54> bitmap_header; // 0x4d8ad0, includes the original file size field
    Record<0x4d9798 - 0x4d8b08> smoke_spans;
    Record<14 * 4> smoke_shapes; // 0x4d9798
    Record<13 * 8> reward_labels; // 0x4af5c0, reversed
    Record<80> destination_x, destination_y; // 0x4b0c00 and 0x4b0c50
    Record<17 * 121> visibility_masks; // 0x4baf28
    Record<128> sight_fade; // 0x4bb738, 11 x 11 light added around seen units
    Record<64 * 2> power_up_types; // 0x4af878, words picked by rand & 0x3f at 0x41a924
    // 0x4c4210, 0x4c4238, 0x4c4260, 0x4c4288: 20-word lists of unit types
    // and the building type that makes each (0x4698f0).
    Record<4 * 20 * 2> unit_choices;
    // 0x4c20c4: the 12 bytes before 0x4c20d0, read as the flags of card -1
    // (an empty hand slot) by the computer card play.
    Record<12> card_flags_before;
    // FindGoodDest 0x424460: a direction from the sign pair (0x4b5ed0, nine
    // words) and the steps of the eight directions (0x4b9e48 x, 0x4b9e68 y).
    Record<0x800> mech_heights; // 0x4b5e1e includes the word read by pose -1
    Record<18> direction_4b5ed0;
    Record<64> steps_4b9e48;
    Record<64> radar_colors; // 0x4c45e0
    Record<8> cleared_tiles; // 0x4b5b98
    Record<20> building_limit_message; // 0x4b811c
    Record<44> variant_vehicles; // 0x4ae5fc
    Record<43 * 4> vehicle_translation; // 0x4adb38
    Record<44 * 4> unit_values; // 0x4c4390
    Record<23 * 2> building_values; // 0x4c4440
    Record<23 * 10> building_tech; // 0x4addc0
    Record<44 * 10> vehicle_tech; // 0x4ae0e0
    Record<112> card_limits; // 0x4af908
    Record<224> card_exclusions; // 0x4af978
    Record<56 * 12> card_flags; // 0x4c20d0, stride 12
    Record<128> initial_deck; // 0x4afa58
    Record<40> initial_teams; // 0x4b0ca0, also the radar colours of 0x78bdd0 marks
    // 0x4b5b10: radar unit colours by speed eighth, own 3 x 3 shape, enemy shape.
    Record<48> radar_unit_marks;
    Record<4096> random_table; // 0x4afc00
    Record<1024> sine, cosine; // 0x4b9e88 and 0x4ba288
    std::array<Record<516>, 40> buildings; // 0x4bb7b8
    std::array<Record<76>, 50> units;      // 0x4c0858
    std::array<Record<32>, 45> effects;    // 0x4c1730
    Record<1600> field_4b5ee8;
    std::array<Record<76>, 80> editor;     // 0x5b4d30, addresses remain guest VAs
    std::int32_t last_editor{};
    using Dependencies = Record<80 * 80 * 2>;
    Dependencies depend, vdepend, build;

    Record<0x4b84f4 - 0x4b8294> editor_labels;
    Record<0x4b66e0 - 0x4b6658> editor_dialog;
    const auto& building_tokens() const { return building_names; }
    const auto& vehicle_tokens() const { return unit_names; }
    int placement_type(std::string_view name) const;

private:
    Record<23 * 20> building_names;
    Record<44 * 20> unit_names;
    Record<32 * 4> editor_indices;
    void bind_editor();
    bool load_dependencies(const std::filesystem::path& data, const char* name,
                           Dependencies& output, bool buildings_only);
};

// 0x40f743 through 0x40f94e with progress drawing suppressed.
struct MissionOffsets {
    void load(const std::filesystem::path& app, LoadingProgress progress = {});
    Record<256> lookup_9d5ef0;
    Record<80 * 32 * 2> tox, toy;
    Record<80 * 64 * 2> w1ox, w1oy, w2ox, w2oy;
    std::uint32_t last_file_size{};
};
}
