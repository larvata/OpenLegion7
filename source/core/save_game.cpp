#include "save_game.hpp"
#include "mission_runtime.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace legion {
namespace {
constexpr std::string_view temporary = "data//save.tmp";
static_assert([] {
    std::size_t size = 24;
    for (auto field : save_ranges) size += field.size;
    return size == SaveGame::raw_size;
}());

void write_bytes(std::ostream& out, std::span<const std::uint8_t> data) {
    if (!out.write(reinterpret_cast<const char*>(data.data()), data.size()))
        throw std::runtime_error("Cannot write SaveGame stream at 0x49d090");
}

bool read_bytes(std::istream& in, std::span<std::uint8_t> data) {
    return bool(in.read(reinterpret_cast<char*>(data.data()), data.size()));
}

struct Predictor {
    Record<32768>& dictionary;
    unsigned a{}, b{};
    explicit Predictor(Record<32768>& record) : dictionary(record) { dictionary.bytes.fill(0x20); }
    std::uint8_t& guess() { return dictionary.bytes[(a << 7) ^ b]; }
    void push(std::uint8_t x) {
        a = b;
        b = x;
    }
};
}

SlotDirectory::SlotDirectory(const std::filesystem::path& app) : data(find_file(app, "data")) {}

std::filesystem::path SlotDirectory::resolve(std::string_view path) const {
    const auto name = path.substr(path.find_last_of("/\\") + 1);
    if (name.empty() || name == "." || name == "..") throw std::runtime_error("Invalid save file");
    return lookup_file(data, name).value_or(data / name);
}

std::unique_ptr<std::istream> SlotDirectory::read(std::string_view path) {
    auto stream = std::make_unique<std::ifstream>(resolve(path), std::ios::binary);
    if (!*stream) return {};
    return stream;
}

std::unique_ptr<std::ostream> SlotDirectory::write(std::string_view path) {
    auto stream = std::make_unique<std::ofstream>(resolve(path), std::ios::binary);
    if (!*stream) return {};
    return stream;
}

void SlotDirectory::remove(std::string_view path) { std::filesystem::remove(resolve(path)); }

std::string SaveGame::filename(std::int16_t slot) {
    return "data//SAVE" + std::to_string(slot) + ".SAV";
}

SaveGame::SaveGame(const std::filesystem::path& app) : globals(end - first) {
    // The initialized .data portion ends at 0x4da800. Never persist the
    // executable image. Only the enumerated state spans enter a slot.
    std::ifstream exe(find_file(app, "legion.exe"), std::ios::binary);
    exe.seekg(first - 0x402400);
    if (!read_bytes(exe, bytes(first, 0x4da800 - first)))
        throw std::runtime_error("Cannot initialize save globals");
}

std::span<std::uint8_t> SaveGame::bytes(std::uint32_t address, std::size_t length) {
    if (address < first || address > end || length > end - address)
        throw std::runtime_error("Save field outside mapped globals");
    return std::span(globals).subspan(address - first, length);
}

std::uint16_t SaveGame::word(std::uint32_t address) {
    auto p = bytes(address, 2);
    return p[0] | p[1] << 8;
}

void SaveGame::set16(std::uint32_t address, std::uint16_t value) {
    auto p = bytes(address, 2);
    p[0] = std::uint8_t(value);
    p[1] = std::uint8_t(value >> 8);
}

void SaveGame::set32(std::uint32_t address, std::uint32_t value) {
    set16(address, std::uint16_t(value));
    set16(address + 2, std::uint16_t(value >> 16));
}

// 0x4748e0. Low bit first, one if the byte was predicted, otherwise
// the literal follows the group's flag. There is no end marker.
void SaveGame::compress(std::istream& in, std::ostream& out) {
    Predictor history(dictionary);
    for (;;) {
        std::array<std::uint8_t, 9> group{};
        unsigned count = 1;
        for (unsigned bit = 0; bit < 8; ++bit) {
            const int value = in.get();
            if (value == std::char_traits<char>::eof()) {
                if (bit) write_bytes(out, std::span(group).first(count));
                return;
            }
            auto& predicted = history.guess();
            if (predicted == value) group[0] |= 1u << bit;
            else group[count++] = predicted = std::uint8_t(value);
            history.push(std::uint8_t(value));
        }
        write_bytes(out, std::span(group).first(count));
    }
}

// 0x474a10. EOF can occur on a flag or any literal, including the first
// unused bit of the last flag. Bound expansion before accepting a slot.
void SaveGame::expand(std::istream& in, std::ostream& out) {
    Predictor history(dictionary);
    std::size_t count = 0;
    for (;;) {
        const int flags = in.get();
        if (flags == std::char_traits<char>::eof()) return;
        for (unsigned bit = 0; bit < 8; ++bit) {
            auto& predicted = history.guess();
            if (!(flags & (1u << bit))) {
                const int value = in.get();
                if (value == std::char_traits<char>::eof()) return;
                predicted = std::uint8_t(value);
            }
            if (++count > raw_size) throw std::runtime_error("Oversized SaveGame data at 0x474a10");
            if (!out.put(char(predicted))) throw std::runtime_error("Write failed at 0x474a10");
            history.push(predicted);
        }
    }
}

void SaveGame::store(SaveFiles& files, std::int16_t slot, std::string_view title) {
    const auto path = filename(slot);
    auto raw = files.write(temporary);
    if (!raw) throw std::runtime_error("SaveGame: cannot open temporary output at 0x43224e");
    Record<20> label;
    title = title.substr(0, title.find('\0'));
    std::copy_n(title.begin(), std::min<std::size_t>(19, title.size()), label.bytes.begin());
    raw->write("SAVE", 4);
    write_bytes(*raw, label.bytes);
    set32(0x83a404, 0);
    for (auto field : save_ranges) write_bytes(*raw, bytes(field));
    raw.reset();
    auto output = files.write(path);
    if (!output) throw std::runtime_error("SaveGame: cannot open slot at 0x4339c6");
    auto source = files.read(temporary);
    if (!source) throw std::runtime_error("SaveGame: cannot reopen temporary file at 0x433a15");
    write_bytes(*output, label.bytes);
    compress(*source, *output);
    output.reset();
    source.reset();
    files.remove(temporary);
}

void SaveGame::repair_callbacks(const GameTables& tables) {
    auto repair = [&](unsigned base, unsigned stride, unsigned high, const auto& table,
                      unsigned source, unsigned dest, unsigned size, bool unit) {
        const int last = std::int16_t(word(high));
        const int limit = unit ? 180 : base == 0x805df0 ? 800 : 220;
        if (last >= limit) throw std::runtime_error("Invalid saved record index at 0x433e7f");
        for (int i = 0; i <= last; ++i) {
            const auto addr = base + i * stride;
            if (!word(addr) && (unit || !word(addr + 2))) continue;
            const unsigned type = word(addr + (unit ? 2 : 4));
            if (type >= table.size() || (!unit && word(addr + 6)))
                throw std::runtime_error("Invalid saved callback type at 0x433e7f");
            std::copy_n(table[type].bytes.begin() + source, size, bytes(addr + dest, size).begin());
        }
    };
    repair(0x67fe10, 0x6d0, 0x6e5b38, tables.units, 0x3c, 0xc8, 8, true);
    repair(0x805df0, 0xe0, 0x83a402, tables.buildings, 0x28, 0x94, 4, false);
    repair(0x71b600, 0x410, 0x804310, tables.effects, 0x10, 0x98, 12, false);
}

bool SaveGame::restore(SaveFiles& files, std::int16_t slot, MissionRuntime& game) {
    constexpr char name[] = "LoadGame().";
    game.loop.enter({reinterpret_cast<const std::uint8_t*>(name), sizeof name});
    struct Leave {
        MissionLoop& loop;
        ~Leave() { loop.leave(); }
    } leave{game.loop};
    auto input = files.read(filename(slot));
    if (!input) return false;
    auto output = files.write(temporary);
    if (!output) throw std::runtime_error("Unavailable temporary writer at 0x433b1f");
    Record<20> label;
    if (!read_bytes(*input, label.bytes)) return false;
    expand(*input, *output);
    input.reset();
    output.reset();
    auto raw = files.read(temporary);
    if (!raw) return false;
    Record<4> signature;
    if (!read_bytes(*raw, signature.bytes) ||
        signature.bytes != std::array<std::uint8_t, 4>{'S', 'A', 'V', 'E'}) return false;
    if (!read_bytes(*raw, label.bytes)) return false;
    set32(0x83a404, 0);
    unsigned index = 0;
    for (auto field : save_ranges) {
        if (!read_bytes(*raw, bytes(field))) throw std::runtime_error("Truncated save at 0x433c05");
        if (++index == 32) repair_callbacks(game.tables);
    }
    raw.reset();
    files.remove(temporary);
    apply(game);
    auto& s = game.state;
    game.world.flag_6df3d4 = 1;
    s.field_7733b0 = 3;
    s.field_83a3f2 = 1;
    s.field_83a400 = 3;
    s.field_71b300 = 10;
    s.field_852b14 = 1;
    std::fill_n(s.field_71b5e0.begin(), 4, 0xffff);
    s.field_716770.fill(0);
    redraw_radar(s, game.world, game.loop, game.graphics.palette);
    return true;
}
}
