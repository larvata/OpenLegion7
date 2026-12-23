#include "tiles.hpp"
#include "bim.hpp"
#include <cstdio>

namespace legion {
namespace bim {
// 0x408730. The size pass ending at 0x4087af has no stores. Conversion
// overwrites each image in place and leaves the unused tail intact.
void reduce(Bytes data, std::int32_t last, Bytes colors, Bytes xfd) {
    if (last >= 65535) throw std::runtime_error("Wrapping terrain index at 0x4087ab");
    std::size_t previous = data.size();
    for (int index = 0; index <= last; ++index) {
        const std::size_t start = dword(data, 4 * index);
        if (index && start == previous) continue;
        previous = start;
        const auto width = word(data, start);
        const auto height = word(data, start + 2);
        store(data, start, width / 2);
        store(data, start + 2, height / 2);
        if (!width || !height) throw std::runtime_error("Unsupported empty tile at 0x408817");
        auto src = start + 4, dst = src;
        for (unsigned rows = height; rows; --rows) {
            for (unsigned x = 0; x < width; x += 2, src += 2) {
                if (!(rows & 1)) continue;
                if (src + 1 >= data.size()) throw TileReadError(src);
                data[dst++] = lookup(colors, xfd, data[src], data[src + 1], true);
            }
        }
    }
}
}

// 0x410206 through 0x4103b3.
void TerrainTiles::load(const std::filesystem::path& app, GraphicMemory& memory,
                        MissionPalette& palette, bool use_arena, std::int16_t terrain,
                        std::uint32_t resolution, LoadingProgress progress) {
    if (terrain > 0)
        std::snprintf(palette.filename.data(), palette.filename.size(), "GFX\\tiles%d.bim", terrain);
    else
        std::snprintf(palette.filename.data(), palette.filename.size(), "GFX\\tiles.bim");
    progress(); // 0x41023e
    bank = palette.load_graphic(app, memory, use_arena, palette.filename.data() + 4);
    auto data = memory.bytes(bank);
    last = bim::dword(data, data.size() - 4);
    if (resolution)
        bim::reduce(memory.mapped(bank), static_cast<std::int32_t>(last), memory.bytes(palette.palette_block),
               memory.bytes(palette.xfd_block));
    progress(); // 0x4102e9
    mode = 1;
    if (terrain != 3) return;
    troops[0] = palette.load_graphic(app, memory, use_arena, "gtroop.bim");
    troops[1] = palette.load_graphic(app, memory, use_arena, "btroop.bim");
    troops[2] = palette.load_graphic(app, memory, use_arena, "btroopsh.bim");
    mode = 2;
}
}
