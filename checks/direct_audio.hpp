#pragma once
#include "wave_output.hpp"
#include <stdexcept>

namespace {
struct ScriptedAudio : legion::DirectAudio {
    unsigned scenario, tick{}, locks{};
    legion::WaveOutput* output{};
    std::function<void(unsigned)> event;
    std::vector<std::uint8_t> buffer;
    ScriptedAudio(unsigned test, std::function<void(unsigned)> report)
        : scenario(test), event(report), buffer(32768, 0x77) {}

    bool create() override { event(1); return scenario != 1; }
    bool set_priority() override { event(2); return scenario != 2; }
    std::uint32_t capabilities() override { event(3); return scenario == 3 ? 32 : 0; }
    bool create_buffer(unsigned flags, unsigned bytes, const legion::WaveFormat* format) override {
        if (!format) {
            if (flags != 1 || bytes) throw std::runtime_error("Primary descriptor");
            event(4);
            return scenario != 4;
        }
        if (flags != 0x8000 || bytes != format->bytes_per_second)
            throw std::runtime_error("Secondary descriptor");
        event(6);
        return scenario != 6;
    }
    bool set_primary_format(const legion::WaveFormat&) override { event(5); return scenario != 5; }
    unsigned buffer_bytes(Resource) override { event(11); return buffer.size(); }
    bool play_loop() override { event(7); return scenario != 7; }
    void stop() override { event(12); }
    void release(Resource resource) override { event(20 + 4 * unsigned(resource)); }
    Lock lock(unsigned bytes, std::span<std::uint8_t>& out) override {
        event(14);
        if (bytes != buffer.size()) throw std::runtime_error("Secondary lock extent");
        if (!output->callback_busy()) throw std::runtime_error("Missing timer guard");
        if (!tick) output->update_direct();
        ++locks;
        if (tick == 3 || (tick == 1 && locks == 1)) return Lock::lost;
        if (tick == 2) return Lock::failed;
        out = buffer;
        return Lock::ready;
    }
    void restore() override { event(13); }
    Position position() override {
        event(15);
        const unsigned play = (29003 + 6500 * tick) & 32767;
        return {play, (play + 1503) & 32767};
    }
    void unlock(std::span<std::uint8_t> out) override {
        if (out.data() != buffer.data() || out.size() != buffer.size())
            throw std::runtime_error("Secondary unlock extent");
        event(16);
    }
};
}
