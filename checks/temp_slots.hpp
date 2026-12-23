#pragma once
#include "save_game.hpp"
#include <chrono>
#include <fstream>
#include <stdexcept>

struct TemporarySlots final : legion::SaveFiles {
    struct Location {
        const std::filesystem::path root;
        Location() : root(std::filesystem::temp_directory_path() /
            ("legion-save-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {
            if (!std::filesystem::create_directory(root)) throw std::runtime_error("Cannot create test directory");
            std::filesystem::create_directory(root / "DaTa");
        }
        ~Location() {
            std::error_code ec;
            std::filesystem::remove_all(root, ec);
        }
    } location;
    const std::filesystem::path path = location.root / "DaTa" / "SaVe7.SaV";
    legion::SlotDirectory disk{location.root};
    unsigned reads{}, deletions{};

    std::unique_ptr<std::istream> read(std::string_view name) override {
        if (name != "data//save.tmp") ++reads;
        return disk.read(name);
    }
    std::unique_ptr<std::ostream> write(std::string_view name) override { return disk.write(name); }
    void remove(std::string_view name) override {
        ++deletions;
        disk.remove(name);
    }
};
