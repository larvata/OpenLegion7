#include "data_path.hpp"
#include "files.hpp"
#include <SDL3/SDL.h>
#include <atomic>
#include <cctype>
#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>

namespace fs = std::filesystem;

namespace legion_sdl {
namespace {
bool is_folder(const fs::path& path) {
    std::error_code error;
    return fs::is_directory(path, error);
}

bool same_name(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) return false;
    return true;
}

// A DATA, GFX or SFX folder of the installation stands for the installation.
fs::path normalize_candidate(fs::path path) {
    std::error_code error;
    if (auto absolute = fs::absolute(path, error); !error) path = absolute;
    path = path.lexically_normal();
    if (!path.has_filename() && path.has_parent_path()) path = path.parent_path();
    const auto name = path.filename().string();
    if ((same_name(name, "DATA") || same_name(name, "GFX") || same_name(name, "SFX")) &&
        is_valid_game_data_dir(path.parent_path()))
        return path.parent_path();
    return path;
}

std::optional<fs::path> accept(const fs::path& candidate) {
    if (candidate.empty()) return std::nullopt;
    auto path = normalize_candidate(candidate);
    if (is_valid_game_data_dir(path)) return path;
    return std::nullopt;
}

std::string read_text(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return {};
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

// Parse one JSON UTF-16 escape. A high surrogate must be followed by
// a second escape. The path saved by SDL itself normally contains UTF-8.
bool escaped_character(std::string_view text, std::size_t& at, std::string& value) {
    auto read = [&](unsigned& word) {
        if (text.size() - at < 5) return false;
        const auto* end = text.data() + at + 5;
        const auto result = std::from_chars(end - 4, end, word, 16);
        if (result.ec != std::errc{} || result.ptr != end) return false;
        at += 4;
        return true;
    };
    unsigned code;
    if (!read(code) || !code || (code >= 0xdc00 && code <= 0xdfff)) return false;
    if (code >= 0xd800 && code <= 0xdbff) {
        if (text.substr(at + 1, 2) != "\\u") return false;
        at += 2;
        unsigned low;
        if (!read(low) || low < 0xdc00 || low > 0xdfff) return false;
        code = 0x10000 + ((code - 0xd800) << 10) + (low - 0xdc00);
    }
    if (code < 0x80) value += char(code);
    else {
        if (code < 0x800) value += char(0xc0 | (code >> 6));
        else {
            if (code < 0x10000) value += char(0xe0 | (code >> 12));
            else {
                value += char(0xf0 | (code >> 18));
                value += char(0x80 | ((code >> 12) & 0x3f));
            }
            value += char(0x80 | ((code >> 6) & 0x3f));
        }
        value += char(0x80 | (code & 0x3f));
    }
    return true;
}

// The string value of "gameDataPath" in prefs.json, if any.
std::optional<fs::path> saved_game_data_path() {
    const auto config = config_dir();
    if (config.empty()) return std::nullopt;
    const auto text = read_text(config / "prefs.json");
    constexpr std::string_view field = "\"gameDataPath\"";
    const auto key = text.find(field);
    if (key == std::string::npos) return std::nullopt;
    auto at = text.find_first_not_of(" \r\n\t", key + field.size());
    if (at == std::string::npos || text[at] != ':') return std::nullopt;
    at = text.find_first_not_of(" \r\n\t", at + 1);
    if (at == std::string::npos || text[at] != '"') return std::nullopt;
    std::string value;
    for (++at; at < text.size(); ++at) {
        const char c = text[at];
        if (c == '"') return fs::path(std::u8string(value.begin(), value.end()));
        if (static_cast<unsigned char>(c) < 0x20) return std::nullopt;
        if (c != '\\') {
            value += c;
            continue;
        }
        if (++at >= text.size()) break;
        switch (text[at]) {
        case 'n': value += '\n'; break;
        case 't': value += '\t'; break;
        case 'r': value += '\r'; break;
        case 'b': value += '\b'; break;
        case 'f': value += '\f'; break;
        case 'u':
            if (!escaped_character(text, at, value)) return std::nullopt;
            break;
        case '"': case '\\': case '/': value += text[at]; break;
        default: return std::nullopt;
        }
    }
    return std::nullopt;
}

std::string json_string(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (static_cast<unsigned char>(c) < 0x20) {
                char code[8];
                SDL_snprintf(code, sizeof code, "\\u%04x", unsigned(static_cast<unsigned char>(c)));
                out += code;
            } else {
                out += c;
            }
        }
    }
    return out + "\"";
}

fs::path executable_dir() {
    if (const char* base = SDL_GetBasePath()) return fs::path(base);
    return {};
}
} // namespace

bool is_valid_game_data_dir(const fs::path& directory) {
    if (directory.empty() || !is_folder(directory)) return false;
    try {
        const auto exe = legion::lookup_file(directory, "legion.exe");
        if (!exe || !fs::is_regular_file(*exe)) return false;
        const auto gfx = legion::lookup_file(directory, "GFX");
        if (!gfx || !is_folder(*gfx)) return false;
        const auto font = legion::lookup_file(*gfx, "newfont.bim");
        return font && fs::is_regular_file(*font);
    } catch (const std::exception&) {
        return false;
    }
}

fs::path config_dir() {
#if defined(_WIN32)
    if (const char* appdata = std::getenv("APPDATA"); appdata && *appdata) return fs::path(appdata) / "7thLegion";
    return {};
#elif defined(__APPLE__)
    if (const char* home = std::getenv("HOME"); home && *home)
        return fs::path(home) / "Library" / "Application Support" / "7thLegion";
    return {};
#else
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg) return fs::path(xdg) / "7thLegion";
    if (const char* home = std::getenv("HOME"); home && *home) return fs::path(home) / ".config" / "7thLegion";
    return {};
#endif
}

std::optional<fs::path> find_game_data(int argc, char** argv) {
    // 1. --data <path>
    for (int i = 1; i + 1 < argc; ++i)
        if (std::string_view(argv[i]) == "--data") {
            if (auto found = accept(argv[i + 1])) return found;
            break;
        }
    // 2. LEGION_DATA
    if (const char* variable = std::getenv("LEGION_DATA"); variable && *variable)
        if (auto found = accept(variable)) return found;
    // 3. The first positional argument (the value after --data is not one).
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument(argv[i]);
        if (argument == "--data") {
            ++i;
            continue;
        }
        if (argument.empty() || argument.front() == '-') continue;
        if (auto found = accept(argv[i])) return found;
        break;
    }
    // 4. prefs.json
    if (const auto saved = saved_game_data_path())
        if (auto found = accept(*saved)) return found;
    // 5. The config folder.
    if (const auto config = config_dir(); !config.empty())
        for (const auto& candidate : {config / "data", config / "gamedata", config})
            if (auto found = accept(candidate)) return found;
    // 6. The working directory, then the executable's folder and its parents.
    for (const auto& candidate : {fs::path("gamedata"), fs::path("gamedata") / "app"})
        if (auto found = accept(candidate)) return found;
    auto directory = executable_dir().lexically_normal();
    if (!directory.has_filename() && directory.has_parent_path()) directory = directory.parent_path();
    for (int level = 0; level <= 8 && !directory.empty(); ++level) {
        for (const auto& candidate : {directory, directory / "gamedata", directory / "gamedata" / "app", directory / "data"})
            if (auto found = accept(candidate)) return found;
        const auto parent = directory.parent_path();
        if (parent == directory) break;
        directory = parent;
    }
    return std::nullopt;
}

void save_game_data_path(const fs::path& directory) {
    const auto config = config_dir();
    if (config.empty()) return;
    std::error_code error;
    fs::create_directories(config, error);
    if (error) return;
    std::ofstream file(config / "prefs.json", std::ios::binary | std::ios::trunc);
    if (!file) return;
    const auto utf8 = directory.u8string();
    file << "{\n  \"gameDataPath\": " << json_string(std::string(utf8.begin(), utf8.end())) << "\n}\n";
}

std::optional<fs::path> prompt_for_game_data_dir() {
    if (!SDL_Init(SDL_INIT_VIDEO)) return std::nullopt;
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "7th Legion",
                             "The 7th Legion game files were not found.\n\n"
                             "Choose the folder of your installation: the one that holds legion.exe.",
                             nullptr);
    struct Choice {
        std::atomic<bool> done{false};
        std::string path;
    } choice;
    SDL_ShowOpenFolderDialog(
        [](void* userdata, const char* const* files, int) {
            auto& result = *static_cast<Choice*>(userdata);
            if (files && files[0]) result.path = files[0];
            result.done = true;
        },
        &choice, nullptr, nullptr, false);
    while (!choice.done) {
        SDL_Event event;
        SDL_WaitEventTimeout(&event, 50);
    }
    if (choice.path.empty()) return std::nullopt;
    auto found = accept(choice.path);
    if (found) {
        save_game_data_path(*found);
    } else {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "7th Legion",
                                 "That folder does not hold legion.exe and GFX/newfont.bim.", nullptr);
    }
    return found;
}
} // namespace legion_sdl
