#pragma once
#include "xm.hpp"

namespace legion {
struct XmEnvelope {
    std::uint16_t value{}, step{}, time{};
    std::uint8_t point{};
    void advance(const XmInstrument& instrument, bool pan, bool released);
};

struct XmChannel {
    std::uint8_t instrument = 128, sample{}, note = 127, command{}, parameter{};
    std::uint8_t offset{}, slide{}, vibrato{}, angle{};
    std::uint16_t period{}, base{}, target{}, fade{}, fraction{};
    std::uint32_t frequency{};
    XmEnvelope volume, pan;
};

struct XmTracker {
    // The loaded module owns the sample buffers for the lifetime of the tracker.
    XmTracker(const std::filesystem::path& app, const XmModule& module, unsigned rate, bool start = true,
              std::uint8_t mode = 3);
    enum class Mixer { mmx, scalar };
    std::vector<std::uint8_t> render(std::uint16_t frames, Mixer mixer = Mixer::mmx,
                                     std::span<MixerVoice> reserved = {});
    std::uint16_t advance();
    unsigned select_order(std::uint8_t requested);
    const std::vector<std::uint8_t>* current_pattern() const { return pattern; }

    const XmModule& module;
    unsigned rate;
    XmPlayback player;
    MixerTables tables;
    std::vector<MixerVoice> voices;
    std::vector<XmChannel> channels;
    MixerVolumes volumes{};
    std::uint32_t ticks{}, cursor{};
    std::uint16_t tick_left{}, tick_size{};
    std::uint8_t row = 255, row_mask{}, tempo = 125, speed = 6, order = 255;
    std::uint8_t field_4c7c19 = 1; // cleared by 0x4896d0
    std::uint8_t delay{}, last_row{}, countdown = 1, skip = 1;

private:
    std::array<std::uint16_t, 769> pitch{};
    std::array<std::uint16_t, 16> arpeggio{};
    std::array<std::uint16_t, 64> sine{};
    const std::vector<std::uint8_t>* pattern{};
    void read_row();
    void update_pitch(unsigned i);
    void trigger(unsigned i, bool delayed);
    void command(unsigned i);
    void set_tempo(std::uint8_t value);
};
}
