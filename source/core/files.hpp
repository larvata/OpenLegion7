#pragma once
#include <filesystem>
#include <optional>
#include <string_view>

namespace legion {
// The game's ASCII names can have different casing in the installation.
std::optional<std::filesystem::path> lookup_file(const std::filesystem::path& directory, std::string_view name);
std::filesystem::path find_file(const std::filesystem::path& directory, std::string_view name);
}
