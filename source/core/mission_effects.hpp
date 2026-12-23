#pragma once
#include "direction.hpp"
#include "effects.hpp"
#include <string>

namespace legion {
// Filename and channel tables exist even when sample loading is disabled.
struct MissionSoundList {
    std::uint16_t count{}; // 0x716624
    std::array<std::uint32_t, 100> channels{}; // 0x719fd0
    std::array<std::array<char, 40>, 100> paths{}; // 0x804720
    void populate(const std::filesystem::path& app);
};

class MissionEffects {
public:
    struct Slot {
        std::string path;
        unsigned channel{};
        unsigned handle{};
    };

    MissionEffects(const std::filesystem::path& app, SampleBank& bank, const MissionSoundList& list);
    static unsigned channel(unsigned index);
    void play(Effects& effects, const SampleBank& bank, unsigned tick, unsigned index,
              std::int16_t camera_x, std::int16_t camera_y, std::int16_t x, std::int16_t y,
              unsigned channel_offset = 0) const;
    std::array<Slot, 78> slots;

private:
    DirectionTable direction;
};
}
