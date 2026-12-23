#pragma once
#include "mixer.hpp"
#include "sample.hpp"

namespace legion {
unsigned mixer_rate(unsigned requested);
// Loaded sample buffers must outlive their voices.
struct Effects {
    explicit Effects(const std::filesystem::path& app, unsigned requested = 44000);
    Effects(const std::filesystem::path& app, unsigned requested, unsigned selected, std::uint8_t mode);
    void play(const Sample& sample, unsigned tick, unsigned channel, std::uint8_t level,
              std::uint32_t frequency, std::uint8_t pan);
    void menu_click(const Sample& sample, unsigned tick);
    std::vector<std::uint8_t> render(unsigned frames);

    MixerTables tables;
    std::array<MixerVoice, 8> voices{};
    unsigned rate;
    std::uint16_t tick_size;
};
}
