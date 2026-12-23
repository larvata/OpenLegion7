#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <vector>

namespace legion {
struct VolumeRamp {
    std::uint8_t current = 128, step{}, target{};
    unsigned set(std::uint8_t level, std::uint8_t speed);
    void advance();
};

struct MixerChannel {
    std::uint32_t group{};
    std::uint8_t master{}, level{}, mask1{}, mask2{}, gain1{}, gain2{};
    std::uint8_t pan{}, envelope{}, flags{}, fraction{}, whole{};
};

struct MixerVolumes {
    std::array<VolumeRamp, 2> ramps;
    std::array<MixerChannel, 64> channels;
    void advance();
};

struct MixDispatch {
    std::uint8_t flags, left, right;
    std::int32_t table_offset;
};

struct MixerVoice {
    MixerChannel channel;
    std::span<const std::uint8_t> samples;
    std::uint32_t loop, end, cursor;
    std::uint8_t phase;
};

struct MixerTables {
    explicit MixerTables(const std::filesystem::path& app, std::uint8_t format);
    std::optional<MixDispatch> dispatch(const MixerChannel& channel, bool envelope) const;
    std::array<std::int32_t, 65 * 256> high{}, low{};
    std::array<std::uint8_t, 8192> clip{}, interpolation{};
    std::int32_t scalar_entry(int row, std::uint8_t sample) const;
    // Only available when the caller knows the memory around the tables.
    std::span<const std::uint8_t> preceding{};
    std::span<const std::uint8_t> adjacent{};
    std::uint8_t format;
};

struct StereoFrame {
    std::int16_t left, right;
};

void mix_scalar(const MixerTables& tables, std::span<std::uint32_t> buffer,
                unsigned start, unsigned count, std::span<const std::uint8_t> source,
                std::uint8_t phase, std::uint16_t increment, MixDispatch dispatch);
std::vector<std::uint8_t> convert_scalar(const MixerTables& tables,
                                         std::span<const std::uint32_t> samples);

// The original MMX path uses a stereo accumulator aligned to eight bytes.
void mix_stereo_mmx(std::span<StereoFrame> buffer, unsigned start, unsigned count,
                    std::span<const std::uint8_t> source, std::uint8_t phase,
                    std::uint16_t increment, MixDispatch dispatch);
std::vector<std::uint8_t> convert_stereo_mmx(std::span<const StereoFrame> frames,
                                             std::uint8_t output);

// The callback advances 0x48848a and returns the next tick length.
std::vector<std::uint8_t> render_music_mmx(const MixerTables& tables,
    std::span<MixerVoice> voices, std::uint16_t& tick_left, std::uint16_t frames,
    const std::function<std::uint16_t()>& next_tick = {}, std::span<MixerVoice> reserved = {});

std::vector<std::uint8_t> render_music_scalar(const MixerTables& tables,
    std::span<MixerVoice> voices, std::uint16_t& tick_left, std::uint16_t frames,
    const std::function<std::uint16_t()>& next_tick = {}, std::span<MixerVoice> reserved = {});

struct DelayTap {
    std::uint32_t milliseconds, percent;
};

struct MixerDelay {
    MixerDelay(std::uint32_t rate, std::uint32_t feedback, std::uint32_t cutoff,
               const std::array<DelayTap, 6>& taps);
    std::array<std::int16_t, 32768> ring{};
    unsigned position{};

protected:
    std::array<unsigned, 6> offsets{};
    std::array<std::uint32_t, 6> gains{};
    std::uint32_t old_gain, new_gain, feedback_gain;
};

struct StereoDelay : MixerDelay {
    using MixerDelay::MixerDelay;
    void mix(StereoFrame& output, StereoFrame effects);
    std::int16_t previous{};
};

struct ScalarDelay : MixerDelay {
    using MixerDelay::MixerDelay;
    void mix(const MixerTables& tables, std::span<std::uint32_t> output,
             std::span<const std::uint32_t> effects);
    std::int32_t previous{};
};

void render_effects_scalar(const MixerTables& tables, std::span<MixerVoice> voices,
    std::uint16_t tick_left, std::uint16_t tick_size, bool music,
    std::span<std::uint8_t> pcm, ScalarDelay* delay = nullptr);
void render_effects_mmx(const MixerTables& tables, std::span<MixerVoice> voices,
    std::uint16_t tick_left, std::uint16_t tick_size, bool music,
    std::span<std::uint8_t> pcm, StereoDelay* delay = nullptr);
}
