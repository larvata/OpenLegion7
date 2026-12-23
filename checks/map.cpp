#include "briefing.hpp"
#include "map_start.hpp"
#include <fstream>
#include <iostream>
#include <span>
#include <stdexcept>

namespace {
std::uint32_t little(std::istream& input, unsigned width) {
    std::uint32_t value = 0;
    for (unsigned i = 0; i < width; ++i) {
        const int byte = input.get();
        if (byte == EOF) throw std::runtime_error("Short map trace");
        value |= static_cast<std::uint32_t>(byte) << (8 * i);
    }
    return value;
}
}

int verify_maps(const char* reference, const char* app) {
    std::ifstream input(reference, std::ios::binary);
    const auto language = little(input, 4);
    const auto game_text = legion::load_game_text(app, language);
    for (unsigned i = 0; i < game_text.rows.size(); ++i) {
        for (auto c : game_text.rows[i]) {
            if (little(input, 1) != static_cast<unsigned char>(c)) {
                std::cerr << "GameText row " << i << " differs\n";
                return 1;
            }
        }
    }
    legion::CampaignState state;
    legion::PreparedMission output;
    auto check = [&](int number, legion::MapLayers& layers, unsigned mode, legion::MissionMap* mission,
                     const legion::BriefingAssets* assets) {
        auto compare = [&](const char* name, std::span<const std::uint8_t> bytes) {
            for (std::size_t i = 0; i < bytes.size(); ++i) {
                const auto expected = little(input, 1);
                if (expected != bytes[i]) {
                    std::cerr << name << " map " << number << " byte " << i << " expected "
                              << expected << " got " << unsigned(bytes[i]) << '\n';
                    throw std::runtime_error("Map mismatch");
                }
            }
        };
        auto check_layers = [&] {
            compare("MAPT", layers.t);
            compare("MAPL", layers.l);
            compare("MAPO", layers.o);
            compare("MAPOVL", layers.ovl);
            compare("MAPCX", layers.cx);
            compare("MAPCY", layers.cy);
            compare("MAPCT", layers.ct);
            if (little(input, 2) != layers.coordinate_count || little(input, 4) != layers.last_file_size) {
                std::cerr << "Map " << number << " post-load globals differ\n";
                throw std::runtime_error("Map metadata mismatch");
            }
        };
        check_layers();
        auto& grids = output.grids;
        grids.coordinate_types.fill(0xa5);
        grids.grid_70e620.fill(0xa5);
        grids.grid_668cf0.fill(0xa5);
        grids.grid_672d80.fill(0xa5);
        grids.grid_66da10.fill(0xa5);
        if (mission) {
            output.forward.fill(0xa5a5a5a5);
            output.inverse.fill(0xa5a5a5a5);
            for (auto& line : output.briefing) line.fill(static_cast<char>(0xa5));
            legion::prepare_mission(*mission, state, output);
            auto field = [&](const char* name, std::uint32_t actual, unsigned size = 4) {
                const auto expected = little(input, size);
                if (expected != actual) {
                    std::cerr << name << " map " << number << " expected " << expected
                              << " got " << actual << '\n';
                    throw std::runtime_error("Mission preparation mismatch");
                }
            };
            for (unsigned i = 0; i < 480; ++i) field("original cleared briefing", 0, 1);
            field("terrain", static_cast<std::uint16_t>(output.terrain), 2);
            field("variant", output.variant, 2);
            field("cycle", state.cycle);
            field("RNG", state.random.state());
            for (auto value : output.forward) field("forward", value);
            for (auto value : output.inverse) field("inverse", value);
            for (auto value : output.ruin) field("ruin", value);
            for (const auto& line : output.briefing)
                for (auto byte : line) field("briefing", static_cast<unsigned char>(byte), 1);
            const auto& objects = output.objects;
            field("object count", objects.count, 2);
            for (auto table : {&objects.x, &objects.y, &objects.width, &objects.height, &objects.tile})
                for (auto value : *table) field("object", static_cast<std::uint16_t>(value), 2);
            field("indoor count", objects.indoor_count);
            for (auto table : {&objects.indoor_x, &objects.indoor_y, &objects.indoor_frame})
                for (auto value : *table) field("indoor object", static_cast<std::uint32_t>(value));
            for (auto palette : {&assets->font.palette, &assets->body, &assets->highlight,
                                 &assets->crest.palette})
                for (auto value : *palette) field("briefing palette", value, 2);
            legion::Frame surface;
            surface.fill(0x2104);
            legion::BriefingText body(game_text, mission->mission_number);
            auto snapshot = [&] {
                field("briefing cursor", body.cursor);
                field("crest sprite", body.frame);
                for (auto pixel : surface) field("briefing surface", pixel, 2);
            };
            if (!body.advance(surface, *assets, output.briefing))
                throw std::runtime_error("No first briefing frame");
            snapshot();
            while (body.line == 0) body.advance(surface, *assets, output.briefing);
            body.advance(surface, *assets, output.briefing);
            snapshot();
            while (body.line <= output.briefing.size()) body.advance(surface, *assets, output.briefing);
            snapshot();
            while (body.advance(surface, *assets, output.briefing)) {}
            snapshot();
            field("briefing draws", body.draws);
            for (const auto& line : output.briefing)
                for (auto byte : line) field("restored text", static_cast<unsigned char>(byte), 1);
        } else {
            legion::prepare_map(layers, grids, mode);
        }
        if (little(input, 2) != static_cast<unsigned>(number))
            throw std::runtime_error("Map number changed during preparation");
        check_layers();
        compare("0x6d3920", grids.coordinate_types);
        compare("0x70e620", grids.grid_70e620);
        compare("0x668cf0", grids.grid_668cf0);
        compare("0x672d80", grids.grid_672d80);
        compare("0x66da10", grids.grid_66da10);
    };
    int previous = -1;
    for (unsigned run = 0; run < 48; ++run) {
        const auto number = static_cast<int>(little(input, 2));
        if (number <= previous || number > 999) throw std::runtime_error("Invalid map trace order");
        previous = number;
        auto layers = legion::load_map(app, static_cast<std::int16_t>(number));
        check(number, layers, (number & 1) * 2, nullptr, nullptr);
    }
    for (auto side : {legion::Campaign::good, legion::Campaign::bad}) {
        const auto assets = legion::load_briefing_assets(app, side);
        for (std::int16_t mission = 1; mission <= 16; ++mission) {
            auto loaded = legion::load_mission_map(app, side, mission, language);
            const auto difficulty = static_cast<std::uint16_t>(loaded.difficulty);
            const auto map = static_cast<std::uint16_t>(loaded.number);
            if (little(input, 2) != std::uint16_t(loaded.mission_number) ||
                little(input, 2) != difficulty || little(input, 2) != difficulty ||
                little(input, 4) != map || little(input, 2) != map || little(input, 2) != map) {
                std::cerr << "Mission " << mission << " map or difficulty differs\n";
                return 1;
            }
            check(map, loaded.layers, 0, &loaded, &assets);
        }
    }
    if (input.peek() != EOF || input.bad()) throw std::runtime_error("Invalid map trace ending");
    std::cout << "Matched 48 maps and 30 campaign mission map loads and 2 restarts\n";
    return 0;
}
