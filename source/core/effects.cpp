#include "effects.hpp"
#include <algorithm>
#include <stdexcept>

namespace legion {
unsigned mixer_rate(unsigned requested) {
    unsigned rate = 88200;
    if (requested < 4000 || requested > 48000)
        throw std::runtime_error("Unsupported rate at 0x4893cf");
    while (requested < rate - rate / 4) rate >>= 1; // 0x486a88
    return rate;
}

Effects::Effects(const std::filesystem::path& app, unsigned requested)
    : Effects(app, requested, mixer_rate(requested), 3) {}

Effects::Effects(const std::filesystem::path& app, unsigned requested, unsigned selected, std::uint8_t mode)
    : tables(app, mode), rate(selected) {
    // 0x4893b0 leaves the prior tick size intact on a rate below 4000.
    tick_size = (rate < 4000 ? requested : rate) * 60 / (48 * 120);
    MixerVolumes volumes{};
    volumes.advance();
    for (unsigned i = 0; i < voices.size(); ++i) {
        voices[i].channel.master = volumes.channels[i].master;
        voices[i].channel.mask2 = 255;
    }
}

// 0x46f780 with sound enabled and channel base 1, then 0x489a5b.
void Effects::play(const Sample& sample, unsigned tick, unsigned channel,
                   std::uint8_t level, std::uint32_t frequency, std::uint8_t pan) {
    if (sample.pcm.empty()) return;
    MixerVoice* selected = nullptr;
    if (channel && channel <= 7) selected = &voices[channel - 1];
    else {
        unsigned oldest = 0xfffffffe;
        for (auto& voice : voices) {
            if (!voice.channel.mask1) {
                selected = &voice;
                break;
            }
            if (voice.channel.group < oldest) {
                oldest = voice.channel.group;
                selected = &voice;
            }
        }
    }
    if (!selected) return;
    if (frequency == 0xffffffff) frequency = sample.rate();
    if (level == 255) level = sample.header[0x25];
    if (pan == 255) pan = sample.header[0x24];
    auto& c = selected->channel;
    c.group = tick;
    c.whole = frequency / rate;
    c.fraction = ((frequency % rate) << 8) / rate;
    c.pan = std::int8_t(pan) > 64 ? 64 : pan;
    c.level = std::min<unsigned>(64, level);
    c.flags = sample.header[0x26];
    c.gain1 = c.gain2 = 64;
    c.envelope = 32;
    selected->samples = sample.pcm;
    selected->loop = sample.loop_start();
    selected->end = sample.length();
    selected->cursor = selected->phase = 0;
    c.mask1 = 255;
}

// 0x40d5cb through 0x40d601
void Effects::menu_click(const Sample& sample, unsigned tick) {
    play(sample, tick, 0, 64, 22000, 0);
    play(sample, tick, 0, 64, 21200, 64);
}

std::vector<std::uint8_t> Effects::render(unsigned frames) {
    const unsigned stride = (1 + (tables.format & 1)) * ((tables.format & 2) ? 2 : 1);
    std::vector<std::uint8_t> pcm(std::size_t(frames) * stride);
    if (tables.format & 1) render_effects_mmx(tables, voices, 0, tick_size, false, pcm);
    else render_effects_scalar(tables, voices, 0, tick_size, false, pcm);
    return pcm;
}
}
