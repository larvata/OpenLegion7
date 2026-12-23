#include "mission_effects.hpp"
#include "files.hpp"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace legion {
namespace {
    // 0x41376a–0x414a1e. Filename offsets in the installed executable
    // and channel dwords. Duplicate files occupy independent handles.
    struct Entry { unsigned offset, channel; };
    static constexpr Entry entries[] = {
        {0xb4cc4, 6}, {0xb4cb0, 1}, {0xb4c9c, 4}, {0xb4c8c, 4}, {0xb4c7c, 5},
        {0xb4c6c, 2}, {0xb4c58, 1}, {0xb4c44, 1}, {0xb4c34, 6}, {0xb4c24, 1},
        {0xb4c14, 1}, {0xb4c08, 1}, {0xb4bf8, 1}, {0xb4be8, 3}, {0xb4bd8, 3},
        {0xb4bc8, 3}, {0xb4bb8, 3}, {0xb4ba8, 1}, {0xb4b98, 2}, {0xb4b88, 5},
        {0xb4b74, 5}, {0xb4b64, 1}, {0xb4b50, 1}, {0xb4b44, 3}, {0xb4b30, 1},
        {0xb4b24, 1}, {0xb4b10, 6}, {0xb4b00, 6}, {0xb4af0, 4}, {0xb4ae0, 4},
        {0xb4ad4, 2}, {0xb4ac8, 5}, {0xb4abc, 5}, {0xb4aac, 6}, {0xb4a98, 1},
        {0xb4a88, 1}, {0xb4a78, 1}, {0xb4a98, 1}, {0xb4a68, 1}, {0xb4a5c, 1},
        {0xb4a4c, 1}, {0xb4a3c, 1}, {0xb4a2c, 1}, {0xb4a1c, 1}, {0xb4a0c, 1},
        {0xb49fc, 1}, {0xb49ec, 1}, {0xb49dc, 1}, {0xb49d0, 1}, {0xb49c0, 6},
        {0xb49b4, 3}, {0xb49a4, 6}, {0xb4994, 6}, {0xb4984, 6}, {0xb4978, 2},
        {0xb4b44, 3}, {0xb4b44, 2}, {0xb4968, 6}, {0xb4958, 6}, {0xb4958, 5},
        {0xb4948, 2}, {0xb4938, 4}, {0xb4928, 6}, {0xb4918, 6}, {0xb4908, 1},
        {0xb48fc, 2}, {0xb48ec, 1}, {0xb48e0, 2}, {0xb48d0, 1}, {0xb48c0, 2},
        {0xb48b0, 1}, {0xb48a4, 5}, {0xb4898, 6}, {0xb488c, 5}, {0xb487c, 6},
        {0xb486c, 6}, {0xb4860, 6}, {0xb4850, 6},
    };
}

void MissionSoundList::populate(const std::filesystem::path& app) {
    std::ifstream exe(find_file(app, "legion.exe"), std::ios::binary);
    count = 0;
    for (auto entry : entries) {
        channels[count] = entry.channel;
        auto& path = paths[count];
        exe.seekg(entry.offset);
        if (!exe.getline(path.data(), path.size(), '\0') ||
            !std::string_view(path.data()).starts_with("SFX\\"))
            throw std::runtime_error("Invalid sample path at 0x41376a");
        ++count;
    }
}

unsigned MissionEffects::channel(unsigned index) {
    if (index >= std::size(entries)) throw std::runtime_error("Invalid sound index at 0x45b4fc");
    return entries[index].channel;
}

MissionEffects::MissionEffects(const std::filesystem::path& app, SampleBank& bank,
                               const MissionSoundList& list) : direction(app) {
    static_assert(std::size(entries) == std::tuple_size_v<decltype(slots)>);
    for (unsigned i = 0; i < slots.size(); ++i) {
        auto& slot = slots[i];
        slot.path = list.paths[i].data();
        slot.channel = list.channels[i];
        slot.handle = bank.load(app, std::string_view(slot.path).substr(4)); // 0x414b2b
    }
}

// 0x416e20–0x416f45. Distance uses full differences, direction and
// horizontal pan use wrapped words. Pan bit 7 inverts the right channel.
void MissionEffects::play(Effects& effects, const SampleBank& bank, unsigned tick, unsigned index,
                          std::int16_t camera_x, std::int16_t camera_y,
                          std::int16_t x, std::int16_t y, unsigned channel_offset) const {
    const auto& slot = slots.at(index);
    const auto& sample = bank.at(slot.handle);
    if (!sample) return;
    int dx = x - std::int16_t(camera_x + 10);
    int dy = y - std::int16_t(camera_y + 7);
    auto a = std::abs(dx), b = std::abs(dy);
    auto distance = std::int16_t(std::max(a, b) + std::min(a, b) / 4);
    distance = std::int16_t(distance + distance / 2);
    int level = std::clamp(71 - std::clamp<int>(distance, 0, 80), 0, 64);
    if (level <= 4) return;
    auto angle = direction(std::int16_t(dx), std::int16_t(-2 * dy));
    unsigned pan = 32 + std::clamp(std::int16_t(dx) / 2, -30, 30);
    if (std::uint8_t((angle >> 8) + 64) > 128) pan |= 128;
    effects.play(*sample, tick, std::uint16_t(slot.channel + channel_offset), level, sample->rate(), pan);
}
}
