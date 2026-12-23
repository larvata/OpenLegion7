#pragma once
#include "wave_output.hpp"
#include "loading_display.hpp"
#include "mission.hpp"
#include "mission_effects.hpp"
#include <string>

namespace legion {
struct MissionGraphics;
// One draw at 0x4513b6 for the entire session, before entering the menu.
struct CampaignMusic {
    explicit CampaignMusic(Random& random) : offset(random.draw() & 7) {}
    const std::uint32_t offset;
    struct Selection {
        std::uint32_t track; // EBP-0x20 before the terrain override
        std::string filename;
    };
    static Selection multiplayer(const std::filesystem::path& app, std::int16_t terrain,
                                 std::uint32_t synchronized_value);
    std::string filename(const std::filesystem::path& app, const MissionMap& map) const;
};

// The device reads the looping buffer independently of the multimedia timer.
class MusicPlayback {
public:
    MusicPlayback() = default;
    void load_mission_audio(const std::filesystem::path& app, const CampaignMusic& music,
                            const MissionMap& map, MissionGraphics* graphics, LoadingProgress progress);
    MusicPlayback(const std::filesystem::path& app, std::string_view stem);
    MusicPlayback(const std::filesystem::path& app, const CampaignMusic& music, const MissionMap& map);
    const MissionEffects& mission_effects() const { return mission_bank.value(); }
    const SampleBank& sample_bank() const { return samples; }
    // 0x46f640 defaults to the sample rate and pan 64, 0x46f720
    // supplies a frequency and forces pan 32.
    void play_handle(unsigned handle, unsigned channel, std::uint8_t level,
                     std::uint32_t frequency = 0xffffffff, std::uint8_t pan = 64);
    VolumeRamp& music_level() { return levels()[0]; }
    void positional_effect(unsigned index, std::int16_t camera_x, std::int16_t camera_y,
                           std::int16_t x, std::int16_t y);
    // 0x416e20 with a channel other than the sample's own.
    void positional_effect_on(unsigned index, unsigned channel, std::int16_t camera_x,
                              std::int16_t camera_y, std::int16_t x, std::int16_t y);
    void request_order(int order);
    void countdown_sound(int index, std::int16_t camera_x, std::int16_t camera_y,
                         std::int16_t x, std::int16_t y);
    std::array<std::int32_t, 8> channel_sources{}; // 0x9e3bc0
    std::int32_t requested_order{}; // 0x4b565c
    void start_mission(const std::filesystem::path& app);
    enum class Screen { title, menu };
    explicit MusicPlayback(const std::filesystem::path& app, Screen screen = Screen::menu);
    void open_front_device(const std::filesystem::path&, const AudioOptions&, bool first);
    void open_cinematic(const std::filesystem::path& app, std::string_view stem, const AudioOptions&);
    void load_transition(const std::filesystem::path&, std::string_view file);
    void open_transition(const std::filesystem::path&, const AudioOptions&);
    void start_transition();
    void open_title(const std::filesystem::path& app);
    void open_menu(const std::filesystem::path& app);
    void menu_click();
    void centered_click();
    void reopen(const std::filesystem::path&, const AudioOptions&);
    void set_volume(unsigned channel, std::uint8_t level);
    MusicPlayback(const MusicPlayback&) = delete;
    MusicPlayback& operator=(const MusicPlayback&) = delete;

    bool active() const { return wave.has_value(); }
    const WaveOutput& output() const { return wave.value(); }
    std::span<const MixerVoice> effect_voices() const {
        if (wave) return wave->effects.voices;
        if (saved_effects) return *saved_effects;
        return {};
    }
    bool loaded() const { return module.has_value(); }
    bool playing() const { return wave && wave->tracker->player.playing; }
    unsigned channels() const { return module ? module->channels : 0; }
    void timer();
    void fade();
    void stop();
    void close();
    void unload();
    std::vector<std::uint8_t> render(unsigned frames);

    static constexpr unsigned period_ms = 125, menu_ms = 500, fade_ms = 1000, stop_ms = 1100, close_ms = 1100;

private:
    AudioOptions options;
    SampleBank samples;
    std::optional<MissionEffects> mission_bank;
    unsigned click_slot{}, centered_slot{};
    void load_clicks(const std::filesystem::path& app);
    std::optional<XmModule> module;
    std::optional<WaveOutput> wave;
    void open_wave(const std::filesystem::path& app, bool start);
    // 0x54777c holds the eight effect slots outside the XM voice range.
    std::optional<std::array<MixerVoice, 8>> saved_effects;
    std::array<std::vector<std::uint8_t>, 8> retained_samples;
    // 0x5492cf..0x5492d4 are live even between waveOut devices.
    std::array<VolumeRamp, 2> saved_levels{};
    std::array<VolumeRamp, 2>& levels() {
        if (!wave) return saved_levels;
        return (wave->tracker ? wave->tracker->volumes : wave->volumes).ramps;
    }
    std::uint64_t played{};
    std::uint32_t ticks{};
    std::uint16_t tick_left{};
};
}
