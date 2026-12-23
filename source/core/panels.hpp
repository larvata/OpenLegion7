#pragma once
#include "tiles.hpp"
#include "fog.hpp"
#include "mission_effects.hpp"

#include <stdexcept>

namespace legion {
struct SpriteExtentError : std::runtime_error {
    std::uint32_t offset, site;
    explicit SpriteExtentError(std::uint32_t value, std::uint32_t site = 0x4084d1)
        : std::runtime_error(site == 0x4084d1 ? "Sprite header outside bank at 0x4084d1" :
                            site == 0x4085d8 ? "Sprite pair outside bank at 0x4085d8" :
                            site == 0x4085e0 ? "Second sprite byte outside bank at 0x4085e0" :
                            "Sprite byte outside bank at 0x4085a3"), offset(value), site(site) {}
};

struct MissionOverlays {
    std::uint16_t field_834f8a{};
    std::array<std::array<char, 40>, 11> names{}; // 0x803440
    Record<22> horizontal, vertical; // 0x71b350, 0x756860
    std::array<std::size_t, 11> banks{}; // 0x70e360
};

struct MissionPanels {
    MissionOverlays overlays;
    std::size_t panel{}, shadow{}, cards{}, fog{}, fog_war{}, message{}, top{}, emergency{}, radar{};
    std::size_t small_font{}, large_font{}, info_font{}, alternate_font{};
    std::size_t pointers{}, pointer2{}, move{}, stop{}, attack{}, sides{}, deploy{}, select{}, bless{};
    std::size_t card_faces{}, rank_a{}, rank_b{}, rank_c{}, rank_d{}, rank_e{}, rank_f{};
    std::size_t icons{}, icons_b{}, icons_t{};
    std::uint32_t field_6dd2d0{}, field_6dd190{};
    std::int32_t supertop_last{}, repeated_last{};
    std::size_t bars{}, damage{}, pow{}, damagesm{}, baseanim{}, mineanim{};
    std::size_t boom{}, fog_sprite{}, build{}, id{}, ctfblue{}, ctfred{};
    std::size_t ctfgreen{}, ctfyel{}, ctfblack{}, ctfwhite{}, ctfblue_839310{}, ctfblue_83932c{};
    std::size_t powa{}, powb{}, powc{}, carrier{}, truck{}, lbtank{};
    std::size_t lttank{}, gltank{}, jcltop{}, capital{}, ghtank{}, htop{};
    std::size_t burn{}, fire1{}, fire2{}, lazer1{}, tankfire{}, shell2{};
    std::size_t tfire{}, rocket{}, bang1{}, bang2{}, blood{}, trail2{};
    std::size_t splash{}, explb{}, explc{}, newx{}, metal1{}, metal2{};
    std::size_t metal3{}, frag1{}, frag2{}, frag3{}, frag4{}, frag1a{};
    std::size_t frag2a{}, frag3a{}, frag4a{}, unitfr1{}, unitfr2{}, unitfr3{};
    std::size_t unitfr4{}, unitfr5{}, mech1leg{}, mech1top{}, mech1ct{}, rockmech{};
    std::size_t blegs{}, bhead{}, bchead{}, spidtop{}, troopsh{}, mechshad{};
    std::size_t mmhead{}, mmmiss{}, troop1w{}, troop1f{}, troop1d{}, troop2w{};
    std::size_t troop2f{}, troop2d{}, spider{}, rockbit{}, gunanim{}, supertop{};
    std::size_t cgun{}, banner1{}, mobbase{}, mobbaseb{}, mbtank{}, attank{};
    std::size_t bart{}, mbtank_804330{}, mttank{}, hbtank{}, httank{}, gmtank{};
    std::size_t mtop{}, ntank{}, ntanktop{}, ltroop{}, ctroop{}, slaven2{};
    std::size_t comrun{}, slaven1{}, badcom{}, priest1{}, priest2{}, mortar1{};
    std::size_t mortar2{};
    std::uint32_t blend{}; // 0x4aebe8
    FogImage fog_image; // 0xa57560

    std::int16_t load(const std::filesystem::path& app, GraphicMemory& memory, MissionPalette& palette,
              bool use_arena, std::int16_t terrain, std::uint32_t resolution, std::int16_t side,
              std::uint32_t capital_flag, std::uint32_t asset_pass,
                      LoadingProgress progress = {});
};

struct MissionScreen {
    std::uint32_t field_4d8578{};
    std::uint16_t field_762f60{}, field_85e774{}, field_85e76a{}, field_85e768{};
    std::uint16_t field_80315c{}, field_7166a4{}, field_66cdc8{}, field_66d194{};
    std::uint16_t field_853044{}, field_853028{}, field_834fb4{}, field_834fb2{};
    std::uint16_t field_7733b2{}, field_7733ae{}, field_7733d0{}, field_716630{};
    std::uint16_t field_7166ac{}, field_71a2d8{}, field_762f54{}, field_8464e0{};
    std::uint16_t field_7ffed2{}, field_719f8a{}, field_4c1dac{};
    std::array<std::uint16_t, 6> field_857500{}, field_66d400{}, field_66d3c0{}, field_67fdd0{};
    std::array<std::uint16_t, 6> field_8392f0{}, field_75a9e0{}, field_75a9d0{}, field_71b2f0{};
    std::array<std::uint16_t, 6> field_71b310{}, field_753400{}, field_753420{}, field_716740{};
    std::array<std::uint16_t, 6> field_716760{}, field_66cd50{}, field_77b4c0{}, field_77b4a0{};
};

struct MissionGraphics {
    MissionScreen screen;
    void enter_screen(std::uint32_t field_50748c, std::uint32_t resolution,
                      LoadingDisplay& display, const std::function<void(unsigned)>& sleep_ms);
    GraphicMemory memory;
    MissionPalette palette;
    TerrainTiles tiles;
    MissionPanels panels;
    MissionSoundList sound_list;
    std::array<std::uint32_t, 100> sample_handles{}; // 0x859590
    void begin_audio(std::int16_t players, LoadingProgress progress);
    void prepare_effects(const std::filesystem::path& app, LoadingProgress progress);
    void finish_palette(LoadingProgress progress);
    void finish_without_sound(const std::filesystem::path& app, std::int16_t players,
                              LoadingProgress progress);
    std::uint32_t animation_4afbe4{};

    // Fresh mission, 0x4b5658 zero, through the branch to 0x413554.
    void load_visible(const std::filesystem::path& app, const Record<16>& time,
                      bool use_arena, std::int16_t terrain, std::int16_t mission,
                      std::uint32_t resolution, std::int16_t side,
                      std::uint32_t capital_flag, std::uint32_t asset_pass,
                      LoadingDisplay& display, std::uint32_t& count,
                      const std::function<void()>& restore_slot = {});
};
}
