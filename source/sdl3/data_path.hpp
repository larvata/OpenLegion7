#pragma once
#include <filesystem>
#include <optional>

// Locating the user's 7th Legion installation for a normal launch.
//
// Resolution order (first match wins):
// 1. --data <path> on the command line.
// 2. The LEGION_DATA environment variable.
// 3. The first command-line argument that does not start with '-'.
// 4. "gameDataPath" in prefs.json inside the config folder
//    (macOS ~/Library/Application Support/7thLegion, Windows
//    %APPDATA%\7thLegion, Linux $XDG_CONFIG_HOME/7thLegion or
//    ~/.config/7thLegion).
// 5. Inside the config folder: data/, gamedata/, then the folder itself.
// 6. ./gamedata and ./gamedata/app under the working directory, then the
//    executable's folder and up to 8 parents, each with gamedata/,
//    gamedata/app and data/.
// A folder counts when it holds legion.exe and GFX/newfont.bim (any case);
// a DATA, GFX or SFX subfolder stands for its parent.
namespace legion_sdl {
bool is_valid_game_data_dir(const std::filesystem::path& directory);
std::optional<std::filesystem::path> find_game_data(int argc, char** argv);
std::filesystem::path config_dir();
void save_game_data_path(const std::filesystem::path& directory);
// A message box and the native folder picker; a valid choice is saved.
std::optional<std::filesystem::path> prompt_for_game_data_dir();
}
