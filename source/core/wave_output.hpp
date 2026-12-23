#pragma once
#include "effects.hpp"
#include "tracker.hpp"

namespace legion {
struct AudioOptions {
    std::uint16_t music = 64, sound = 128;
    std::uint32_t rate = 22050, type = 1;
    std::uint16_t use_sound = 1;
};
AudioOptions audio_options(const std::filesystem::path& app);

struct WaveFormat {
    std::uint16_t channels{};
    std::uint32_t rate{}, bytes_per_second{};
    std::uint16_t stride{}, bits{};
};
// Portable device boundary for 0x486b49 and 0x486294. The caller
// supplies a device only when a window and factory are available.
struct DirectAudio {
    enum class Resource { device, primary, secondary };
    enum class Lock { ready, lost, failed };
    virtual ~DirectAudio() = default;
    virtual bool create() = 0;
    virtual bool set_priority() = 0;
    virtual std::uint32_t capabilities() = 0;
    virtual bool create_buffer(unsigned flags, unsigned bytes, const WaveFormat* format) = 0;
    virtual bool set_primary_format(const WaveFormat& format) = 0;
    virtual unsigned buffer_bytes(Resource buffer) = 0;
    virtual bool play_loop() = 0;
    virtual void stop() = 0;
    virtual void release(Resource resource) = 0;
    virtual Lock lock(unsigned bytes, std::span<std::uint8_t>& buffer) = 0;
    virtual void restore() = 0;
    struct Position { std::uint32_t play, write; };
    virtual Position position() = 0;
    virtual void unlock(std::span<std::uint8_t> buffer) = 0;
};

struct WaveDevice {
    DirectAudio* direct{};
    unsigned buffer_size{};
    WaveFormat format{};
    std::uint32_t rate{}, error{};
    std::uint8_t mode{};
};
enum class WaveOperation { query, open, reset, close };
using WaveRequest = std::function<bool(const WaveFormat&, WaveOperation)>;
WaveDevice select_wave_device(AudioOptions options, const WaveRequest& request = {},
                              DirectAudio* direct = nullptr, unsigned channels = 8);

// 0x4864f7 with successful TIME_BYTES queries.
struct WaveOutput {
    WaveOutput(const std::filesystem::path& app, AudioOptions options,
               const XmModule* song = nullptr, bool start = true);
    WaveOutput(const std::filesystem::path& app, AudioOptions options, const WaveDevice& device,
               const XmModule* song = nullptr, bool start = true);
    void reopen(const std::filesystem::path&, AudioOptions);
    void update(std::uint32_t position);
    void update_direct();
    void close_direct();
    bool direct_active() const { return direct != nullptr; }
    bool callback_busy() const { return busy; }

    Effects effects;
    std::optional<XmTracker> tracker;
    MixerVolumes volumes{};
    unsigned stride;
    std::vector<std::uint8_t> ring;
    std::uint32_t music_cursor, effects_cursor, tick{};
    std::uint16_t tick_left{};

private:
    DirectAudio* direct;
    bool busy{};
    std::uint32_t latency_bytes;
    void mix_to(unsigned music, unsigned sound, std::span<std::uint8_t> buffer);
    void advance_music(std::span<std::uint8_t> buffer);
};
}
