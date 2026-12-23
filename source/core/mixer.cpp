#include "mixer.hpp"
#include <algorithm>
#include <type_traits>
#include "files.hpp"
#include <fstream>
#include <stdexcept>

namespace legion {
// 0x489d51 and 0x489da0. An equal target leaves an in-flight ramp alone.
unsigned VolumeRamp::set(std::uint8_t level, std::uint8_t speed) {
    if (level > 128) return 16;
    if (level != current) {
        target = level;
        step = level > current ? speed : -speed;
        if (!speed) current = level;
    }
    return 0;
}

void VolumeRamp::advance() {
    const std::uint8_t remaining = target - current;
    if (target >= current ? remaining < step : std::int8_t(remaining) > std::int8_t(step))
        step = remaining;
    current += step;
}

// 0x4882bf. The group selector is a full dword at channel offset 0x4c.
void MixerVolumes::advance() {
    for (auto& ramp : ramps) ramp.advance();
    for (auto& channel : channels) channel.master = ramps[channel.group != 0].current >> 1;
}

// 0x4886b6. Read the two constants tables at 0x4c7a5a and 0x4c7aec.
MixerTables::MixerTables(const std::filesystem::path& app, std::uint8_t mode) : format(mode) {
    std::ifstream exe(find_file(app, "legion.exe"), std::ios::binary);
    std::array<std::uint8_t, 146 + 17> data{};
    exe.seekg(0xc565a);
    if (!exe.read(reinterpret_cast<char*>(data.data()), data.size()))
        throw std::runtime_error("Missing mixer tables in legion.exe");
    for (unsigned row = 0; row < 65; ++row) {
        unsigned word = data[2 * row] | data[2 * row + 1] << 8;
        unsigned mantissa = 256 + ((word >> 4) & 255);
        int scale = word == 0x400 ? 0 : (mantissa << (word >> 12)) >> 7;
        for (int i = 0; i < 256; ++i) {
            high[row * 256 + i] = std::int8_t(i) * scale;
            low[row * 256 + i] = (i * scale) >> 8;
        }
    }
    // ADC AX,0x8000 carries into the next iteration's low byte.
    unsigned value = (format ^ 128) & 128, carry = 0;
    for (unsigned i = 0; i < clip.size(); ++i) {
        if (i >= 0xf00 && i < 0x1100) {
            value = (value & 65535) + 0x8000 + carry;
            carry = value >> 16;
        }
        clip[i] = value;
    }
    for (unsigned i = 0; i < 4096; ++i) {
        // LOOP decrements ECX after the lookup, including on column zero.
        int coefficient = std::int8_t(data[146 + 16 - ((4096 - i) >> 8)]);
        int part = (std::int8_t(i) * coefficient) >> 6;
        interpolation[2 * i] = part;
        interpolation[2 * i + 1] = i - part;
    }
}

// 0x488a13 and 0x488d02 up to the indirect sample mixing call.
std::optional<MixDispatch> MixerTables::dispatch(const MixerChannel& c, bool envelope) const {
    auto level = c.level & c.mask1 & c.mask2;
    if (!level) return std::nullopt;
    auto apply = [&](unsigned gain, std::uint8_t sample) {
        // 0x488a33 uses the full byte as a row, even beyond the high table.
        unsigned index = gain * 256 + sample;
        if (index < high.size()) return std::uint8_t(high[index] >> 16);
        index -= high.size();
        if (index < low.size()) return std::uint8_t(low[index] >> 16);
        unsigned offset = (index - low.size()) * 4 + 2;
        if (offset < clip.size()) return clip[offset];
        offset -= clip.size();
        if (offset < interpolation.size()) return interpolation[offset];
        offset -= interpolation.size();
        if (offset >= adjacent.size()) throw std::runtime_error("Unknown gain lookup at 0x488a3d");
        return adjacent[offset];
    };
    auto gain = apply(apply(apply(c.master, level), c.gain1), c.gain2);
    std::uint8_t pan = c.pan & 127;
    if (envelope) {
        int depth = 2 * (pan < 32 ? pan : 64 - pan);
        pan = (pan + apply(std::uint8_t(depth), c.envelope - 32)) & 127;
    }
    std::uint8_t right = (pan * gain) >> 6;
    std::uint8_t left = gain - right;
    std::uint8_t flags = ((c.flags >> 2) & 1) | ((c.pan >> 5) & 4);
    if ((format & 4) && !c.whole && c.fraction <= 181) flags |= 2;
    return MixDispatch{flags, left, right, std::int8_t(left - right) * 1024};
}

namespace {
std::int16_t saturate(int n) {
    return static_cast<std::int16_t>(std::clamp(n, -32768, 32767));
}
}

// 0x4921a0. ESI is a sample index, DH the initial phase, EBP:DL the step.
void mix_stereo_mmx(std::span<StereoFrame> buffer, unsigned start, unsigned count,
                    std::span<const std::uint8_t> source, std::uint8_t phase,
                    std::uint16_t increment, MixDispatch dispatch) {
    if (start > buffer.size() || count > buffer.size() - start)
        throw std::runtime_error("Stereo mix outside accumulator");
    const bool wide = dispatch.flags & 1;
    const bool interpolate = dispatch.flags & 2;
    const int left = saturate(std::int8_t(dispatch.left) * 512);
    const int right = saturate(std::int8_t((dispatch.flags & 4) ? -dispatch.right : dispatch.right) * 512);
    auto sample = [&](unsigned index) {
        if (index >= source.size() / (wide ? 2 : 1))
            throw std::runtime_error("Missing mixer sample");
        if (wide) return int(std::int16_t(source[2 * index] | source[2 * index + 1] << 8));
        return std::int8_t(source[index]) * 256;
    };
    const unsigned lead = start & 1;
    const unsigned paired_end = count > lead ? lead + ((count - lead) & ~7u) : lead;
    unsigned position = phase;
    for (unsigned i = 0; i < count; ++i, position += increment) {
        int current = sample(position >> 8);
        // The first AH load retains the dispatch flags in AL.
        if (!wide && !i) current += dispatch.flags;
        int weight = 32767, next_weight = 0;
        if (interpolate) {
            next_weight = (position & 255) << 7;
            weight = 32640 - next_weight;
            // 0x4921bc retains bit 7 from the first SHR in the second lane.
            if (i < paired_end && ((start + i) & 1) && i >= lead && (phase & 1)) weight += 64;
        }
        int sum = current * weight;
        if (next_weight) sum += sample((position >> 8) + 1) * next_weight;
        const int value = saturate(sum >> 15);
        auto& out = buffer[start + i];
        out.left = saturate(out.left + ((value * left) >> 16));
        out.right = saturate(out.right + ((value * right) >> 16));
    }
}

// 0x488e5a -> 0x49271c. Only the byte path toggles the sign bit.
std::vector<std::uint8_t> convert_stereo_mmx(std::span<const StereoFrame> frames,
                                             std::uint8_t output) {
    std::vector<std::uint8_t> bytes;
    bytes.reserve(frames.size() * ((output & 2) ? 4 : 2));
    for (auto frame : frames) {
        for (std::uint16_t value : {frame.left, frame.right}) {
            if (output & 2) bytes.push_back(value & 255);
            bytes.push_back((value >> 8) ^ ((output & 2) ? 0 : output & 128));
        }
    }
    return bytes;
}
// Indexed dword read from the table arena. The low table starts at row 65.
std::int32_t MixerTables::scalar_entry(int row, std::uint8_t sample) const {
    int index = row * 256 + sample;
    if (index >= 0 && index < 65 * 256) return high[index];
    if (index >= 65 * 256 && index < 130 * 256) return low[index - 65 * 256];
    auto read = [](std::span<const std::uint8_t> bytes, std::size_t offset) -> std::int32_t {
        if (offset > bytes.size() || bytes.size() - offset < 4)
            throw std::runtime_error("Unknown scalar gain memory at 0x491101");
        return bytes[offset] | bytes[offset+1] << 8 | bytes[offset+2] << 16 |
               std::uint32_t(bytes[offset+3]) << 24;
    };
    if (index < 0) {
        const auto distance = std::size_t(-index) * 4;
        if (distance > preceding.size()) throw std::runtime_error("Unknown scalar gain memory at 0x491101");
        return read(preceding, preceding.size() - distance);
    }
    unsigned offset = (index - 130 * 256) * 4;
    if (offset < clip.size()) return read(clip, offset);
    offset -= clip.size();
    if (offset < interpolation.size()) return read(interpolation, offset);
    return read(adjacent, offset - interpolation.size());
}

// 0x490d90 and 0x4910c2, installed by 0x491cb5. Scalar mixing
// accumulates modulo 2^32 and defers clipping until conversion.
void mix_scalar(const MixerTables& tables, std::span<std::uint32_t> buffer,
                unsigned start, unsigned count, std::span<const std::uint8_t> source,
                std::uint8_t phase, std::uint16_t increment, MixDispatch dispatch) {
    const bool stereo = tables.format & 1;
    const unsigned channels = stereo ? 2 : 1;
    if (start > buffer.size() / channels || count > buffer.size() / channels - start)
        throw std::runtime_error("Scalar mix outside accumulator");
    const bool wide = dispatch.flags & 1;
    const bool interpolate = !wide && (dispatch.flags & 2);
    // ECX holds the sign-extended difference, BH the unsigned right row.
    const int left = stereo ? dispatch.right + std::int8_t(dispatch.left - dispatch.right)
                            : (dispatch.left + dispatch.right) >> 1;
    unsigned position = phase;
    for (unsigned i = 0; i < count; ++i, position += increment) {
        const auto index = (position >> 8) * (wide ? 2 : 1);
        if (index + (wide || interpolate) >= source.size())
            throw std::runtime_error("Missing scalar mixer sample");
        std::uint8_t sample = source[index + wide];
        if (interpolate) {
            const auto row = ((position >> 4) & 15) * 512;
            sample = tables.interpolation[row + 2 * sample]
                   + tables.interpolation[row + 2 * source[index + 1] + 1];
        }
        auto value = [&](int gain) -> std::uint32_t {
            std::uint32_t result = tables.scalar_entry(gain, sample);
            if (wide) result += tables.scalar_entry(gain + 65, source[index]);
            return result;
        };
        auto dest = (start + i) * channels;
        buffer[dest] += value(left);
        if (stereo) {
            auto right = value(dispatch.right);
            buffer[dest + 1] += (dispatch.flags & 4) ? -right : right;
        }
    }
}

// 0x488e5a -> 0x491b80. For words only AH comes from the clipping table.
std::vector<std::uint8_t> convert_scalar(const MixerTables& tables,
                                         std::span<const std::uint32_t> samples) {
    std::vector<std::uint8_t> pcm;
    pcm.reserve(samples.size() * ((tables.format & 2) ? 2 : 1));
    for (auto sample : samples) {
        if (tables.format & 2) pcm.push_back(sample >> 9);
        pcm.push_back(tables.clip.at(sample >> 16));
    }
    return pcm;
}

namespace {
// 0x488982–0x488b50. Segment length omits the phase and includes the end sample.
template<class Sample>
void mix_voice(const MixerTables& tables, MixerVoice& voice, std::vector<Sample>& block,
               unsigned dest, unsigned remaining, bool effects) {
    auto& c = voice.channel;
    const unsigned step = c.whole * 256u + c.fraction;
    const unsigned loop_size = voice.end - voice.loop;
    const unsigned limit = voice.end + ((c.flags & 16) ? loop_size : 0);
    if (bool(c.group) != effects) return;
    while (remaining && c.mask1) {
        if (voice.cursor > limit) throw std::runtime_error("Invalid mixer cursor at 0x4889c0");
        unsigned n = remaining;
        if (step) {
            const auto span = std::uint64_t(limit - voice.cursor) * 256 / step + 1;
            if (span < n) n = static_cast<unsigned>(span);
        }
        if (auto dispatch = tables.dispatch(c, !effects)) {
            const std::size_t offset = std::size_t(voice.cursor) * ((c.flags & 4) ? 2 : 1);
            if (offset > voice.samples.size()) throw std::runtime_error("Invalid mixer sample offset");
            if constexpr (std::is_same_v<Sample, StereoFrame>)
                mix_stereo_mmx(block, dest, n, voice.samples.subspan(offset), voice.phase, step, *dispatch);
            else
                mix_scalar(tables, block, dest, n, voice.samples.subspan(offset), voice.phase, step, *dispatch);
            dest += n;
        }
        remaining -= n;
        const unsigned advance = voice.phase + n * step;
        voice.cursor += advance >> 8;
        voice.phase = advance;
        if (voice.cursor < voice.end) continue;
        c.mask1 = 0;
        if (!(c.flags & 8)) break;
        unsigned over = voice.cursor - voice.end;
        if (c.flags & 16) {
            over += loop_size;
            if (over >= 2 * loop_size) over -= 2 * loop_size;
        }
        voice.cursor = voice.loop + over;
        c.mask1 = 255;
    }
}

template<class Sample>
std::vector<std::uint8_t> render_music(const MixerTables& tables,
    std::span<MixerVoice> voices, std::uint16_t& tick_left, std::uint16_t frames,
    const std::function<std::uint16_t()>& next_tick, std::span<MixerVoice> reserved) {
    if (!next_tick && frames > tick_left) throw std::runtime_error("Tracker tick at 0x48848a not ported");
    std::vector<std::uint8_t> output;
    while (frames) {
        const unsigned count = std::min<unsigned>(4096, frames);
        std::vector<Sample> block;
        if constexpr (std::is_same_v<Sample, StereoFrame>) block.resize(count);
        else block.assign(count * (1 + (tables.format & 1)), 0x10000000u);
        for (unsigned start = 0; start < count;) {
            if (!tick_left) tick_left = next_tick();
            if (!tick_left) throw std::runtime_error("Zero mixer tick at 0x48894a");
            auto n = std::min<unsigned>(count - start, tick_left);
            tick_left -= n;
            // 0x48892d adds the reserved count to the XM count.
            // The descending loop reaches the effect slots last. An
            // effect started at tick 0 passes the group test at 0x48898f.
            for (auto rows : {voices, reserved})
                for (auto i = rows.size(); i; --i)
                    mix_voice(tables, rows[i - 1], block, start, n, false);
            start += n;
        }
        std::vector<std::uint8_t> pcm;
        if constexpr (std::is_same_v<Sample, StereoFrame>) pcm = convert_stereo_mmx(block, tables.format);
        else pcm = convert_scalar(tables, block);
        output.insert(output.end(), pcm.begin(), pcm.end());
        frames -= count;
    }
    return output;
}
}

std::vector<std::uint8_t> render_music_mmx(const MixerTables& tables,
    std::span<MixerVoice> voices, std::uint16_t& tick_left, std::uint16_t frames,
    const std::function<std::uint16_t()>& next_tick, std::span<MixerVoice> reserved) {
    if (!(tables.format & 1)) throw std::runtime_error("MMX mixer requires stereo");
    return render_music<StereoFrame>(tables, voices, tick_left, frames, next_tick, reserved);
}

std::vector<std::uint8_t> render_music_scalar(const MixerTables& tables,
    std::span<MixerVoice> voices, std::uint16_t& tick_left, std::uint16_t frames,
    const std::function<std::uint16_t()>& next_tick, std::span<MixerVoice> reserved) {
    return render_music<std::uint32_t>(tables, voices, tick_left, frames, next_tick, reserved);
}

// 0x487116 computes the immediates for the MMX and scalar delay routines.
MixerDelay::MixerDelay(std::uint32_t rate, std::uint32_t feedback, std::uint32_t cutoff,
                         const std::array<DelayTap, 6>& taps) {
    if (!rate) throw std::runtime_error("Invalid mixer rate");
    for (unsigned i = 0; i < taps.size(); ++i) {
        offsets[i] = taps[i].milliseconds * rate / 1000;
        gains[i] = taps[i].percent * 64 / 100;
    }
    new_gain = cutoff * 128 / rate;
    old_gain = 64 - new_gain;
    feedback_gain = feedback * 64 / 100;
}

void StereoDelay::mix(StereoFrame& output, StereoFrame effects) {
    int sum = 0;
    for (unsigned i = 0; i < offsets.size(); ++i)
        sum += ring[(position - offsets[i]) & 32767] * std::uint8_t(gains[i]);
    const auto tapped = saturate(sum >> 6);
    previous = std::int16_t((previous * std::uint8_t(old_gain)
                           + tapped * std::uint8_t(new_gain)) >> 6);
    const auto left = saturate(effects.left + previous);
    output.left = saturate(output.left + left);
    output.right = saturate(output.right + saturate(effects.right + previous));
    ring[position] = std::int16_t((saturate(left + effects.right) * std::uint8_t(feedback_gain)) >> 6);
    position = (position + 1) & 32767;
}

// 0x492020 installs 0x4919ef. Each gain is a row of the two
// byte lookup tables. The history dword retains eight fractional bits.
void ScalarDelay::mix(const MixerTables& tables, std::span<std::uint32_t> output,
                      std::span<const std::uint32_t> effects) {
    auto scale = [&](std::int16_t value, unsigned gain) {
        if (gain > 64) throw std::runtime_error("Unported scalar delay gain at 0x492020");
        return tables.high[256 * gain + std::uint8_t(value >> 8)]
             + tables.low[256 * gain + std::uint8_t(value)];
    };
    int sum = 0;
    for (unsigned i = 0; i < offsets.size(); ++i)
        sum += scale(ring[(position - offsets[i]) & 32767], gains[i]);
    previous = scale(previous >> 8, old_gain) + scale(saturate(sum >> 8), new_gain);
    std::uint32_t feedback = previous;
    for (unsigned i = 0; i < output.size(); ++i) {
        output[i] += effects[i] + previous;
        feedback += effects[i];
    }
    ring[position] = scale(saturate(std::int32_t(feedback) >> 8), feedback_gain) >> 8;
    position = (position + 1) & 32767;
}

namespace {
template<class Sample>
void mix_effects(const MixerTables& tables, std::span<MixerVoice> voices,
                 std::vector<Sample>& destination, std::uint16_t tick_left,
                 std::uint16_t tick_size, unsigned count) {
    unsigned remaining = tick_left;
    for (unsigned start = 0; start < count;) {
        if (!remaining) remaining = tick_size;
        if (!remaining) throw std::runtime_error("Zero mixer tick at 0x488c28");
        unsigned n = std::min(remaining, count - start);
        for (auto i = voices.size(); i; --i)
            mix_voice(tables, voices[i - 1], destination, start, n, true);
        start += n;
        remaining -= n;
    }
}
}

// 0x488efa with optional scalar delay. The scalar import
// at 0x4890fd always subtracts 128 from byte PCM, even in signed mode.
void render_effects_scalar(const MixerTables& tables, std::span<MixerVoice> voices,
    std::uint16_t tick_left, std::uint16_t tick_size, bool music,
    std::span<std::uint8_t> pcm, ScalarDelay* delay) {
    const unsigned channels = 1 + (tables.format & 1);
    const bool words = tables.format & 2;
    const unsigned stride = channels * (words ? 2 : 1);
    if (pcm.size() % stride) throw std::runtime_error("Partial scalar audio frame");
    while (!pcm.empty()) {
        const unsigned count = std::min<std::size_t>(pcm.size() / stride, 2048);
        std::vector<std::uint32_t> block(count * channels, 0x10000000u);
        if (music) {
            unsigned pos = 0;
            for (auto& value : block) {
                int sample = pcm[pos++];
                if (words) value += std::int16_t(sample | pcm[pos++] << 8) * 512;
                else value += (sample - 128) * 131072;
            }
        }
        std::vector<std::uint32_t> secondary(delay ? block.size() : 0);
        mix_effects(tables, voices, delay ? secondary : block, tick_left, tick_size, count);
        if (delay) {
            for (unsigned i = 0; i < block.size(); i += channels)
                delay->mix(tables, std::span(block).subspan(i, channels),
                           std::span(secondary).subspan(i, channels));
        }
        auto bytes = convert_scalar(tables, block);
        std::copy(bytes.begin(), bytes.end(), pcm.begin());
        pcm = pcm.subspan(bytes.size());
    }
}

// 0x488efa, 0x488b8f. The effects pass restores the music tick at each block.
void render_effects_mmx(const MixerTables& tables, std::span<MixerVoice> voices,
    std::uint16_t tick_left, std::uint16_t tick_size, bool music,
    std::span<std::uint8_t> pcm, StereoDelay* delay) {
    if (!(tables.format & 1)) throw std::runtime_error("MMX mixer requires stereo");
    const unsigned stride = (tables.format & 2) ? 4 : 2;
    if (pcm.size() % stride) throw std::runtime_error("Partial stereo frame");
    while (!pcm.empty()) {
        const unsigned count = std::min<std::size_t>(pcm.size() / stride, 2048);
        std::vector<StereoFrame> block(count);
        if (music) {
            // 0x48900d always subtracts 128, even for signed byte output.
            unsigned pos = 0;
            auto read = [&]() {
                int lo = pcm[pos++];
                if (stride == 2) return std::int16_t((lo - 128) * 256);
                return std::int16_t(lo | pcm[pos++] << 8);
            };
            for (auto& frame : block) frame = {read(), read()};
        }
        std::vector<StereoFrame> secondary(delay ? count : 0);
        auto& destination = delay ? secondary : block;
        mix_effects(tables, voices, destination, tick_left, tick_size, count);
        if (delay)
            for (unsigned i = 0; i < count; ++i) delay->mix(block[i], secondary[i]);
        auto bytes = convert_stereo_mmx(block, tables.format);
        std::copy(bytes.begin(), bytes.end(), pcm.begin());
        pcm = pcm.subspan(bytes.size());
    }
}
}
