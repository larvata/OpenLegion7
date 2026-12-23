#pragma once
#include "record.hpp"
#include <filesystem>
#include <istream>
#include <memory>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace legion {
class MissionRuntime;
struct GameTables;

// The file opens and closes are significant. An unsuccessful reopen or
// signature mismatch returns before the first state read.
class SaveFiles {
public:
    virtual ~SaveFiles() = default;
    virtual std::unique_ptr<std::istream> read(std::string_view path) = 0;
    virtual std::unique_ptr<std::ostream> write(std::string_view path) = 0;
    virtual void remove(std::string_view path) = 0;
};

class SlotDirectory final : public SaveFiles {
    std::filesystem::path data;
    std::filesystem::path resolve(std::string_view path) const;
public:
    explicit SlotDirectory(const std::filesystem::path& app);
    std::unique_ptr<std::istream> read(std::string_view path) override;
    std::unique_ptr<std::ostream> write(std::string_view path) override;
    void remove(std::string_view path) override;
};

struct SaveRange { std::uint32_t address, size; };
inline constexpr std::array<SaveRange, 310> save_ranges{{
#include "save_layout.inc"
}};

class SaveGame {
public:
    static constexpr std::size_t raw_size = 0x239d7a;
    static constexpr std::size_t max_size = 20 + raw_size + (raw_size + 7) / 8;
    explicit SaveGame(const std::filesystem::path& app);
    static std::string filename(std::int16_t slot);
    std::span<std::uint8_t> bytes(std::uint32_t address, std::size_t length);
    std::span<std::uint8_t> bytes(SaveRange range) { return bytes(range.address, range.size); }
    std::uint16_t word(std::uint32_t address);
    void set16(std::uint32_t address, std::uint16_t value);
    void set32(std::uint32_t address, std::uint32_t value);
    Record<32768> dictionary; // 0x5acd20
    // 0x4321f0 and 0x433a60.
    void store(SaveFiles&, std::int16_t slot, std::string_view label);
    bool restore(SaveFiles&, std::int16_t slot, MissionRuntime&);
    void capture(MissionRuntime&);
    void apply(MissionRuntime&);

private:
    // Canonical little-endian storage for the serialized globals. Keep
    // the original bytes of opaque ranges and partially modelled tails.
    static constexpr unsigned first = 0x4af678, end = 0x9e2db0;
    std::vector<std::uint8_t> globals;
    void transfer(MissionRuntime&, bool reading);
    void repair_callbacks(const GameTables&);
    void compress(std::istream&, std::ostream&);
    void expand(std::istream&, std::ostream&);
};
}
