#include "game_text.hpp"
#include "mission.hpp"
#include "objects.hpp"
#include "fixed.hpp"
#include "files.hpp"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
// Static .data at VA 0x4adbe8 in the target build, through the sixth
// 6x6 pattern. Keep the installed values, including irregular tile IDs.
std::array<legion::TilePattern, 6> read_patterns(const std::filesystem::path& app) {
    std::ifstream input(legion::find_file(app, "legion.exe"), std::ios::binary);
    std::array<unsigned char, 32 + 6 * 72> data{};
    input.seekg(0xab7e8);
    if (!input.read(reinterpret_cast<char*>(data.data()), data.size()))
        throw std::runtime_error("Cannot read legion.exe tile patterns at 0x4adbe8");
    auto word = [&](unsigned offset) {
        return static_cast<std::int16_t>(data[offset] | (data[offset + 1] << 8));
    };
    std::array<legion::TilePattern, 6> patterns{};
    for (unsigned i = 0; i < patterns.size(); ++i) {
        auto& pattern = patterns[i];
        pattern.width = word(2 * i);
        pattern.height = word(16 + 2 * i);
        if (pattern.width < 1 || pattern.width > 6 || pattern.height < 1 || pattern.height > 6)
            throw std::runtime_error("Unexpected legion.exe tile pattern dimensions");
        for (unsigned j = 0; j < pattern.tiles.size(); ++j)
            pattern.tiles[j] = word(32 + 72 * i + 2 * j);
    }
    return patterns;
}

// Restricted to decimal entries in the installed campaign sections.
// Reject other syntax until GetPrivateProfileIntA behavior is established.
std::int32_t decimal(std::string_view text) {
    std::int32_t value{};
    const auto end = text.data() + text.size();
    const auto [ptr, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc{} || (ptr != end && *ptr != ' ' && *ptr != '\r' && *ptr != ';'))
        throw std::runtime_error("Unsupported integer in installed mission profile");
    return value;
}

struct Profile {
    std::int32_t map = 999, difficulty = 9, terrain = 0;
    std::array<std::uint32_t, 3> ruin{};
    legion::Briefing briefing{};
};

Profile read_profile(const std::filesystem::path& app, legion::Campaign campaign,
                     std::int16_t mission, std::uint32_t language) {
    using namespace legion;
    const auto path = find_file(find_file(app, "data"), mission_filename(language));
    std::ifstream input(path, std::ios::binary);
    Profile profile;
    auto& [map, difficulty, terrain, ruin, briefing] = profile;
    const auto section = std::string(campaign == Campaign::good ? "[GMission " : "[BMission ")
                         + std::to_string(mission) + "]";
    std::string line;
    bool active = false;
    while (std::getline(input, line)) {
        if (line.starts_with('[')) {
            if (active) break;
            active = line.starts_with(section);
        } else if (!active) {
            continue;
        } else if (line.starts_with("Brief") && line.size() >= 7 && line[6] == '=' &&
                   line[5] >= '1' && line[5] <= '8') {
            auto text = std::string_view(line).substr(7);
            while (!text.empty() && (text.back() == '\r' || text.back() == ' ' || text.back() == '\t'))
                text.remove_suffix(1);
            auto& dest = briefing[line[5] - '1'];
            text.substr(0, 58).copy(dest.data(), 58);
        } else if (line.starts_with("Map=")) {
            map = decimal(std::string_view(line).substr(4));
        } else if (line.starts_with("Difficulty=")) {
            difficulty = decimal(std::string_view(line).substr(11));
        } else if (line.starts_with("Terrain=")) {
            terrain = decimal(std::string_view(line).substr(8));
        } else if (line.starts_with("RuinType=")) {
            ruin[0] = static_cast<std::uint32_t>(decimal(std::string_view(line).substr(9)));
        } else if (line.starts_with("RuinX=")) {
            ruin[1] = static_cast<std::uint32_t>(decimal(std::string_view(line).substr(6)));
        } else if (line.starts_with("RuinY=")) {
            ruin[2] = static_cast<std::uint32_t>(decimal(std::string_view(line).substr(6)));
        }
    }
    return profile;
}
}

// 0x41d3f8 always selects Missions.ini, including in JIVE mode.
std::int16_t legion::campaign_map(const std::filesystem::path& app, Campaign campaign, std::int16_t mission) {
    return std::int16_t(read_profile(app, campaign, mission, 0).map);
}

legion::MissionMap legion::load_mission_map(const std::filesystem::path& app,
                                            Campaign campaign, std::int16_t mission, std::uint32_t language) {
    auto profile = read_profile(app, campaign, mission, language);
    if (std::int16_t(profile.map) == 999) {
        // The branch at 0x402c07 changes both EDI and the global number.
        mission = 1;
        profile = read_profile(app, campaign, mission, language);
        if (std::int16_t(profile.map) == 999) throw std::runtime_error("No first mission at 0x402c07");
    }
    const auto number = std::int16_t(profile.map);
    return {mission, number, std::int16_t(profile.difficulty), load_map(app, number),
            std::int16_t(profile.terrain), profile.ruin, profile.briefing, read_patterns(app)};
}

namespace {
using legion::fixed_divide;

// 0x46e1f0. The only caller passes (128, 128, 1). The third argument
// is overwritten at entry. Both tables have a row stride of 512 bytes.
void coordinate_tables(legion::PreparedMission& output, int width, int height) {
    auto build = [](auto& table, int rows, int columns, int dx, int dy) {
        int x = 0;
        for (int i = 0; i < rows; ++i, x += dx) {
            int y = 0;
            for (int j = 0; j < columns; ++j, y += dy)
                table[i * 128 + j] = (static_cast<std::uint32_t>(x >> 16) << 16)
                                     | static_cast<std::uint32_t>(y >> 16);
        }
    };
    build(output.forward, 128, 128, fixed_divide(width << 16, 0x800000),
          fixed_divide(height << 16, 0x800000));
    build(output.inverse, width, height, fixed_divide(0x800000, width << 16),
          fixed_divide(0x800000, height << 16));
}
}

void legion::PreparedMission::prepare_coordinates() {
    coordinate_tables(*this, 128, 128);
}

namespace {
void scan_objects(legion::MissionMap& mission, legion::MapObjects& objects) {
    // Only these three arrays are reset at 0x4030cf.
    objects.x.fill(-1);
    objects.indoor_x.fill(-1);
    objects.indoor_frame.fill(0);
    objects.count = 0;
    objects.indoor_count = 0;
    auto& layers = mission.layers;
    for (int x = 0; x < 128; ++x) {
        for (int y = 0; y < 128; ++y) {
            const int offset = (x * 128 + y) * 2;
            const int tile = layers.t[offset] | (layers.t[offset + 1] << 8);
            if (mission.terrain == 3 && tile == 0xa2) {
                if (objects.indoor_count >= objects.indoor_x.size())
                    throw std::runtime_error("Indoor table exceeded at 0x403170");
                layers.ovl[offset] = 0xff;
                layers.ovl[offset + 1] = 0;
                objects.indoor_x[objects.indoor_count] = x;
                objects.indoor_y[objects.indoor_count++] = y;
            }
            if (tile < 0x9b5 || tile > 0xa6d) continue;
            const legion::TilePattern* match = nullptr;
            int origin_x = 0, origin_y = 0;
            for (const auto& pattern : mission.patterns) {
                for (int dx = 0; dx < pattern.width; ++dx) {
                    for (int dy = 0; dy < pattern.height; ++dy) {
                        if (pattern.tiles[dy * 6 + dx] - tile != 0x14a) continue;
                        match = &pattern;
                        origin_x = x - dx;
                        origin_y = y - dy;
                        break;
                    }
                    // 0x403230 stops the dx loop, but each later pattern
                    // still checks its first column before testing match.
                    if (match) break;
                }
            }
            if (!match || objects.count >= 100) continue;
            unsigned i = 0;
            while (i < objects.count && (objects.x[i] != origin_x || objects.y[i] != origin_y))
                ++i;
            if (i != objects.count) continue;
            objects.x[i] = static_cast<std::int16_t>(origin_x);
            objects.y[i] = static_cast<std::int16_t>(origin_y);
            objects.tile[i] = static_cast<std::int16_t>(match->tiles[0] - 0x14a);
            objects.width[i] = match->width;
            objects.height[i] = match->height;
            ++objects.count;
        }
    }
}
}

void legion::prepare_mission(MissionMap& mission, CampaignState& state, PreparedMission& output) {
    prepare_map(mission.layers, output.grids, 0);
    // 0x402e2d..0x402f0a, local campaign with no missing-section restart.
    output.terrain = mission.terrain;
    state.cycle = ((state.cycle + (state.random.draw() & 1u) + 1u) & 7u) + 1u;
    output.variant = state.cycle == 3 || state.cycle == 8 ? 2 : 0;
    if (output.terrain == 1) output.variant = 1;
    if (mission.mission_number == 1) output.variant = 0; // 0x402e93
    if (output.terrain == 0) output.variant = 5;
    if (output.terrain == 3) output.variant = 0;
    output.prepare_coordinates();
    output.ruin = mission.ruin;
    for (auto& line : output.briefing) line.fill(0);
    for (unsigned i = 0; i < mission.briefing.size(); ++i) {
        const auto& line = mission.briefing[i];
        std::copy(line.begin(), std::find(line.begin(), line.end(), 0), output.briefing[i].begin());
    }
    scan_objects(mission, output.objects);
}

namespace {
std::vector<std::string> profile_lines(const std::filesystem::path& app, const std::string& section,
                                       std::uint32_t language) {
    using legion::find_file;
    std::ifstream input(find_file(find_file(app, "data"), legion::mission_filename(language)), std::ios::binary);
    if (!input) throw std::runtime_error("Cannot read mission profile at 0x403433");
    std::vector<std::string> lines;
    const auto header = "[" + section + "]";
    bool active = false;
    for (std::string line; std::getline(input, line);) {
        if (line.starts_with('[')) {
            if (active) break;
            active = line.starts_with(header);
        } else if (active) {
            lines.push_back(line);
        }
    }
    return lines;
}
}

// 0x403350..0x403d6e. Installed mission sections, selected at 0x403433.
void legion::ObjectWorld::setup_profile(const std::filesystem::path& app, MissionStart& s,
                                        TableCursor& main, const SetupOptions& options,
                                        const SetupView& view) {
    auto& p = s.profile;
    s.reset.field_71667c = 0;
    p.roll_28 = main.mask(3) + 3;
    p.roll_e4 = main.mask(3) + 1;
    mode_83e4d0 = static_cast<std::int32_t>(options.variant);
    const auto players = static_cast<std::int16_t>(s.field_803c40);
    const bool use_m = players > 1 || options.mode == 1;
    const auto section = std::string(use_m ? "MMission " : options.side ? "BMission " : "GMission ")
                         + std::to_string(options.number);
    std::copy_n(section.c_str(), section.size() + 1, p.section.begin());

    const auto lines = profile_lines(app, section, options.language);
    auto integer = [&](std::string key, std::uint32_t fallback = 0) {
        key += '=';
        for (const auto& line : lines)
            if (line.starts_with(key))
                return static_cast<std::uint32_t>(decimal(std::string_view(line).substr(key.size())));
        return fallback;
    };
    p.map_6cdf10 = integer("Map");
    p.map_50747c = p.map_6cdf10;
    p.difficulty_8046ec = integer("Difficulty", 9);
    p.difficulty_507484 = p.difficulty_8046ec;
    for (unsigned i = 0; i < 80; ++i) {
        p.vehicles[i] = 0;
        p.buildings[i] = 0;
    }
    auto availability = [&](std::string_view key, auto& dest) {
        for (const auto& line : lines) {
            if (!line.starts_with(key)) continue;
            auto value = std::string_view(line).substr(key.size());
            value = value.substr(0, value.find('\r'));
            if (value.size() > dest.size()) throw std::runtime_error("Oversized availability list");
            for (unsigned i = 0; i < value.size(); ++i)
                if (value[i] != '0') dest[i] = 1;
            break;
        }
    };
    availability("BAvail=", p.buildings);
    availability("VAvail=", p.vehicles);
    p.tech_level = integer("TechLevel", 999);
    if (use_m) {
        constexpr unsigned levels[] = {9, 6, 4};
        if (options.tech < 3) p.tech_level = levels[options.tech];
    }
    if (options.variant == 2) p.tech_level = 0;
    if (p.tech_level != 999) {
        if (p.tech_level >= 10) throw std::runtime_error("Unsupported tech column at 0x40361d");
        for (unsigned i = 0; i < 23; ++i)
            p.buildings[i] = tables.building_tech.bytes[10 * i + p.tech_level];
        for (unsigned i = 0; i < 44; ++i)
            p.vehicles[i] = tables.vehicle_tech.bytes[10 * i + p.tech_level];
    }
    p.how_to_win = integer("HowToWin", 3);
    auto numbered = [&](const char* key, auto& values) {
        for (unsigned i = 0; i < values.size(); ++i)
            values[i] = integer(key + std::to_string(i + 1));
    };
    numbered("HowToWinData", p.win_data);
    numbered("TriggerType", p.trigger_type);
    numbered("TriggerVal", p.trigger_val);
    numbered("TriggerEffect", p.trigger_effect);
    numbered("TriggerData", p.trigger_data);
    numbered("TriggerTime", p.trigger_time);

    s.field_6ccad8 = integer("StartCash", 25000);
    if (use_m) {
        constexpr unsigned amounts[] = {15000, 30000, 50000, 75000};
        if (options.cash < 4) s.field_6ccad8 = amounts[options.cash];
    }
    if (!p.tech_level) s.field_6ccad8 = 0;
    auto& rows = s.team_rows;
    rows.field_834a00.fill(s.field_6ccad8);
    auto extra = integer("AIXtraCash");
    if (players > 1) extra = 0;
    for (int i = players + 1; i < 8; ++i) rows.field_834a00.at(i) += extra;
    const auto count = integer("AICheatCount");
    for (int i = players + 1; i < 8; ++i) {
        rows.field_7533e0.at(i) = 60 * count;
        if (players > 1) rows.field_7533e0[i] = 0;
    }

    const bool campaign = players == 1 && options.mode == 0;
    if (campaign) {
        const auto choice = std::to_string((random.draw() & 3) + 1);
        p.start_x = integer("StartX" + choice, 32);
        p.start_y = integer("StartY" + choice, 32);
        for (int i = 1; i <= 4; ++i) {
            p.x[i] = integer("StartX" + std::to_string(i), 32);
            p.y[i] = integer("StartY" + std::to_string(i), 32);
        }
    } else {
        auto& x = p.shuffled_x;
        auto& y = p.shuffled_y;
        x[0] = view.scratch_x;
        y[0] = view.scratch_y;
        for (int i = 1; i <= 6; ++i) {
            x[i] = integer("MStartX" + std::to_string(i), 32);
            y[i] = integer("MStartY" + std::to_string(i), 32);
        }
        // 0x403bcc includes self-swaps. Only the saved pair passes through signed words.
        for (int i = 1; i <= 6; ++i) {
            for (int j = 1; j <= 6; ++j) {
                if (main.mask(1)) continue;
                const auto old_x = static_cast<std::int16_t>(x[i]);
                const auto old_y = static_cast<std::int16_t>(y[i]);
                x[i] = x[j];
                y[i] = y[j];
                x[j] = old_x;
                y[j] = old_y;
            }
        }
        p.start_x = x.at(s.field_668ccc);
        p.start_y = y.at(s.field_668ccc);
        // 0x403c5b copies slots 0..5 even though the shuffle covers 1..6.
        for (int i = 0; i < 6; ++i) {
            p.x[i] = x[i];
            p.y[i] = y[i];
        }
    }
    auto origin = [](std::uint16_t start, int offset, std::int16_t extent) {
        int value = static_cast<std::int16_t>(start - offset);
        if (value < 0) value = 0;
        if (value >= 128 - extent) value = 127 - extent;
        return static_cast<std::uint16_t>(value);
    };
    s.field_7168ce = origin(p.start_x, 10, view.width);
    s.field_71693e = origin(p.start_y, 7, view.height);
    s.field_859528 = s.field_7168ce;
    s.field_85952a = s.field_71693e;
    if (campaign) s.field_834f88 = players + integer("NumAIs", 1);
    if (static_cast<std::int16_t>(s.field_834f88) > 6) s.field_834f88 = 6;
}

// 0x403d6f..0x4040f7. The two placement loops differ in spacing and cell checks.
void legion::ObjectWorld::place_vehicles(const std::filesystem::path& app, MissionStart& s,
                                         const SetupOptions& options, const GameText& text) {
    const bool campaign = s.field_803c40 == 1 && options.mode == 0;
    if (!campaign && s.field_803c40 <= 1 && options.mode != 1) return;
    if (!campaign && options.variant != 2) {
        for (int team = s.field_803c40 + 1; team <= static_cast<std::int16_t>(s.field_834f88); ++team) {
            s.field_4adb30 = 1;
            s.team_rows.field_834a00.at(team) = 200000;
            create_building(s, 0, team, std::int16_t(s.profile.shuffled_x.at(team) - 2),
                            std::int16_t(s.profile.shuffled_y.at(team) - 1));
            s.field_4adb30 = 0;
        }
    }
    std::string counts = "0100000000000000";
    for (const auto& line : profile_lines(app, s.profile.section.data(), options.language)) {
        if (!line.starts_with("PVStart=")) continue;
        counts = line.substr(8);
        const auto end = counts.find_first_of("\r\t ");
        if (end != std::string::npos) counts.resize(end);
        break;
    }
    if (!campaign && options.variant == 2)
        counts.assign(tables.variant_vehicles.bytes.begin(), tables.variant_vehicles.bytes.begin() + 43);
    auto place = [&](int team, int start_x, int start_y, bool translate) {
        s.profile.placement_x = start_x;
        s.profile.placement_y = start_y;
        const int first_x = start_x * 32 - 176;
        int x = first_x, y = start_y * 32 - (campaign ? 80 : 48);
        int column = 0;
        auto advance = [&] {
            x += 64;
            if (++column == 6) {
                column = 0;
                x = first_x;
                y += 64;
            }
        };
        for (unsigned i = 0; i < counts.size(); ++i) {
            for (int n = 0; n < static_cast<unsigned char>(counts[i]) - '0'; ++n) {
                s.field_6ccad8 = 200000;
                s.team_rows.field_834a00.at(team) = 200000;
                while (campaign) {
                    const auto cell = 128 * (x >> 5) + (y >> 5);
                    if (layers.l.at(cell) == 1 && !mission.grids.coordinate_types.at(cell)) break;
                    advance();
                }
                const auto type = translate ? tables.vehicle_translation.u16(4 * i) : i;
                const auto px = x, py = y;
                advance();
                create_unit(s, type, team, px, py, 0, options.mode, text);
            }
        }
    };
    if (campaign) {
        place(s.field_668ccc, static_cast<std::int16_t>(s.profile.start_x),
              static_cast<std::int16_t>(s.profile.start_y), options.side == 1);
    } else {
        for (int team = 1; team <= static_cast<std::int16_t>(s.field_803c40); ++team)
            place(team, static_cast<std::int16_t>(s.profile.shuffled_x.at(team)),
                  static_cast<std::int16_t>(s.profile.shuffled_y.at(team)),
                  s.team_rows.field_6df140.at(team) == 1);
    }
}

// 0x404912 through the RET at 0x404d3a.
void legion::ObjectWorld::finish_setup(const std::filesystem::path& app, MissionStart& s,
                                       const SetupOptions& options, const GameText& text,
                                       unsigned building_calls) {
    auto& p = s.profile;
    auto& r = s.team_rows;
    const int players = std::int16_t(s.field_803c40);
    const bool multiplayer = players > 1 || options.mode == 1;
    const auto lines = profile_lines(app, p.section.data(), options.language);
    auto setting = [&](std::string_view key, std::string fallback) {
        for (const auto& line : lines) {
            if (!line.starts_with(key)) continue;
            const auto end = line.find_first_of(" \t\r;", key.size());
            return line.substr(key.size(), end - key.size());
        }
        return fallback;
    };
    if (players <= 1 || options.variant == 2) {
        auto counts = setting("PAStart=", std::string(23, '0'));
        if (options.variant == 2)
            counts.assign(tables.variant_vehicles.bytes.begin(), tables.variant_vehicles.bytes.begin() + 43);
        for (int n = 1; n <= std::int16_t(s.field_834f88) - players; ++n) {
            unsigned x = (p.placement_x + 4 * (p.roll_28 + n) + 15) & 63;
            unsigned y = (p.placement_y + 7 * (p.roll_e4 + n) + 13) & 63;
            for (unsigned type = 0; type < counts.size(); ++type) {
                const int count = static_cast<unsigned char>(counts[type]) - '0';
                for (int i = 0; i < count; ++i) {
                    x = (x + p.roll_28 + i) & 63;
                    y = (y + p.roll_28 + n) & 63;
                    for (;;) {
                        if (options.observe_placement)
                            options.observe_placement({x, y, unsigned(n), unsigned(i), type});
                        const auto cell = (x + 15) * 128 + y + 14;
                        const auto& land = layers.l;
                        if (land[cell] == 1 && !mission.grids.coordinate_types[cell] &&
                            land[cell + 128] == 1 && land[cell + 1] == 1 &&
                            land[cell - 128] == 1 && land[cell - 1] == 1) break;
                        x = (x + 2) & 63;
                        y = (y + 1) & 63;
                    }
                    r.field_834a00.at(players + n) = 200000;
                    create_unit(s, type, players + n, x * 32 + 496, y * 32 + 464, 0,
                                options.mode, text);
                }
            }
        }
    }

    auto cash = std::uint32_t(decimal(setting("StartCash=", "25000")));
    if (multiplayer) {
        constexpr unsigned amounts[] = {15000, 30000, 50000, 75000};
        if (options.cash < 4) cash = amounts[options.cash];
        building_calls = 0;
    }
    s.field_6ccad8 = options.variant == 2 ? 0 : cash;
    r.field_834a00.fill(s.field_6ccad8);
    const auto extra = multiplayer ? 0 : decimal(setting("AIXtraCash=", "0"));
    for (int team = players + 1; team < 8; ++team) {
        auto& balance = r.field_834a00.at(team);
        balance += extra;
        balance -= 2000 * building_calls;
        if (std::int32_t(balance) < 9000) balance = 9000;
    }
    if (multiplayer) {
        constexpr unsigned levels[] = {10, 6, 3};
        const auto setting = options.difficulty;
        int amount = 0;
        if (setting < 3) {
            p.difficulty_8046ec = p.difficulty_507484 = levels[setting];
            amount = std::int32_t(r.field_834a00[7]) / (1 << setting);
        }
        for (int team = players + 1; team < 8; ++team) {
            r.field_834a00.at(team) = std::max(8000, amount);
            r.field_835260.at(team) = 2 - setting;
        }
    }
    mode_83e4d0 = std::int32_t(options.variant);
    p.field_8046e8 = 0;
    p.field_8046f0 = 5000;
    p.field_85e76c = 15000;
}

void legion::ObjectWorld::place_starting_objects(const std::filesystem::path& app, MissionStart& s,
                                                 const SetupOptions& options, const GameText& text) {
    place_vehicles(app, s, options, text);
    const auto calls = place_campaign_ai(app, s, options, text);
    finish_setup(app, s, options, text, calls);
}
