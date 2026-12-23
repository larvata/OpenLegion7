#include "live_clock.hpp"
#include <algorithm>
#include "temp_slots.hpp"
#include <iostream>
#include <sstream>

namespace {
struct Streams final : legion::SaveFiles {
    struct Output final : std::ostringstream {
        std::string& bytes;
        unsigned& closed;
        Output(std::string& bytes, unsigned& closed) : bytes(bytes), closed(closed) {}
        ~Output() override { bytes = std::move(*this).str(); ++closed; }
    };
    struct Input final : std::istringstream {
        unsigned& closed;
        Input(const std::string& bytes, unsigned& closed) : std::istringstream(bytes), closed(closed) {}
        ~Input() override { ++closed; }
    };
    Reference& trace;
    unsigned variant, opens{}, closed{}, deletions{};
    std::string raw, slot;
    bool temporary_exists{};
    Streams(Reference& trace, unsigned variant) : trace(trace), variant(variant) {}
    void path(std::string_view name, char mode) {
        for (char c : name) trace.check(c, 1, "open");
        trace.check(0, 1, "path terminator");
        trace.check(mode, 1, "mode");
        trace.check('b', 1, "binary mode");
        ++opens;
    }
    std::unique_ptr<std::istream> read(std::string_view name) override {
        path(name, 'r');
        const bool temp = name == "data//save.tmp";
        if (opens == 6 && variant == 6) {
            unsigned pos = 24, index = 1;
            for (auto [address, length] : legion::save_ranges) {
                switch (address) {
                case 0x8574f8: case 0x4afa58: case 0x6df160: case 0x834a80: case 0x6df3b0:
                    raw.at(pos) = char(index);
                    raw.at(pos + 1) = char(index >> 8);
                    break;
                case 0x90a27c: case 0x4af678: {
                    unsigned value = address == 0x90a27c ? 729 : 1;
                    for (int i = 0; i < 4; ++i) raw.at(pos + i) = char(value >> (i * 8));
                    break;
                }
                case 0x7f7e30: std::fill_n(raw.begin() + pos, length, 23); break;
                }
                pos += length;
                ++index;
            }
        }
        if (temp && !temporary_exists) throw std::runtime_error("Read after delete");
        if ((opens == 4 && variant == 3) || (opens == 6 && variant == 4)) return {};
        return std::make_unique<Input>(temp ? raw : slot, closed);
    }
    std::unique_ptr<std::ostream> write(std::string_view name) override {
        path(name, 'w');
        const bool temp = name == "data//save.tmp";
        if (temp) temporary_exists = true;
        return std::make_unique<Output>(temp ? raw : slot, closed);
    }
    void remove(std::string_view name) override {
        if (name != "data//save.tmp" || !temporary_exists || closed != opens)
            throw std::runtime_error("Temporary save cleanup mismatch");
        ++deletions;
        temporary_exists = false;
    }
};

// Exercise real, case-insensitive disk I/O in an exclusively created
// directory. The installation and its save slots remain read-only.
void disk_round_trip(legion::MissionRuntime& game, const std::string& expected) {
    namespace fs = std::filesystem;
    TemporarySlots disk;
    const auto& path = disk.path;
    std::ofstream(path) << "old slot";
    game.save(disk, 7, "Field test");
    std::ifstream input(path, std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    input.close();
    if (bytes != expected) throw std::runtime_error("Disk save mismatch");
    // Use a separate mission instance so the live probe can continue
    // from the unmodified pre-LoadGame state.
    Clock clock;
    legion::CampaignState session;
    auto other = std::make_unique<legion::MissionRuntime>(game.app, legion::Campaign(game.options.side), game.options.number, session, clock);
    other->tables.load_rules(game.app);
    other->prepared.prepare_coordinates();
    if (!other->restore(disk, 7) || other->world.field_6df3b0 != game.world.field_6df3b0 ||
        other->units[0].bytes != game.units[0].bytes || fs::exists(disk.location.root / "DaTa" / "save.tmp"))
        throw std::runtime_error("Disk restore mismatch");
}

void initial_state(legion::SaveGame& save, bool stamp) {
    unsigned j = 0;
    for (auto range : legion::save_ranges) {
        auto data = save.bytes(range);
        if (stamp) {
            auto put = [&](unsigned i) { data[i] = std::uint8_t(31 * j + 17 * i + 45); };
            for (unsigned i = 0; i < std::min(5u, range.size); ++i) put(i);
            put(range.size / 2);
            put(range.size - 1);
        }
        ++j;
    }
    save.set32(0x83a404, 0x23456789);
    save.set32(0x4af678, 0);
    auto rows = [&](unsigned base, unsigned stride, unsigned high, std::array<unsigned, 4> types,
                    std::initializer_list<unsigned> offsets) {
        save.set16(high, stamp ? 2 : 0xffff);
        for (unsigned i = 0; i < types.size(); ++i) {
            const unsigned address = base + i * stride;
            if (base == 0x67fe10) {
                save.set16(address, i != 1);
                save.set16(address + 2, types[i]);
            } else {
                save.set32(address, i != 1);
                save.set32(address + 4, types[i]);
            }
            for (auto off : offsets) save.set32(address + off, 0x1234a000 + 256 * i + off);
        }
    };
    rows(0x67fe10, 0x6d0, 0x6e5b38, {2, 3, 8, 9}, {0xc8, 0xcc});
    rows(0x805df0, 0xe0, 0x83a402, {1, 3, 4, 5}, {0x94});
    rows(0x71b600, 0x410, 0x804310, {4, 11, 29, 13}, {0x98, 0x9c, 0xa0});
}
}

static int compare_save(const char* reference, const char* app, bool orders) {
    Reference trace(reference);
    legion::Record<4> field;
    std::uint16_t side = 0, number = 11;
    std::vector<legion::Record<12>> inputs;
    if (orders) {
        trace.read(field.bytes);
        side = field.u16(0);
        number = field.u16(2);
        if (side > 1 || !number || number > 15) throw std::runtime_error("Invalid save mission");
        trace.check(240, 4, "order count");
        inputs.resize(240);
        for (auto& event : inputs) trace.read(event.bytes);
    }
    trace.read(field.bytes);
    const auto variant = field.u32(0);
    constexpr std::array<std::int16_t, 7> slots{3, 0, 9, -3, 1, 7, 4};
    constexpr std::array titles{"Extended trial label with bytes", "G1", "", "missing", "unavailable", "Field test", "Radar"};
    const auto slot = slots.at(variant);
    const bool live = variant == 5;
    if (orders && !live) throw std::runtime_error("Expected live save");
    Clock clock;
    legion::CampaignState campaign;
    campaign.random.seed(42);
    auto game = std::make_unique<legion::MissionRuntime>(app, legion::Campaign(side), number, campaign, clock);
    auto& s = game->state;
    auto& save = game->saved;
    auto& loop = game->loop;
    std::vector<std::uint32_t> pointers;
    std::optional<TemporarySlots::Location> scratch;
    auto advance = [&](unsigned i) {
        if (orders && i > 1) {
            install_order_input(s, inputs.at(i - 1));
            clock.point = {std::uint32_t(s.input.raw_x), std::uint32_t(s.input.raw_y)};
        }
        if (!game->advance()) throw std::runtime_error("Premature exit on save frame " + std::to_string(i));
    };
    if (live) {
        s.input.raw_x = 320;
        s.input.raw_y = 240;
        game->load({{64, 64, 44000, 3, 0}, 1, 3, 68, 1, 0});
        game->start();
        if (orders) {
            scratch.emplace();
            game->simulation.app = &scratch->root;
        }
        for (unsigned i = 1; i <= 120; ++i) advance(i);
        const auto& memory = game->graphics.memory;
        trace.check(memory.blocks.size(), 2, "graphic slots");
        for (unsigned i = 0; i < memory.blocks.size(); ++i) {
            trace.read(field.bytes);
            pointers.push_back(field.u32(0));
        }
    } else {
        game->world.mode_83e4d0 = 2;
        initial_state(save, variant == 0 || variant == 2);
        save.apply(*game);
    }

    Streams files(trace, variant);
    auto stream = [&](const std::string& value, const char* what) {
        trace.bytes({reinterpret_cast<const std::uint8_t*>(value.data()), value.size()}, what);
    };
    game->save(files, slot, titles.at(variant));
    trace.bytes(save.bytes(0x83a404, 4), "save reset");
    trace.bytes(save.dictionary.bytes, "predictor");
    stream(files.raw, "temporary save");
    trace.check(files.slot.size(), 4, "slot length");
    stream(files.slot, "compressed save");
    if (live) disk_round_trip(*game, files.slot);
    // Compare the indices as well as the guest addresses. A bad load
    // can retain the address verbatim until the next building callback.
    std::vector<std::uint32_t> animation;
    if (live) for (const auto& building : game->buildings)
        for (auto offset : {0x3cu, 0x40u}) animation.push_back(building.u32(offset));

    for (auto r : legion::save_ranges) std::ranges::fill(save.bytes(r), 0xa5);
    save.apply(*game);
    save.set32(0x83a404, 0x76543210);
    if (!live) {
        campaign.random.seed(0x87654321);
        game->cursors.effects.restore_state(0x65432109);
        loop.calls_index = 63;
    }
    s.field_83a3f2 = -10;
    game->world.flag_6df3d4 = -8;
    s.field_71b300 = -7;
    s.field_852b14 = -6;
    s.field_716770.fill(456);
    s.field_71b5e0.fill(123);
    if (variant == 1) files.slot.at(0) = '#';
    if (variant == 2) files.slot.at(0x15) = '#';
    if (game->restore(files, slot) != (variant < 2 || variant >= 5))
        throw std::runtime_error("LoadGame result mismatch");
    if (variant != 3) {
        trace.bytes(save.dictionary.bytes, "decoder predictor");
        stream(files.raw, "decoded save");
    }
    auto spans = [&](const std::string& tag) {
        save.capture(*game);
        unsigned i = 0;
        for (auto range : legion::save_ranges)
            trace.bytes(save.bytes(range), tag + " range " + std::to_string(i++));
    };
    spans("restored");
    if (live) {
        unsigned n = 0;
        for (const auto& building : game->buildings) {
            for (auto offset : {0x3cu, 0x40u}) {
                const auto expected = animation.at(n++);
                if (building.u32(offset) != expected)
                    throw std::runtime_error("Restored animation index mismatch at building " +
                                             std::to_string((n - 1) / 2) + " offset " + std::to_string(offset));
            }
        }
    }
    trace.bytes(save.bytes(0x83a404, 4), "load reset");
    trace.check(campaign.random.state(), 4, "CRT");
    trace.check(game->cursors.effects.state(), 4, "effects cursor");
    trace.check(loop.calls_index, 2, "trace cursor");
    for (auto word : {std::uint16_t(game->world.flag_6df3d4), s.field_7733b0, s.field_83a3f2,
                      s.field_83a400, s.field_71b300, s.field_852b14})
        trace.check(word, 2, "post-load words");
    for (auto v : s.field_716770) trace.check(v, 2, "panel reset");
    for (auto v : s.field_71b5e0) trace.check(v, 2, "selection reset");
    trace.bytes(s.grid_6e0e80, "radar");
    trace.bytes(s.grid_85a760, "visible radar");
    for (unsigned i : {63, 0}) trace.bytes(std::span(loop.calls[i]).first(16), "calls");
    for (auto n : {files.opens, files.closed, files.deletions}) trace.check(n, 4, "file operations");
    const unsigned after = orders ? 120 : 4;
    if (live) for (unsigned i = 121; i <= 120 + after; ++i) {
        advance(i);
        const auto tag = "frame " + std::to_string(i);
        spans(tag);
        trace.check(campaign.random.state(), 4, "CRT");
        trace.check(game->cursors.effects.state(), 4, "effects");
        trace.check(game->simulation.checksum.crc, 4, "CRC");
        trace.check(game->simulation.checksum.count, 4, "CRC length");
        auto& q = game->queues[loop.current];
        trace.check(q.count, 4, "commands");
        for (unsigned j = 0; j < q.count; ++j) {
            auto command = q.commands[j];
            const auto id = command.u32(0);
            if (id && id < pointers.size()) command.set32(0, pointers.at(id));
            trace.bytes(command.bytes, tag + " queue " + std::to_string(j));
        }
        check_pixels(trace, game->primary, tag);
    }
    trace.finish();
    std::cout << "Matched slot " << slot << " (" << files.slot.size() << " bytes)"
              << (live ? " and " + std::to_string(after) + " post-load iterations" : "") << '\n';
    return 0;
}

int verify_save(const char* reference, const char* app) {
    return compare_save(reference, app, false);
}

int verify_save_orders(const char* reference, const char* app) {
    return compare_save(reference, app, true);
}
