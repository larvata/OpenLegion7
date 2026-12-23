#include "wave_output.hpp"
#include "siege.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
AudioOptions audio_options(const std::filesystem::path& app) {
    return read_settings(app).audio;
}

namespace {
// 0x486c9c and 0x486e09 commit the accepted format before 0x4895a9.
void commit_format(WaveDevice& device) {
    device.rate = device.format.rate;
    device.mode = (device.mode & 4) | (device.format.channels >> 1)
                | (device.format.bits == 8 ? 128 : 2);
}

// 0x486b5f..0x486d6c. Failure drops only the resources acquired
// before the failed call, then continues with the same wave format.
bool open_direct(DirectAudio& audio, WaveDevice& device, unsigned mixer_error) {
    using Resource = DirectAudio::Resource;
    if (!audio.create()) return false;
    if (audio.set_priority() && !(audio.capabilities() & 0x20) &&
        audio.create_buffer(1, 0, nullptr)) {
        if (audio.set_primary_format(device.format)) {
            audio.buffer_bytes(Resource::primary);
            if (audio.create_buffer(0x8000, device.format.bytes_per_second, &device.format)) {
                auto size = audio.buffer_bytes(Resource::secondary);
                if (audio.play_loop()) {
                    commit_format(device);
                    if (!mixer_error) {
                        if (!size) throw std::runtime_error("Zero secondary buffer size at 0x486d03");
                        device.direct = &audio;
                        device.buffer_size = size;
                        return true;
                    }
                }
                audio.release(Resource::secondary);
            }
        }
        audio.release(Resource::primary);
    }
    audio.release(Resource::device);
    return false;
}
}

// 0x486a1f, format selection with the game's 250 ms latency.
// 0x486b26 tests the byte rate, not the sample rate.
WaveDevice select_wave_device(AudioOptions options, const WaveRequest& request,
                              DirectAudio* direct, unsigned channels) {
    WaveDevice device;
    device.mode = options.type;
    device.rate = mixer_rate(options.rate);
    WaveFormat candidate{2, device.rate * 2, 88200 * 4, 4, 16};
    // The original halves the two initial values in parallel. Odd
    // half-rates can therefore leave a different byte rate.
    for (unsigned rate = 88200; rate > device.rate; rate >>= 1)
        candidate.bytes_per_second >>= 1;
    candidate.bytes_per_second *= 2;
    for (;;) {
        if (candidate.rate == 11025) {
            if (candidate.bits == 16) {
                candidate.stride >>= 1;
                candidate.bits = 8;
            } else {
                candidate.channels >>= 1;
                candidate.bits = 16;
            }
            candidate.rate = device.rate;
            candidate.bytes_per_second = device.rate * candidate.stride;
        } else {
            candidate.rate >>= 1;
            candidate.bytes_per_second >>= 1;
        }
        if (!candidate.rate)
            throw std::runtime_error("Unported zero-rate retry at 0x486aaf");
        if (((device.mode & 2) || candidate.bits != 16) &&
            ((device.mode & 1) || candidate.channels != 2) &&
            (!request || request(candidate, WaveOperation::query))) break;
        if (candidate.bytes_per_second == 11025) {
            device.error = 15;
            return device;
        }
    }
    device.format = candidate;
    // 0x4895d3 and 0x4895dd validate the combined channel count.
    const unsigned mixer_error = channels == 0 ? 5 : channels > 64 ? 7 : 0;
    if (direct && open_direct(*direct, device, mixer_error)) return device;
    if (request && !request(candidate, WaveOperation::open)) {
        device.error = 12;
        return device;
    }
    commit_format(device);
    // 0x486e20 saves 5 in ESI. 0x486ed3 returns it even for mixer error 7.
    device.error = mixer_error ? 5 : 0;
    device.buffer_size = candidate.bytes_per_second;
    if (mixer_error && request) {
        request(candidate, WaveOperation::reset);
        request(candidate, WaveOperation::close);
    }
    return device;
}

WaveOutput::WaveOutput(const std::filesystem::path& app, AudioOptions options, const XmModule* song, bool start)
    : WaveOutput(app, options, select_wave_device(options), song, start) {}

WaveOutput::WaveOutput(const std::filesystem::path& app, AudioOptions options, const WaveDevice& device,
                       const XmModule* song, bool start)
    : effects(app, options.rate, device.rate, device.mode), stride(device.format.stride),
      ring(device.buffer_size, !device.direct && device.format.bits == 8 ? 128 : 0),
      music_cursor(0), effects_cursor(0), direct(device.direct),
      latency_bytes(device.format.bytes_per_second * 250 / 1000) {
    if (device.error || !stride || ring.empty())
        throw std::runtime_error("Wave device unavailable at 0x486ed5");
    music_cursor = effects_cursor = latency_bytes % ring.size();
    // The first waveOut callback reaches 0x4882bf. Until then the
    // eight effect masters remain zero from 0x4894ee or retain the
    // previous device values restored by MusicPlayback::open_wave.
    for (auto& voice : effects.voices) voice.channel.master = 0;
    if (song) {
        // 0x4896f2 restores music level 128, then 0x40e6c4 sets the
        // configured value and 0x40e6d2 writes the current byte again.
        tracker.emplace(app, *song, effects.rate, start, device.mode);
        auto& ramp = tracker->volumes.ramps[0];
        if (start) ramp.set(options.music, 0);
        ramp.current = options.music;
        effects.tick_size = effects.rate * 5 / 250;
        tracker->tick_size = effects.tick_size;
        return;
    }
    // 0x414ca8 writes the current bytes before the music setter.
    volumes.ramps[0].current = options.music;
    volumes.ramps[1].current = options.sound;
    volumes.ramps[0].set(options.music, 0);
}

// 0x46f5d0. The waveOut buffer and format tables are replaced, but
// 0x489623 only clears the device flag. Playback, active voices, ramps,
// ticks and the remainder of the current tick survive the close.
void WaveOutput::reopen(const std::filesystem::path& app, AudioOptions options) {
    if (direct) throw std::runtime_error("Unported DirectSound reopen at 0x486eda");
    const auto device = select_wave_device(options);
    if (device.error || !device.format.stride || !device.buffer_size)
        throw std::runtime_error("Wave device unavailable at 0x486ed5");
    stride = device.format.stride;
    ring.assign(device.buffer_size, device.format.bits == 8 ? 128 : 0);
    latency_bytes = device.format.bytes_per_second * 250 / 1000;
    music_cursor = effects_cursor = latency_bytes % ring.size();
    effects.rate = device.rate;
    effects.tables = MixerTables(app, device.mode);
    if (tracker) {
        tracker->tables = effects.tables;
        tracker->rate = device.rate;
        tracker->tick_size = effects.tick_size = std::uint16_t(device.rate * 5 / (2 * tracker->tempo));
    } else {
        effects.tick_size = std::uint16_t(device.rate * 60 / (48 * 120));
    }
}

void WaveOutput::advance_music(std::span<std::uint8_t> buffer) {
    if (tracker) {
        auto pcm = tracker->render(buffer.size() / stride, (effects.tables.format & 1) ?
                                   XmTracker::Mixer::mmx : XmTracker::Mixer::scalar, effects.voices);
        std::copy(pcm.begin(), pcm.end(), buffer.begin());
        tick = tracker->ticks;
        tick_left = tracker->tick_left;
        if (tracker->tick_size) effects.tick_size = tracker->tick_size;
        return;
    }
    // 0x48848a with no module, channel commands, instruments or streams.
    auto next_tick = [&] {
        ++tick;
        for (unsigned i = 0; i < effects.voices.size(); ++i)
            volumes.channels[i].group = effects.voices[i].channel.group;
        volumes.advance();
        for (unsigned i = 0; i < effects.voices.size(); ++i)
            effects.voices[i].channel.master = volumes.channels[i].master;
        return effects.tick_size;
    };
    const auto render = (effects.tables.format & 1) ? render_music_mmx : render_music_scalar;
    auto pcm = render(effects.tables, {}, tick_left, buffer.size() / stride, next_tick, effects.voices);
    std::copy(pcm.begin(), pcm.end(), buffer.begin());
}

void WaveOutput::update(std::uint32_t position) {
    const std::uint32_t bytes = ring.size();
    const auto margin = (bytes << 11) / 11025;
    const auto alignment = ~(stride - 1);
    position &= alignment;
    // 0x486578 subtracts in EAX before unsigned division, even on underflow.
    const auto music = (position - margin) % bytes;
    const auto sound = (((position + margin) % bytes + bytes * 250 / 1000) % bytes) & alignment;
    mix_to(music, sound, {});
}

void WaveOutput::mix_to(unsigned music, unsigned sound, std::span<std::uint8_t> buffer) {
    const auto alignment = ~(stride - 1);
    auto write = [&](auto& cursor, unsigned end, auto render) {
        auto part = [&](unsigned stop) {
            render(std::span(ring).subspan(cursor, (stop - cursor) & alignment));
            if (!buffer.empty())
                std::copy(ring.begin() + cursor, ring.begin() + stop, buffer.begin() + cursor);
        };
        if (end < cursor) {
            part(ring.size());
            cursor = 0;
        }
        part(end);
        cursor = end;
    };
    write(music_cursor, music, [&](auto block) { advance_music(block); });
    write(effects_cursor, sound, [&](auto block) {
        const bool playing = tracker && tracker->player.playing;
        if (effects.tables.format & 1)
            render_effects_mmx(effects.tables, effects.voices, tick_left, effects.tick_size, playing, block);
        else
            render_effects_scalar(effects.tables, effects.voices, tick_left, effects.tick_size, playing, block);
    });
}

// 0x486294..0x4864f6. Only the lost-buffer result triggers a retry.
void WaveOutput::update_direct() {
    if (!direct || busy) return;
    busy = true;
    std::span<std::uint8_t> buffer;
    auto status = direct->lock(ring.size(), buffer);
    if (status == DirectAudio::Lock::lost) {
        direct->restore();
        direct->play_loop();
        status = direct->lock(ring.size(), buffer);
    }
    if (status == DirectAudio::Lock::ready) {
        if (buffer.size() < ring.size()) throw std::runtime_error("Short audio lock at 0x4862db");
        const auto [play, write] = direct->position();
        const auto mask = ~(stride - 1);
        const auto music = play & mask;
        const auto sound = (((write & mask) + latency_bytes) % ring.size()) & mask;
        if (music >= ring.size()) throw std::runtime_error("Invalid play cursor at 0x48636f");
        mix_to(music, sound, buffer);
        direct->unlock(buffer);
    }
    busy = false;
}

// 0x486f04..0x486f37, after the timer is stopped.
void WaveOutput::close_direct() {
    if (!direct) return;
    direct->stop();
    direct->release(DirectAudio::Resource::secondary);
    direct->release(DirectAudio::Resource::primary);
    direct->release(DirectAudio::Resource::device);
    direct = nullptr;
}
}
