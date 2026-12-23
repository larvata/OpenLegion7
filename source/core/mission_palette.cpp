#include "mission_palette.hpp"
#include "files.hpp"
#include "sprite.hpp"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace legion {
std::size_t GraphicMemory::allocate(std::uint32_t size, bool use_arena) {
    if (blocks.size() >= 5000) throw std::runtime_error("Allocation table full at 0x408034");
    const auto end = used + size;
    // 0x407fe6 takes the fallback even on an exact fit.
    const bool pooled = use_arena && static_cast<std::int32_t>(arena.size()) > static_cast<std::int32_t>(end);
    Block block{size, pooled, pooled ? used : independent_used, {}};
    if (pooled) {
        if (end < used) throw std::runtime_error("Arena overflow at 0x407fe3");
        used = end;
    } else {
        // The fixed GlobalAlloc adapter in the PE comparison reserves
        // each span until the final independent allocation is released.
        if (size > 0xffffffffu - guest_base - independent_used)
            throw std::runtime_error("Graphic address space exhausted at 0x407fb4");
        block.separate.resize(size);
        independent_used += size;
    }
    total += size;
    blocks.push_back(std::move(block));
    return blocks.size() - 1;
}

void GraphicMemory::release(std::size_t index) {
    auto& block = blocks.at(index);
    if (block.in_arena) return;
    // 0x4080c2 and 0x4080e7 both subtract the same size. Only a
    // trailing entry shortens the table, even after several frees.
    total -= block.size;
    std::vector<std::uint8_t>().swap(block.separate);
    total -= block.size;
    if (index + 1 == blocks.size()) blocks.pop_back();
    if (std::none_of(blocks.begin(), blocks.end(), [](const Block& b) { return !b.separate.empty(); }))
        independent_used = 0;
}

std::uint32_t GraphicMemory::address(std::size_t index) const {
    const auto& block = blocks.at(index);
    return !block.in_arena && block.separate.empty() ? 0 : guest_base + block.offset;
}

// 0x40808d searches by address. A second menu close can pass zero,
// which matches the first hole and subtracts that entry's size twice.
void GraphicMemory::release_address(std::uint32_t pointer) {
    for (std::size_t i = 0; i < blocks.size(); ++i) {
        if (blocks[i].in_arena || pointer != address(i)) continue;
        release(i);
        return;
    }
}

void GraphicMemory::release_all() {
    blocks.clear();
    used = total = independent_used = 0;
}

std::span<std::uint8_t> GraphicMemory::bytes(std::size_t index) {
    auto& block = blocks.at(index);
    if (!block.in_arena) return block.separate;
    return std::span(arena).subspan(block.offset, block.size);
}

std::uint32_t GraphicMemory::mission_address(std::size_t index, const char* site) const {
    if (index >= blocks.size() || !address(index)) throw std::runtime_error(site);
    return address(index);
}

std::span<std::uint8_t> GraphicMemory::mapped(std::size_t index) {
    const auto& block = blocks.at(index);
    if (arena_mapped && block.in_arena) return std::span(arena).subspan(block.offset);
    return bytes(index);
}

// 0x496ea0 builds two sets of eight palettes, each starting with the original.
void MissionPalette::build_variants() {
    constexpr unsigned order[] = {6, 5, 2, 3, 0, 1, 4};
    for (unsigned base : {0u, 8u}) {
        variants[base] = source;
        for (unsigned n = 0; n < 7; ++n) {
            auto& output = variants[base + n + 1].bytes;
            for (unsigned i = 0; i < 768; i += 3) {
                const auto r = source.bytes[i], g = source.bytes[i + 1], b = source.bytes[i + 2];
                // 0x496d20 ignores green. 0x496de0 tests both other channels.
                const bool replace = base == 0 ? b > r + 6 : r > g + b + 6;
                const int level = base == 0 ? b : r;
                for (unsigned c = 0; c < 3; ++c) {
                    const int scaled = level * remap.bytes[3 * order[n] + c] / 32;
                    output[i + c] = replace ? static_cast<std::uint8_t>(std::min(63, scaled))
                                            : source.bytes[i + c];
                }
            }
        }
    }
    // 0x497ec0, configured RGB565 surface.
    for (unsigned bank = 0; bank < 16; ++bank) {
        const auto& colors = variants[bank].bytes;
        for (unsigned i = 0; i < 256; ++i) {
            const auto r = colors[3 * i], g = colors[3 * i + 1], b = colors[3 * i + 2];
            rgb565.set16((bank * 256 + i) * 2, pack_rgb565(r, g, b));
        }
    }
    for (unsigned high = 0; high < 256; ++high) {
        const auto upper = std::uint32_t(rgb565.u16(high * 2)) << 16;
        for (unsigned low = 0; low < 256; ++low)
            pairs.set32((high * 256 + low) * 4, upper + rgb565.u16(low * 2));
    }
}

// 0x4081a0, installed graphics.
std::size_t MissionPalette::load_graphic(const std::filesystem::path& app, GraphicMemory& memory,
                                         bool use_arena, const char* name) {
    const auto path = lookup_file(find_file(app, "GFX"), name);
    if (!path) throw std::runtime_error("Unported drive fallback at 0x4081c2");
    const auto raw = read_graphic(*path, &history, &signature.bytes);
    if (raw.size() > 0x7fffffff) throw std::runtime_error("Invalid file size at 0x40829d");
    last_file_size = static_cast<std::uint32_t>(raw.size());
    const auto block = memory.allocate(last_file_size, use_arena);
    std::copy(raw.begin(), raw.end(), memory.bytes(block).begin());
    return block;
}

// CRT strncpy at 0x49d4c0 writes only the first quarter of each slot.
void MissionPalette::append_log(std::string_view message) {
    auto& entry = log[log_index & 63].bytes;
    const auto size = std::min<std::size_t>(message.size(), 256);
    std::copy_n(message.begin(), size, entry.begin());
    std::fill(entry.begin() + size, entry.begin() + 256, 0);
    log_index = (log_index + 1) & 63;
}

// 0x414d8e..0x414e06. Both routines use the split channel planes,
// ignoring the passed COL pointer. 0x494920, 0x494930 and 0x494940 return immediately.
void MissionPalette::build_shades(GraphicMemory& memory) {
    const auto xfd = memory.bytes(xfd_block);
    auto channel = [](std::uint8_t byte) {
        return static_cast<std::uint32_t>(static_cast<std::int8_t>(byte));
    };
    for (unsigned i = 0; i < 256; ++i) {
        const auto r = channel(red.bytes[i]);
        const auto high = (r >> 3) + (r >> 1);
        const auto index = (high << 12) + ((channel(green.bytes[i]) & ~1u) << 5)
                         + (channel(blue.bytes[i]) >> 1) + 65 * (high >> 3);
        if (index >= xfd.size()) throw std::runtime_error("Invalid tint index at 0x493cc2");
        tint.bytes[i] = xfd[index];
    }
    for (int level = 64; level >= 0; --level) {
        auto scale = [&](std::uint8_t byte) { return (channel(byte) * level / 64) & 63; };
        for (unsigned i = 0; i < 256; ++i) {
            const auto index = (scale(red.bytes[i]) << 12) + (scale(green.bytes[i]) << 6)
                             + scale(blue.bytes[i]);
            shades[level].bytes[i] = xfd[index];
        }
    }
}

// 0x40ff40..0x4100c9.
void MissionPalette::load(const std::filesystem::path& app, GraphicMemory& memory, bool use_arena,
                          const Record<16>& time, const std::function<void()>& restore_slot, std::int16_t terrain,
                          std::int16_t mission, std::uint32_t& animation_4afbe4, bool active_surface,
                          LoadingProgress progress) {
    local_time = time;
    field_7ffe50 = 1;
    if (restore_slot) restore_slot();
    progress(); // 0x40ff6d
    append_log("Loading Graphics");
    animation_4afbe4 = 0;
    int number = terrain + 1;
    std::snprintf(filename.data(), filename.size(), "GFX\\pal%d.col", number);
    if (terrain == 2 && (mission == 3 || mission == 9 || mission == 12)) {
        number = 1;
        std::snprintf(filename.data(), filename.size(), "GFX\\pal%d.col", number);
    }
    palette_block = load_graphic(app, memory, use_arena, filename.data() + 4);
    if (last_file_size != 768) throw std::runtime_error("Unsupported mission COL length at 0x408289");

    if (!active_surface) return; // 0x4970fd and 0x497107
    load_variants(app, number);
}

void MissionPalette::load_variants(const std::filesystem::path& app, int number) {
    const auto gfx = find_file(app, "GFX");
    const auto remap_file = lookup_file(gfx, "remap.col");
    if (!remap_file) throw std::runtime_error("Unported drive fallback at 0x497125");
    auto read_colors = [](const auto& file, Colors& dest) {
        const auto bytes = read_graphic(file);
        if (bytes.size() != 768) throw std::runtime_error("Unsupported palette size at 0x4970f0");
        std::copy(bytes.begin(), bytes.end(), dest.bytes.begin());
    };
    read_colors(*remap_file, remap);
    read_colors(find_file(gfx, "pal" + std::to_string(number) + ".col"), source);
    build_variants();
}

void MissionPalette::restore(const std::filesystem::path& app, GraphicMemory& memory,
                             std::int16_t terrain, std::uint16_t mission) {
    // 0x41cb7b and 0x4170a2. The XFD is terrain-specific even when the colour
    // variants come from palette one.
    for (auto& byte : memory.bytes(palette_block).first(768)) byte >>= 2;
    const bool first = terrain == 2 && (mission == 3 || mission == 9 || mission == 12);
    load_variants(app, first ? 1 : terrain + 1);
    load_xfd(app, memory, false, terrain);
    build_shades(memory);
    for (auto& byte : memory.bytes(palette_block).first(768)) byte <<= 2;
}

// 0x410141..0x410181. The terrain override for COL does not carry over.
void MissionPalette::load_xfd(const std::filesystem::path& app, GraphicMemory& memory,
                              bool use_arena, std::int16_t terrain) {
    // 0x493b60 reads the original allocation even without an active surface.
    const auto colors = memory.bytes(palette_block);
    for (int i = 0; i < 256; ++i) {
        red.bytes[i] = colors[3 * i];
        green.bytes[i] = colors[3 * i + 1];
        blue.bytes[i] = colors[3 * i + 2];
        squares.set16(2 * i, static_cast<std::uint16_t>((i - 128) * (i - 128)));
    }
    red.bytes[0] = green.bytes[0] = blue.bytes[0] = 0;
    if (!buffers_ready) {
        scratch_block = memory.allocate(0x10000, use_arena);
        buffers_ready = true;
        xfd_block = memory.allocate(0x40000, use_arena);
    }
    std::snprintf(filename.data(), filename.size(), "GFX\\pal%d.xfd", terrain + 1);
    const auto file = lookup_file(find_file(app, "GFX"), filename.data() + 4);
    if (!file) throw std::runtime_error("Unported drive fallback at 0x40838a");
    auto dest = memory.bytes(xfd_block);
    const auto length = std::filesystem::file_size(*file);
    if (length > dest.size()) throw std::runtime_error("Oversized XFD at 0x40841d");
    last_file_size = static_cast<std::uint32_t>(length);
    std::ifstream input(*file, std::ios::binary);
    if (!input.read(reinterpret_cast<char*>(dest.data()), last_file_size))
        throw std::runtime_error("Failed to read XFD at 0x40841d");
}
}
