#include "bitmap.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>

namespace legion {
int BitmapDisplay::draw(Frame& screen, Screen id, char drive, const Open& open) {
    constexpr std::array<std::string_view, 6> names{
        "data\\opnauto.bmp", "gfx\\credits01.bmp", "gfx\\credits02.bmp",
        "gfx\\credits03.bmp", "gfx\\credits04.bmp", "gfx\\credits05.bmp"};
    const auto name = names.at(unsigned(id));
    consumed = 0;
    auto file = open(name);
    if (!file) {
        // 0x49ab4a uses "%c\\\\%s" verbatim, with no colon.
        std::string path(1, drive);
        path += "\\\\";
        path += name;
        std::copy_n(path.c_str(), path.size() + 1, retry.begin());
        file = open(path);
        if (!file) return 0;
    }
    consumed = std::min(header.size(), file->size());
    std::copy_n(file->begin(), consumed, header.begin());
    // The three byte-sized fread destinations are cleared before each
    // pixel. Neither the header dimensions nor the pixel offset is used.
    auto channel = [&]() -> unsigned { return consumed < file->size() ? (*file)[consumed++] : 0; };
    for (int row = 307200; row > 0; row -= 640) {
        for (int x = 0; x < 640; ++x) {
            const auto blue = channel(), green = channel(), red = channel();
            // 0x49ac44 consumes the bottom row with no in-bounds stores.
            if (row + x < 307200)
                screen[row + x] = std::uint16_t(((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3));
        }
    }
    return 0;
}

int BitmapDisplay::draw(Frame& screen, Screen id, const std::filesystem::path& app) {
    return draw(screen, id, 0, [&](std::string_view name) -> std::optional<std::vector<std::uint8_t>> {
        if (name.front() == 0) return {}; // no CD drive for the installed files
        auto split = name.find('\\');
        auto folder = lookup_file(app, name.substr(0, split));
        if (!folder) return {};
        auto path = lookup_file(*folder, name.substr(split + 1));
        if (!path) return {};
        std::ifstream input(*path, std::ios::binary);
        if (!input) return {};
        std::vector<std::uint8_t> bytes(std::filesystem::file_size(*path));
        input.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
        bytes.resize(input.gcount());
        return bytes;
    });
}
}
