#pragma once
#include "mixer.hpp"
#include "sample.hpp"

namespace legion {
struct XmInstrument {
    std::array<std::uint8_t, 201> record{};
    std::vector<Sample> samples;
    // Adjacent heap byte at +238 when no sample record was allocated.
    std::optional<std::uint8_t> empty_volume;
};

struct XmModule {
    std::array<std::uint8_t, 20> title{};
    std::array<std::uint8_t, 256> orders{};
    std::uint8_t last_order{}, speed{}, tempo{}, flags{}, channels{};
    std::vector<std::vector<std::uint8_t>> patterns;
    std::vector<XmInstrument> instruments;
};

XmModule load_xm(const std::filesystem::path& app, std::string_view folder, std::string_view name);

struct XmPlayback {
    bool playing{};
    unsigned start(const XmModule& module, std::span<MixerVoice> music);
    unsigned stop(const XmModule& module, std::span<MixerVoice> music);
};
}
