#include "files.hpp"
#include <algorithm>
#include <stdexcept>
#include <string>

namespace {
char fold(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
}
}

std::optional<std::filesystem::path> legion::lookup_file(const std::filesystem::path& directory, std::string_view name) {
    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        const auto filename = entry.path().filename().string();
        if (std::equal(name.begin(), name.end(), filename.begin(), filename.end(),
                       [](char a, char b) { return fold(a) == fold(b); }))
            return entry.path();
    }
    return std::nullopt;
}

std::filesystem::path legion::find_file(const std::filesystem::path& directory, std::string_view name) {
    if (auto path = lookup_file(directory, name)) return *path;
    throw std::runtime_error("File unavailable: " + (directory / name).string());
}
