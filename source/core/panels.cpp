#include "panels.hpp"
#include "bim.hpp"
#include <algorithm>

namespace legion {
namespace {
using bim::Bytes;

// 0x408480 compacts the run descriptors and pixels independently, in place.
void reduce_sprites(Bytes data, Bytes colors, Bytes xfd, std::uint32_t blend, std::int32_t last) {
    for (int i = 0; i <= last; ++i) {
        if (i > 65535) throw std::runtime_error("Wrapping sprite index at 0x40871b");
        const auto offset = bim::dword(data, 4 * i);
        if (offset >= data.size() || data.size() - offset < 2) throw SpriteExtentError(offset);
        const std::size_t start = offset;
        std::uint32_t pixels = offset + bim::word(data, start);
        auto output = pixels;
        const auto height = bim::word(data, start + 2);
        bim::store(data, start + 2, height == 1 ? 1 : height / 2);
        std::size_t src = start + 4, dst = src;
        for (unsigned rows = height; rows; --rows) {
            const bool keep = (rows & 1) != 0;
            const auto runs = bim::word(data, src);
            src += 2;
            if (keep) {
                bim::store(data, dst, runs);
                dst += 2;
            }
            for (unsigned n = 0; n < runs; ++n) {
                const auto x = bim::word(data, src);
                const auto length = bim::word(data, src + 2);
                src += 4;
                if (keep) {
                    bim::store(data, dst, x / 2);
                    dst += 2;
                    const auto begin = output;
                    if (length == 1) {
                        if (pixels >= data.size()) throw SpriteExtentError(pixels, 0x4085a3);
                        if (output >= data.size()) throw std::runtime_error("Sprite store outside bank at 0x4085ae");
                        data[output++] = data[pixels];
                    } else {
                        // Even a zero-length run enters the loop once.
                        // Preserve stores before a later pair crosses the mapping.
                        for (unsigned k = 0; k < std::max(1u, length); k += 2) {
                            if (pixels + k >= data.size()) throw SpriteExtentError(pixels + k, 0x4085d8);
                            const auto a = data[pixels + k];
                            if (k + 1 < length && pixels + k + 1 >= data.size())
                                throw SpriteExtentError(pixels + k + 1, 0x4085e0);
                            const auto b = k + 1 < length ? data[pixels + k + 1] : a;
                            if (output >= data.size()) throw std::runtime_error("Sprite store outside bank at 0x4086b3");
                            data[output++] = bim::lookup(colors, xfd, a, b, blend == 1);
                        }
                    }
                    bim::store(data, dst, static_cast<unsigned>(output - begin));
                    dst += 2;
                }
                pixels += length;
            }
        }
    }
}

}

// 0x4103b4 through overlay loading and the progress check at 0x4134cc.
std::int16_t MissionPanels::load(const std::filesystem::path& app, GraphicMemory& memory,
                         MissionPalette& palette, bool use_arena, std::int16_t terrain,
                         std::uint32_t resolution, std::int16_t side,
                         std::uint32_t capital_flag, std::uint32_t asset_pass,
                         LoadingProgress progress) {
    auto load_file = [&](const char* name) {
        return palette.load_graphic(app, memory, use_arena, name);
    };
    auto reduce_block = [&](std::size_t block) {
        blend = 1;
        if (!resolution) return;
        // 0x4084ad uses the most recent file size even for an earlier bank.
        auto data = memory.bytes(block);
        auto source = data;
        const auto& allocation = memory.blocks.at(block);
        if (allocation.in_arena)
            source = Bytes(memory.arena).first(memory.used).subspan(allocation.offset);
        const auto size = palette.last_file_size;
        if (size < 4 || size > source.size())
            throw std::runtime_error("Unported sprite extent at 0x4084ad");
        const auto last = static_cast<std::int32_t>(bim::dword(source, size - 4));
        if (size != data.size()) repeated_last = last;
        reduce_sprites(memory.mapped(block), memory.bytes(palette.palette_block),
                       memory.bytes(palette.xfd_block), blend, last);
    };
    auto sprite = [&](const char* name) {
        const auto block = load_file(name);
        reduce_block(block);
        return block;
    };
    // Both branches join at 0x41324e.
    auto load_overlays = [&] {
        overlays.field_834f8a = 0;
        auto define = [&](unsigned slot, const char (&path)[17], unsigned x, unsigned y) {
            std::copy_n(path, 17, overlays.names[slot].begin());
            overlays.horizontal.set16(2 * slot, x);
            overlays.vertical.set16(2 * slot, y);
        };
        define(2, "GFX\\overlay1.bim", 68, 118);
        define(1, "GFX\\overlay2.bim", 72, 118);
        define(0, "GFX\\overlay3.bim", 72, 118);
        define(3, "GFX\\overlay4.bim", 96, 71);
        define(9, "GFX\\overlayx.bim", 132, 90);
        define(7, "GFX\\overlayy.bim", 96, 82);
        define(8, "GFX\\dooranim.bim", 124, 128);
        if (terrain < 0 || terrain > 3)
            throw std::runtime_error("Unported overlay selection at 0x4133e0");
        auto bank = [&](unsigned slot) { return sprite(overlays.names[slot].data() + 4); };
        overlays.banks[0] = bank(terrain);
        overlays.banks[9] = bank(9);
        overlays.banks[7] = bank(7);
        if (terrain == 3) {
            overlays.banks[8] = bank(8);
            overlays.banks[10] = sprite("fan.bim");
            overlays.horizontal.set16(20, 88);
            overlays.vertical.set16(20, 79);
        }
        progress(); // 0x4134cc
        return std::int16_t{0}; // AX at 0x41354c on the suppressed path
    };
    if (asset_pass != 1) {
        for (unsigned i = 0; i < 51; ++i) progress(); // 0x4131a8
        return load_overlays();
    }

    panel = sprite("pan1.bim");
    shadow = sprite("panelsh.bim");
    cards = sprite("cardpan.bim");
    progress(); // 0x410437
    fog = load_file(terrain == 1 ? "snowfog.bim" : terrain == 3 ? "indfog.bim" : "foggy.bim");
    auto data = memory.bytes(fog);
    build_fog(data, fog_image);
    if (resolution)
        bim::reduce(data, static_cast<std::int32_t>(bim::dword(data, data.size() - 4)),
                    memory.bytes(palette.palette_block), memory.bytes(palette.xfd_block));
    fog_war = sprite("fogwar3.bim");
    progress(); // 0x41052a
    message = sprite("msgblank.bim");
    top = sprite("toppanc.bim");
    emergency = sprite("emer.bim");
    progress(); // 0x410618
    radar = sprite("radarout.bim");
    progress(); // 0x4106b9
    small_font = load_file(resolution ? "fontsml.bim" : "fontsm.bim");
    large_font = load_file(resolution ? "fontbgl.bim" : "fontbg.bim");
    info_font = load_file("infont.bim");
    progress(); // 0x410786
    alternate_font = load_file(resolution ? "fontbg2l.bim" : "fontbg2.bim");

    pointers = sprite("pointers.bim");
    pointer2 = sprite("pointer2.bim");
    progress(); // 0x410870
    move = sprite("ptrmove.bim");
    stop = sprite("ptrstop.bim");
    progress(); // 0x410938
    attack = sprite("ptratta.bim");
    sides = sprite("sides.bim");
    progress(); // 0x410a00
    deploy = sprite("ptrdepl.bim");
    select = sprite("ptrsele.bim");
    bless = sprite("bless.bim");
    progress(); // 0x410aee
    card_faces = sprite(terrain == 3 ? "incards.bim" : "cards.bim");
    rank_a = sprite("ranka.bim");
    rank_b = sprite("rankb.bim");
    rank_c = sprite("rankc.bim");
    rank_d = sprite("rankd.bim");
    rank_e = sprite("ranke.bim");
    rank_f = sprite("rankf.bim");
    progress(); // 0x410c89
    if (side == 0) {
        icons = sprite(terrain == 3 ? "icons1.bim" : "iconsr.bim");
        icons_b = sprite("iconsb.bim");
        icons_t = sprite("iconst.bim");
    } else {
        icons = sprite(terrain == 3 ? "icons2.bim" : "iconsr1.bim");
        icons_b = sprite("iconsb1.bim");
        icons_t = sprite("iconst1.bim");
    }
    progress(); // 0x410e05

    bars = sprite("bars.bim"); // 0x7733a0
    damage = sprite("damage.bim"); // 0x7166a0
    progress(); // 0x410ecd
    pow = sprite("pow.bim"); // 0x7f7e20
    damagesm = sprite("damagesm.bim"); // 0x8042f0
    baseanim = sprite("baseanim.bim"); // 0x7733d8
    mineanim = sprite("mineanim.bim"); // 0x6dd274
    progress(); // 0x410fe1
    boom = load_file("boom.bim"); // 0x66cdc0
    fog_sprite = sprite("fog.bim"); // 0x7ffea0
    build = sprite("build.bim"); // 0x668ca4
    id = load_file(resolution ? "idl.bim" : "id.bim"); // 0x83a340
    ctfblue = load_file("ctfblue.bim"); // 0x839314
    ctfred = load_file("ctfred.bim"); // 0x839318
    ctfgreen = load_file("ctfgreen.bim"); // 0x83931c
    ctfyel = load_file("ctfyel.bim"); // 0x839320
    ctfblack = load_file("ctfblack.bim"); // 0x839324
    ctfwhite = load_file("ctfwhite.bim"); // 0x839328
    ctfblue_839310 = load_file("ctfblue.bim"); // 0x839310
    ctfblue_83932c = load_file("ctfblue.bim"); // 0x83932c
    progress(); // 0x41116d

    powa = sprite("powa.bim"); // 0x71b320
    powb = sprite("powb.bim"); // 0x78fdd0
    powc = sprite("powc.bim"); // 0x79fde0
    progress(); // 0x41125b
    carrier = sprite("carrier.bim"); // 0x70d824
    truck = sprite("truck.bim"); // 0x6dd2e4
    progress(); // 0x411323
    lbtank = sprite("lbtank.bim"); // 0x75ed44
    lttank = sprite("lttank.bim"); // 0x66cda8
    progress(); // 0x4113eb
    gltank = sprite("gltank.bim"); // 0x762f58
    jcltop = sprite("jcltop.bim"); // 0x66cdb4
    progress(); // 0x4114b3
    progress(); // 0x41152e
    progress(); // 0x4115a9
    if (capital_flag == 1) {
        capital = load_file("capital.bim");
        field_6dd2d0 = 180;
        field_6dd190 = 279;
        reduce_block(capital);
    }
    progress(); // 0x411668
    progress(); // 0x4116e3
    ghtank = sprite("ghtank.bim"); // 0x6dd2e8
    htop = sprite("htop.bim"); // 0x70db70
    progress(); // 0x4117ab
    burn = sprite("burn.bim"); // 0x77b4b0
    progress(); // 0x41184c
    fire1 = sprite("fire1.bim"); // 0x672d4c
    fire2 = sprite("fire2.bim"); // 0x6d3914
    progress(); // 0x411914
    lazer1 = sprite("lazer1.bim"); // 0x719f80
    tankfire = sprite("tankfire.bim"); // 0x6683c4
    shell2 = sprite("shell2.bim"); // 0x66d410
    tfire = sprite("tfire.bim"); // 0x6683c0
    progress(); // 0x411a28
    rocket = sprite("rocket.bim"); // 0x858510
    bang1 = sprite("bang1.bim"); // 0x7533c0
    progress(); // 0x411af0
    bang2 = sprite("bang2.bim"); // 0x762f50
    progress(); // 0x411b91
    blood = sprite(terrain == 3 ? "blood.bim" : "trail.bim"); // 0x7166b8
    trail2 = sprite("trail2.bim"); // 0x71a160
    splash = sprite("splash.bim"); // 0x7fbe40
    progress(); // 0x411c94
    explb = sprite("explb.bim"); // 0x7ffed8
    explc = sprite("explc.bim"); // 0x804060
    progress(); // 0x411d5c
    newx = sprite("newx.bim"); // 0x804710
    progress(); // 0x411dfd
    metal1 = sprite("metal1.bim"); // 0x85e764
    metal2 = sprite("metal2.bim"); // 0x805de4
    metal3 = sprite("metal3.bim"); // 0x839300
    progress(); // 0x411eeb
    frag1 = sprite("frag1.bim"); // 0x859530
    frag2 = sprite("frag2.bim"); // 0x859534
    frag3 = sprite("frag3.bim"); // 0x859538
    frag4 = sprite("frag4.bim"); // 0x85953c
    progress(); // 0x411fff
    frag1a = sprite("frag1a.bim"); // 0x859540
    frag2a = sprite("frag2a.bim"); // 0x859544
    frag3a = sprite("frag3a.bim"); // 0x859548
    frag4a = sprite("frag4a.bim"); // 0x85954c
    progress(); // 0x412113
    unitfr1 = sprite("unitfr1.bim"); // 0x716650
    unitfr2 = sprite("unitfr2.bim"); // 0x6df3d0
    unitfr3 = sprite("unitfr3.bim"); // 0x80342c
    progress(); // 0x412201
    unitfr4 = sprite("unitfr4.bim"); // 0x7ffe80
    unitfr5 = sprite("unitfr5.bim"); // 0x773404
    progress(); // 0x4122c9
    mech1leg = sprite("mech1leg.bim"); // 0x6dd2e0
    mech1top = sprite("mech1top.bim"); // 0x716d60
    progress(); // 0x412391
    mech1ct = sprite("mech1ct.bim"); // 0x70da48
    rockmech = sprite("rockmech.bim"); // 0x6e5c20
    progress(); // 0x412459
    blegs = sprite("blegs.bim"); // 0x803110
    bhead = sprite("bhead.bim"); // 0x672d44
    progress(); // 0x412521
    bchead = sprite("bchead.bim"); // 0x8056c4
    spidtop = sprite("spidtop.bim"); // 0x8042f8
    progress(); // 0x4125e9
    troopsh = sprite("troopsh.bim"); // 0x804064
    mechshad = sprite("mechshad.bim"); // 0x8046e0
    mmhead = sprite("mmhead.bim"); // 0x71a164
    mmmiss = sprite("mmmiss.bim"); // 0x6df134
    progress(); // 0x4126fd
    troop1w = sprite("troop1w.bim"); // 0x70d870
    troop1f = sprite("troop1f.bim"); // 0x80430c
    troop1d = sprite("troop1d.bim"); // 0x8464e4
    progress(); // 0x4127eb
    troop2w = sprite("troop2w.bim"); // 0x716d40
    troop2f = sprite("troop2f.bim"); // 0x672d48
    troop2d = sprite("troop2d.bim"); // 0x67ad80
    progress(); // 0x4128d9
    spider = sprite("spider.bim"); // 0x6ccad4
    rockbit = sprite("rockbit.bim"); // 0x803e70

    gunanim = sprite("gunanim.bim"); // 0x71669c
    supertop = load_file("supertop.bim"); // 0x753430
    reduce_block(gunanim);
    supertop_last = repeated_last;
    cgun = load_file("cgun.bim"); // 0x753418
    reduce_block(gunanim);
    progress(); // 0x412a1d

    banner1 = sprite("banner1.bim"); // 0x6dd178
    mobbase = sprite("mobbase.bim"); // 0x804308
    mobbaseb = sprite("mobbaseb.bim"); // 0x70d850
    progress(); // 0x412b0b
    mbtank = sprite("mbtank.bim"); // 0x67fd90
    attank = sprite("attank.bim"); // 0x77b4d0
    bart = sprite("bart.bim"); // 0x803434
    mbtank_804330 = sprite("mbtank.bim"); // 0x804330
    mttank = sprite("mttank.bim"); // 0x7568c4
    progress(); // 0x412c45
    hbtank = sprite("hbtank.bim"); // 0x66cdb0
    httank = sprite("httank.bim"); // 0x71b3b4
    gmtank = sprite("gmtank.bim"); // 0x66d900
    mtop = sprite("mtop.bim"); // 0x672d70
    ntank = sprite("ntank.bim"); // 0x83a3f8
    ntanktop = sprite("ntanktop.bim"); // 0x7166b0
    progress(); // 0x412da5
    ltroop = sprite("ltroop.bim"); // 0x6dd2d4
    progress(); // 0x412e46
    ctroop = sprite("ctroop.bim"); // 0x6e5c40
    progress(); // 0x412ee7
    slaven2 = sprite("slaven2.bim"); // 0x6683bc
    comrun = sprite("comrun.bim"); // 0x6724a0
    slaven1 = sprite("slaven1.bim"); // 0x70db1c
    badcom = sprite("badcom.bim"); // 0x6ccf00
    progress(); // 0x412ffb
    priest1 = sprite("priest1.bim"); // 0x804300
    priest2 = sprite("priest2.bim"); // 0x75ed4c
    mortar1 = sprite("mortar1.bim"); // 0x6df0f4
    mortar2 = sprite("mortar2.bim"); // 0x66cd2c
    // 0x413115 passes 0x70db58 unchanged through 0x408480 at res=0.
    if (resolution) throw std::runtime_error("Unported sprite pointer at 0x413115");
    progress(); // 0x413128
    return load_overlays();
}

void MissionGraphics::load_visible(const std::filesystem::path& app, const Record<16>& time,
                                   bool use_arena, std::int16_t terrain, std::int16_t mission,
                                   std::uint32_t resolution, std::int16_t side,
                                   std::uint32_t capital_flag, std::uint32_t asset_pass,
                                   LoadingDisplay& display, std::uint32_t& count,
                                   const std::function<void()>& restore_slot) {
    const LoadingProgress progress{&display, count};
    palette.load(app, memory, use_arena, time, restore_slot, terrain, mission,
                 animation_4afbe4, display.back != nullptr, progress);
    progress(); // 0x4100ca
    palette.load_xfd(app, memory, use_arena, terrain);
    progress(); // 0x41018f
    tiles.load(app, memory, palette, use_arena, terrain, resolution, progress);
    panels.load(app, memory, palette, use_arena, terrain, resolution, side,
                capital_flag, asset_pass, progress);
}

// 0x413554..0x414e7d, single player with 0x4d85a0 != 1.
void MissionGraphics::finish_without_sound(const std::filesystem::path& app, std::int16_t players,
                                           LoadingProgress progress) {
    begin_audio(players, progress);
    prepare_effects(app, progress);
    finish_palette(progress);
}

void MissionGraphics::begin_audio(std::int16_t players, LoadingProgress progress) {
    if (players > 1) throw std::runtime_error("Unported 0x40c320 at 0x413565");
    progress();
    palette.append_log("Loading Music");
}

void MissionGraphics::prepare_effects(const std::filesystem::path& app, LoadingProgress progress) {
    progress();
    sound_list.populate(app);
    progress();
    sample_handles.fill(0);
    palette.append_log("Loading Sound Effects");
}

void MissionGraphics::finish_palette(LoadingProgress progress) {
    palette.append_log("Palette Stuff");
    animation_4afbe4 = 0;
    progress();
    palette.build_shades(memory);
    progress();
}

// 0x414e7e..0x4152b5. The target's mode probe at 0x494a50 always
// returns one. 0x4948d0, 0x494ac0, 0x494ad0 and 0x4948e0 only return.
void MissionGraphics::enter_screen(std::uint32_t field_50748c, std::uint32_t resolution,
                                   LoadingDisplay& display,
                                   const std::function<void(unsigned)>& sleep_ms) {
    sleep_ms(750);
    if (resolution == 1) {
        screen.field_4d8578 = 1;
    } else {
        palette.append_log(field_50748c == 1 ? "DDSetMode(640,480,16). After Loading"
                                             : "DDSetMode(640,480,8). After Loading");
    }
    auto colors = memory.bytes(palette.palette_block);
    for (auto& byte : colors.first(768)) byte = static_cast<std::uint8_t>(byte << 2);
    palette.append_log("CLSOSB(). After Loading");
    if (display.back) display.back->fill(0); // 0x493060
    palette.append_log("DubBuff(). After Loading");
    display.flip();

    // 0x4150bc writes the same dimensions even after a 320 x 240 request.
    screen.field_762f60 = 640;
    screen.field_85e774 = 480;
    screen.field_85e76a = 0;
    screen.field_85e768 = 0;
    screen.field_80315c = 20;
    screen.field_7166a4 = 13;
    screen.field_66cdc8 = 4;
    screen.field_66d194 = 4;
    screen.field_853044 = 505;
    screen.field_853028 = 8;
    screen.field_834fb4 = 0;
    screen.field_834fb2 = 0;
    screen.field_7733b2 = 141;
    screen.field_7733ae = 418;
    screen.field_7733d0 = screen.field_7733b2 - 64;
    screen.field_716630 = screen.field_7733ae + 18;
    screen.field_7166ac = screen.field_716630 + 24;
    screen.field_71a2d8 = 1;
    screen.field_762f54 = 1;
    screen.field_8464e0 = 0xffff;
    screen.field_7ffed2 = 0xffff;
    screen.field_719f8a = 0xffff;
    screen.field_4c1dac = 10;
    for (unsigned i = 0; i < 6; ++i) {
        screen.field_857500[i] = 1;
        screen.field_66d400[i] = 74;
        screen.field_66d3c0[i] = 12;
        screen.field_67fdd0[i] = 20;
        screen.field_8392f0[i] = 15;
        screen.field_75a9e0[i] = 4;
        screen.field_75a9d0[i] = 92;
        screen.field_71b2f0[i] = 4;
        screen.field_71b310[i] = 160;
        screen.field_753400[i] = 0;
        screen.field_753420[i] = 0;
        screen.field_716740[i] = 270;
        screen.field_716760[i] = 16;
        screen.field_66cd50[i] = screen.field_716740[i] - 16;
        screen.field_77b4c0[i] = screen.field_716760[i] - 1;
        screen.field_77b4a0[i] = screen.field_77b4c0[i] + 24;
    }
    palette.append_log("Clearing Screen");
    auto wait = [&] {
        sleep_ms(16); // 0x494900 tail-jumps to 0x450bf0
        display.update_cursor();
    };
    wait();
    display.flip();
    for (int i = 0; i < 2; ++i) {
        if (display.back) display.back->fill(0);
        wait();
        display.flip();
        wait();
    }
}
}
