#pragma once
#include "record.hpp"
#include "loading_display.hpp"
#include <filesystem>
#include <functional>
#include <span>
#include <string_view>
#include <vector>

namespace legion {
// 0x407fa0 keeps the address, size and origin of every successful allocation.
struct GraphicMemory {
    struct Block {
        std::uint32_t size;
        bool in_arena;
        std::uint32_t offset;
        std::vector<std::uint8_t> separate;
    };
    std::vector<std::uint8_t> arena;
    std::uint32_t used{}, total{};
    // Independent GlobalAlloc blocks have deterministic guest addresses.
    // The host storage remains disjoint, including on out-of-range reads.
    static constexpr std::uint32_t guest_base = 0x2400000;
    std::uint32_t independent_used{};
    std::vector<Block> blocks;
    std::size_t allocate(std::uint32_t size, bool use_arena);
    void release(std::size_t index); // 0x408070, independent allocations only
    void release_address(std::uint32_t address);
    std::uint32_t address(std::size_t index) const;
    void release_all(); // 0x408110
    std::span<std::uint8_t> bytes(std::size_t index);
    // Mission code can read a bank pointer as individual bytes.
    std::uint32_t mission_address(std::size_t index, const char* site) const;
    // An explicitly supplied contiguous arena may back reads and stores
    // beyond a BIM's allocation. Otherwise stop at the first unknown byte.
    bool arena_mapped{};
    std::span<std::uint8_t> mapped(std::size_t index);
};

struct MissionPalette {
    using Colors = Record<768>;
    Record<16> local_time;
    std::uint16_t field_7ffe50{}, log_index{};
    std::array<Record<1024>, 64> log{};
    std::array<char, 80> filename{};
    Record<4> signature;
    std::array<std::uint8_t, 4096> history{}; // 0x5abd00
    std::uint32_t last_file_size{};
    std::size_t palette_block{}; // 0x66cd44
    Colors remap, source;
    std::array<Colors, 16> variants{};
    Record<8192> rgb565;
    Record<262144> pairs;

    void load(const std::filesystem::path& app, GraphicMemory& memory, bool use_arena,
              const Record<16>& time, const std::function<void()>& restore_slot, std::int16_t terrain,
              std::int16_t mission, std::uint32_t& animation_4afbe4, bool active_surface,
              LoadingProgress progress = {});
    void restore(const std::filesystem::path& app, GraphicMemory& memory,
                 std::int16_t terrain, std::uint16_t mission);
    void load_variants(const std::filesystem::path& app, int number);
    void build_variants();
    void append_log(std::string_view message);
    Record<256> tint; // 0xaa2120
    std::array<Record<256>, 65> shades; // 0x7568d0
    void build_shades(GraphicMemory& memory);
    std::size_t load_graphic(const std::filesystem::path& app, GraphicMemory& memory,
                             bool use_arena, const char* name);

    Record<256> red, green, blue;
    Record<512> squares;
    bool buffers_ready{};
    std::size_t scratch_block{}, xfd_block{};
    void load_xfd(const std::filesystem::path& app, GraphicMemory& memory,
                  bool use_arena, std::int16_t terrain);
};
}
