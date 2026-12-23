#include "game_text.hpp"
#include "files.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace legion {
GameText load_game_text(const std::filesystem::path& app, std::uint32_t language) {
    GameText result;
    result.reload(app, 0); // WinMain before the menu
    if (language) result.reload(app, language);
    return result;
}

void GameText::reload(const std::filesystem::path& app, std::uint32_t language) {
    // 0x450cbc writes the fallback first. The subsequent MOVS includes
    // the terminator but leaves the rest of a short entry untouched.
    constexpr char fallback[] = "TextError!";
    for (auto& row : rows) std::copy_n(fallback, sizeof fallback, row.begin());
    constexpr std::array names{"gametext.txt", "jivtext.txt", "fretext.txt", "spmtext.txt"};
    if (language >= names.size()) throw std::runtime_error("No text stream at 0x450d57");
    auto path = lookup_file(find_file(app, "data"), names[language]);
    if (!path) throw std::runtime_error("Missing game text at 0x450d57");
    std::ifstream input(*path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open game text at 0x450d57");
    std::string line;
    unsigned i = 0;
    while (std::getline(input, line)) {
        if (line.ends_with('\r')) line.pop_back();
        if (line.empty() || line.size() >= 80 || i >= rows.size())
            throw std::runtime_error("Unsupported GameText record at 0x450d72");
        std::copy_n(line.c_str(), line.size() + 1, rows[i++].begin());
    }
    if (input.bad()) throw std::runtime_error("GameText read failed");
}

std::string GameText::mission_heading(std::int16_t mission) const {
    // 0x40eacf passes row 275 and the sign-extended mission word to sprintf.
    // Only interpret the installed decimal conversion from the data file.
    std::string text(rows[275].data());
    const auto pos = text.find("%02d");
    if (pos == std::string::npos || text.find('%') != pos || text.find('%', pos + 1) != std::string::npos)
        throw std::runtime_error("Unsupported heading format at 0x40ead5");
    auto value = std::to_string(mission);
    if (value.size() == 1) value.insert(0, 1, '0');
    text.replace(pos, 4, value);
    return text;
}

// 0x402ae0, 0x403350, 0x404f30. 0x41d3d5 always requests selector 0.
std::string_view mission_filename(std::uint32_t language) {
    switch (language) {
    case 1: return "jivmis.ini";
    case 2: return "fremis.ini";
    case 3: return "spmmis.ini";
    default: return "Missions.ini";
    }
}

std::string mission_path(std::string directory, std::uint32_t language) {
    if (directory.size() == 3 && directory.ends_with('\\')) directory.pop_back();
    directory += "\\data\\";
    directory += mission_filename(language);
    return directory;
}

// 0x475740 clears four words per row. IDs and other fields survive.
void MenuControls::reset(std::uint32_t& cursor_ticks) {
    for (unsigned i = 0; i < rows.size(); ++i) {
        field_5926d0[i] = 0;
        rows[i].set16(0, 0xffff);
        for (auto off : {0x12, 0x24, 0x26}) rows[i].set16(off, 0);
    }
    field_59e734 = 2;
    field_5926b0 = field_4c5894 = cursor_ticks = 0;
    field_4c4e78 = 0xffff;
    field_59ef44 = 1;
}

// 0x476160(-1) marks the first match for each occupied ID. Inactive
// rows still participate in the nested ID lookup.
void MenuControls::mark(std::int16_t id) {
    if (id == -1) {
        for (auto& row : rows) {
            if (row.i16(0) == -1) continue;
            if (row.i16(2) == -1) throw std::runtime_error("Recursive menu ID at 0x4761ca");
            mark(row.i16(2));
        }
        return;
    }
    for (auto& row : rows) {
        if (row.i16(2) != id) continue;
        row.set16(0x24, 2);
        return;
    }
    mark(-1); // AX remains -1 when the search fails.
}

// 0x40db5d. Holding all four scan codes also repeats the reload.
bool MenuControls::change_language(const std::filesystem::path& app,
                                   std::span<const std::uint16_t, 256> keys,
                                   std::uint32_t& language, GameText& text) {
    if (!keys[0x24] || !keys[0x17] || !keys[0x2f] || !keys[0x12]) return false;
    language = 1;
    text.reload(app, language);
    mark(-1);
    return true;
}
}
