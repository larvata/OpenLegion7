#include "bitmap.hpp"
#include "files.hpp"
#include "tiles.hpp"
#include "panels.hpp"
#include "reference.hpp"
#include "sprite.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

int verify_assets(const char* reference, const char* app) {
    const auto bank = legion::load_logo(app);
    std::ifstream input(reference, std::ios::binary);
    auto compare = [&](const auto& words, const char* name) {
        for (std::size_t i = 0; i < words.size(); ++i) {
            const int low = input.get(), high = input.get();
            if (high == EOF || low == EOF) throw std::runtime_error("Short asset trace");
            const int expected = low | (high << 8);
            if (expected != words[i]) {
                std::cerr << name << " word " << i << " expected " << expected
                          << " got " << words[i] << '\n';
                throw std::runtime_error("Asset mismatch");
            }
        }
    };
    compare(bank.palette, "LOGO.COL");
    legion::Frame screen{};
    legion::draw_logo(screen, bank);
    compare(screen, "logo");
    auto clipped = [&](std::int16_t x, std::int16_t y, const char* name) {
        screen.fill(0x5a5a);
        bank.draw(screen, 0, x, y);
        compare(screen, name);
    };
    clipped(-251, -15, "upper left");
    clipped(310, 440, "lower right");
    clipped(5003, 103, "shadow");
    for (int id = 0; id < 6; ++id) {
        for (int fail = 0; fail < (id ? 1 : 3); ++fail) {
            screen.fill(0xa5a5);
            legion::BitmapDisplay display;
            int calls = 0;
            const auto which = legion::BitmapDisplay::Screen(id);
            int result;
            if (fail) {
                result = display.draw(screen, which, 'D', [&](std::string_view name)
                            -> std::optional<std::vector<std::uint8_t>> {
                    if (++calls <= fail) return {};
                    if (name != "D\\\\data\\opnauto.bmp") throw std::runtime_error("Bitmap retry mismatch");
                    return legion::read_graphic(legion::find_file(legion::find_file(app, "DATA"), "OPNAUTO.BMP"));
                });
            } else {
                result = display.draw(screen, which, app);
                calls = 1;
            }
            const std::array<std::uint16_t, 8> values{
                std::uint16_t(result), 0, std::uint16_t(calls), 0, std::uint16_t(fail), 0,
                std::uint16_t(display.consumed), std::uint16_t(display.consumed >> 16)};
            compare(values, "BMP return, opens and bytes");
            for (auto data : {std::span<const std::uint8_t>(display.header), std::span<const std::uint8_t>(display.retry)})
                for (auto value : data)
                    if (input.get() != value) throw std::runtime_error("BMP header or retry mismatch");
            compare(screen, "BMP");
        }
    }
    if (input.peek() != EOF || input.bad()) throw std::runtime_error("Invalid asset trace ending");
    std::cout << "Matched LOGO palette and four sprite surfaces and eight BMP cases\n";
    return 0;
}

int verify_mission_palette(const char* reference, const char* app) {
    Reference trace(reference);
    legion::Record<16> time;
    unsigned offset = 0;
    for (auto value : {1997, 10, 3, 1, 12, 34, 56, 789}) {
        time.set16(offset, value);
        offset += 2;
    }
    legion::MissionPalette palette;
    palette.log_index = 63;
    for (auto& entry : palette.log) entry.bytes.fill(0xa5);
    auto load = [&](int terrain, int mission, bool arena, unsigned capacity, bool active = true) {
        legion::GraphicMemory memory;
        memory.arena.resize(capacity);
        memory.used = 32;
        std::uint32_t animation = 0x12345678;
        palette.load(app, memory, arena, time, {}, terrain, mission, animation, active);
        trace.bytes(palette.local_time.bytes, "GetLocalTime");
        trace.check(palette.field_7ffe50, 2, "0x7ffe50");
        trace.check(palette.log_index, 2, "log cursor");
        trace.check(animation, 4, "animation pointer");
        for (unsigned i = 0; i < 13; ++i) trace.check(palette.filename[i], 1, "COL filename");
        trace.bytes(palette.signature.bytes, "COL signature");
        trace.check(palette.last_file_size, 4, "file size");
        trace.check(memory.used, 4, "arena cursor");
        trace.check(memory.total, 4, "allocated bytes");
        trace.check(memory.blocks.size(), 2, "allocation count");
        auto address = [](const auto& block) { return block.in_arena ? 0x300000 + block.offset : 0x1b0000u; };
        const auto& block = memory.blocks.at(0);
        trace.check(block.in_arena, 2, "allocation flag");
        trace.check(address(block), 4, "allocation address");
        trace.check(block.size, 4, "allocation size");
        trace.check(address(memory.blocks.at(palette.palette_block)), 4, "palette pointer");
        trace.bytes(memory.bytes(palette.palette_block), "raw COL");
        trace.bytes(palette.remap.bytes, "remap");
        trace.bytes(palette.source.bytes, "palette");
        trace.rows(palette.variants, "palette variant");
        trace.bytes(palette.rgb565.bytes, "packed colors");
        trace.bytes(palette.pairs.bytes, "packed pixel pairs");

        palette.buffers_ready = false;
        palette.load_xfd(app, memory, arena, terrain);
        trace.check(memory.blocks.size(), 2, "buffer count");
        trace.check(memory.total, 4, "buffer bytes");
        trace.check(palette.buffers_ready, 2, "0x4d7df0");
        auto buffer_address = [&](std::size_t index) {
            const auto& allocation = memory.blocks.at(index);
            if (allocation.in_arena) return 0x300000u + allocation.offset;
            return allocation.size == 65536 ? 0x270000u : 0x280000u;
        };
        trace.check(buffer_address(palette.scratch_block), 4, "0x4d7dec");
        trace.check(buffer_address(palette.scratch_block), 4, "0xaa2684");
        trace.check(buffer_address(palette.xfd_block), 4, "0xaa210c");
        trace.check(buffer_address(palette.xfd_block), 4, "0x6688f4");
        trace.bytes(palette.red.bytes, "red");
        trace.bytes(palette.green.bytes, "green");
        trace.bytes(palette.blue.bytes, "blue");
        trace.bytes(palette.squares.bytes, "squares");
        for (unsigned i = 0; i < 13; ++i) trace.check(palette.filename[i], 1, "XFD filename");
        trace.check(palette.last_file_size, 4, "XFD size");
        trace.bytes(memory.bytes(palette.xfd_block), "XFD");
        palette.load_xfd(app, memory, arena, terrain);
        trace.check(memory.blocks.size(), 2, "reuse count");
        trace.check(memory.total, 4, "reuse bytes");
        trace.check(buffer_address(palette.xfd_block), 4, "reused XFD");
    };
    load(0, 1, false, 0);
    load(1, 3, true, 801);
    load(2, 2, true, 800);
    load(2, 3, true, 799);
    load(2, 9, true, 801);
    load(2, 12, false, 0);
    load(3, 12, true, 801);
    load(1, 1, true, 400000, false);
    trace.rows(palette.log, "log");
    trace.finish();
    std::cout << "Matched eight mission palettes, RGB565 pairs and XFD loads\n";
    return 0;
}

int verify_tiles(const char* reference, const char* app) {
    Reference trace(reference);
    for (unsigned pass = 0; pass < 4; ++pass) {
        const unsigned resolution = pass != 0;
        const bool tail = pass >= 2;
        for (int terrain = tail ? 2 : 0; terrain < (tail ? 3 : 4); ++terrain) {
            legion::GraphicMemory memory;
            memory.arena_mapped = tail;
            memory.arena.resize(pass == 3 ? 0x6000000 : 0x800000, tail ? 0xa5 : 0);
            legion::MissionPalette palette;
            std::uint32_t animation = 0;
            palette.load(app, memory, true, {}, {}, terrain, 3, animation, false);
            palette.load_xfd(app, memory, true, terrain);
            legion::TerrainTiles tiles;
            std::uint32_t stopped = 0;
            try {
                tiles.load(app, memory, palette, true, terrain, resolution);
            } catch (const legion::TileReadError& error) {
                stopped = static_cast<std::uint32_t>(error.offset);
            }
            const auto name = "terrain " + std::to_string(terrain) + " res " + std::to_string(resolution);
            trace.check(stopped, 4, name + " read boundary");
            trace.check(tiles.last, 4, name + " high index");
            trace.check(tiles.mode, 4, name + " mode");
            trace.check(palette.last_file_size, 4, name + " last file");
            trace.check(memory.used, 4, name + " arena cursor");
            trace.check(memory.blocks.size(), 2, name + " allocation count");
            trace.bytes(memory.bytes(tiles.bank), name + " bank");
            if (tail) {
                auto data = memory.mapped(tiles.bank);
                if (pass == 3) data = data.first(22982004);
                trace.bytes(data.subspan(memory.bytes(tiles.bank).size()), name + " mapped tail");
            }
            if (tiles.mode == 2)
                for (auto index : tiles.troops) trace.bytes(memory.bytes(index), name + " troops");
        }
    }
    trace.finish();
    std::cout << "Matched both modes and TILES2 file, arena and full conversion cases\n";
    return 0;
}

int verify_panels(const char* reference, const char* app) {
    Reference trace(reference);
    for (unsigned pass = 0; pass < 5; ++pass) {
        const bool full = pass < 2 || pass == 4;
        const unsigned resolution = pass == 4 ? 1 : pass & 1;
        for (int terrain = 0; terrain < 4; ++terrain) {
            legion::GraphicMemory memory;
            memory.arena_mapped = pass == 4;
            memory.arena.resize(0x800000);
            legion::MissionPalette palette;
            std::uint32_t animation = 0;
            palette.load(app, memory, true, {}, {}, terrain, 3, animation, false);
            palette.load_xfd(app, memory, true, terrain);
            legion::MissionPanels p;
            auto& overlays = p.overlays;
            overlays.field_834f8a = 0xffff;
            for (auto& name : overlays.names) name.fill(static_cast<char>(0xa5));
            overlays.horizontal.bytes.fill(0xa5);
            overlays.vertical.bytes.fill(0xa5);
            std::int16_t result = -1;
            const auto side = (terrain ^ resolution) & 1;
            std::uint32_t bad_offset = 0, site = 0;
            try {
                result = p.load(app, memory, palette, true, terrain, resolution, side, side, full);
                if (full && resolution) throw std::runtime_error("Expected unsupported repeated reduction");
            } catch (const legion::SpriteExtentError& error) {
                if (!full || !resolution) throw;
                bad_offset = error.offset;
                site = error.site;
            }
            const auto tag = "terrain " + std::to_string(terrain) + " res " + std::to_string(resolution)
                           + (full ? " full" : " overlays");
            trace.check(p.blend, 4, "0x4aebe8");
            trace.check(palette.last_file_size, 4, tag + " last size");
            trace.check(memory.used, 4, tag + " arena cursor");
            trace.check(memory.blocks.size(), 2, tag + " allocation count");
            if (full) {
                for (auto id : {p.panel, p.shadow, p.cards, p.fog, p.fog_war, p.message, p.top, p.emergency,
                                p.radar, p.small_font, p.large_font, p.info_font, p.alternate_font,
                                p.pointers, p.pointer2, p.move, p.stop, p.attack, p.sides, p.deploy,
                                p.select, p.bless, p.card_faces, p.rank_a, p.rank_b, p.rank_c, p.rank_d,
                                p.rank_e, p.rank_f, p.icons, p.icons_b, p.icons_t})
                    trace.check(0x2000000 + memory.blocks.at(id).offset, 4, tag + " pointer");
                trace.check(p.field_6dd2d0, 4, tag + " capital field 1");
                trace.check(p.field_6dd190, 4, tag + " capital field 2");
                auto pointer = [&](std::size_t id) {
                    trace.check(id ? 0x2000000 + memory.blocks.at(id).offset : 0, 4, tag + " graphics pointer");
                };
                for (auto id : {p.bars, p.damage, p.pow, p.damagesm, p.baseanim, p.mineanim,
                                p.boom, p.fog_sprite, p.build, p.id, p.ctfblue, p.ctfred,
                                p.ctfgreen, p.ctfyel, p.ctfblack, p.ctfwhite, p.ctfblue_839310, p.ctfblue_83932c,
                                p.powa, p.powb, p.powc, p.carrier, p.truck, p.lbtank,
                                p.lttank, p.gltank, p.jcltop, p.capital, p.ghtank, p.htop,
                                p.burn, p.fire1, p.fire2, p.lazer1, p.tankfire, p.shell2,
                                p.tfire, p.rocket, p.bang1, p.bang2, p.blood, p.trail2,
                                p.splash, p.explb, p.explc, p.newx, p.metal1, p.metal2,
                                p.metal3, p.frag1, p.frag2, p.frag3, p.frag4, p.frag1a,
                                p.frag2a, p.frag3a, p.frag4a, p.unitfr1, p.unitfr2, p.unitfr3,
                                p.unitfr4, p.unitfr5, p.mech1leg, p.mech1top, p.mech1ct, p.rockmech,
                                p.blegs, p.bhead, p.bchead, p.spidtop, p.troopsh, p.mechshad,
                                p.mmhead, p.mmmiss, p.troop1w, p.troop1f, p.troop1d, p.troop2w,
                                p.troop2f, p.troop2d, p.spider, p.rockbit, p.gunanim, p.supertop,
                                p.cgun})
                    pointer(id);
                if (resolution) {
                    trace.check(static_cast<std::uint32_t>(p.supertop_last), 4, tag + " supertop count");
                    trace.check(static_cast<std::uint32_t>(p.repeated_last), 4, tag + " repeated count");
                    trace.check(bad_offset, 4, tag + " unavailable sprite offset");
                    trace.check(site, 4, tag + " unavailable sprite instruction");
                    if (memory.arena_mapped) trace.bytes(memory.mapped(p.gunanim), tag + " mapped tail");
                } else {
                    for (auto id : {p.banner1, p.mobbase, p.mobbaseb, p.mbtank, p.attank, p.bart,
                                p.mbtank_804330, p.mttank, p.hbtank, p.httank, p.gmtank, p.mtop,
                                p.ntank, p.ntanktop, p.ltroop, p.ctroop, p.slaven2, p.comrun,
                                p.slaven1, p.badcom, p.priest1, p.priest2, p.mortar1, p.mortar2})
                        pointer(id);
                }
            }
            if (!full || !resolution) {
                trace.check(result, 2, tag + " return AX");
                trace.check(overlays.field_834f8a, 2, tag + " overlay reset");
                for (const auto& name : overlays.names)
                    trace.bytes(std::span(reinterpret_cast<const std::uint8_t*>(name.data()), name.size()),
                                tag + " overlay path");
                trace.bytes(overlays.horizontal.bytes, tag + " overlay x");
                trace.bytes(overlays.vertical.bytes, tag + " overlay y");
                for (auto id : overlays.banks)
                    trace.check(id ? 0x2000000 + memory.blocks.at(id).offset : 0, 4, tag + " overlay bank");
            }
            if (full) {
                trace.bytes(palette.history, tag + " VCLZ history");
                trace.bytes(p.fog_image.bytes, tag + " fog");
            }
            for (unsigned i = 3; i < memory.blocks.size(); ++i)
                trace.bytes(memory.bytes(i), tag + " block " + std::to_string(i));
            if (full) {
                auto bank = memory.bytes(p.fog);
                for (unsigned phase = 0; phase < 4; ++phase) {
                    legion::FogScroll scroll{0x7fc000 + phase*0x1ff000, 0x3f0000 + phase*0x3f0000,
                                             0x7fffff + phase*0x3fe000, 0x7f0000 + phase*0x210000};
                    for (int frame = 0; frame < 2; ++frame) {
                        scroll.animate(bank, p.fog_image);
                        for (auto v : {scroll.x, scroll.y, scroll.transposed_x, scroll.transposed_y})
                            trace.check(v, 4, tag + " fog phase");
                        trace.bytes(bank, tag + " animated fog");
                    }
                }
            }
        }
    }
    trace.finish();
    std::cout << "Matched 20 graphics and overlay cases and 96 animated fog banks\n";
    return 0;
}
