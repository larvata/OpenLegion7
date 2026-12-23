#include "../source/sdl3/audio_stream.hpp"
#include "soundtrack_trace.hpp"
#include "reference.hpp"
#include "ws1.hpp"
#include <iomanip>
#include <iostream>

namespace {
// Same record layout as checks/wave_callbacks.inc. Position counts
// whole frames handed to SDL before this invocation of 0x4864f7.
struct Capture final : AudioObserver {
    unsigned position{};
    std::vector<std::uint8_t> block;
    std::vector<legion::Record<32>> rows;
    void submitted(std::span<const std::uint8_t> pcm) override {
        block.insert(block.end(), pcm.begin(), pcm.end());
    }
    void updated(const legion::WaveOutput& wave) override {
        position += unsigned(block.size());
        auto& row = rows.emplace_back();
        row.set32(0, position);
        row.set32(4, checksum(block, wave.stride));
        row.set32(8, wave.effects_cursor);
        row.set32(12, wave.music_cursor);
        row.set16(16, wave.tick_left);
        row.set16(18, wave.effects.tick_size);
        row.set32(20, wave.tick);
        auto ramp = wave.tracker->volumes.ramps[0];
        row.bytes[24] = ramp.current;
        row.bytes[25] = ramp.step;
        row.bytes[26] = ramp.target;
        row.bytes[27] = wave.tracker->player.playing;
        row.set32(28, checksum(wave.ring, wave.stride));
        block.clear();
    }
};

constexpr auto stem = "anim01c";
unsigned intervals(const char* app) {
    return legion::Ws1(app, stem, legion::Ws1::Mode::cinematic).length() * 4 / 5;
}
}

// Capture under the real SDL device callback. The Python driver next
// runs the original at these same positions, including any repeated ones.
int observe_audio_device(const char* app) {
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    const auto count = intervals(app);
    legion::MusicPlayback audio(app, stem);
    if (!audio.active()) throw std::runtime_error("Device comparison requires sound");
    Capture capture;
    {
        AudioStream stream(audio, false, &capture);
        const auto deadline = SDL_GetTicks() + 60000;
        auto until = [&](unsigned target) {
            while (capture.rows.size() < target) {
                if (SDL_GetTicks() > deadline) throw std::runtime_error("SDL device stalled");
                SDL_Delay(1);
                stream.advance(0);
            }
            if (capture.rows.size() != target) throw std::runtime_error("Missed SDL transition boundary");
        };
        until(count);
        stream.fade();
        until(count + 8);
        stream.stop();
        until(count + 16);
    }
    if (capture.position < audio.output().ring.size())
        throw std::runtime_error("SDL did not consume a full ring");
    std::cout << std::hex << std::setfill('0');
    for (const auto& row : capture.rows) {
        for (auto b : row.bytes) std::cout << std::setw(2) << unsigned(b);
        std::cout << '\n';
    }
    return 0;
}

int verify_device_audio(const char* reference, const char* app) {
    Reference input(reference);
    legion::MusicPlayback audio(app, stem);
    const auto count = intervals(app);
    std::vector<legion::Record<32>> rows(count + 16);
    for (auto& row : rows) input.read(row.bytes);
    Trace trace{input.stream(), stem, audio, false};
    for (unsigned i = 0; i < rows.size(); ++i) {
        if (i == count) {
            audio.fade();
            trace.check(audio.fade_ms, 4, "fade duration");
        }
        if (i == count + 8) {
            audio.stop();
            trace.check(audio.stop_ms, 4, "stop duration");
        }
        // Check the live observation, then replay that exact device
        // interval through the portable implementation independently.
        auto offset = input.stream().tellg();
        input.bytes(rows[i].bytes, "device timer " + std::to_string(i + 1));
        input.stream().seekg(offset);
        const auto bytes = rows[i].u32(0);
        const auto stride = audio.output().stride;
        if (bytes % stride || bytes / stride < trace.position ||
            bytes / stride - trace.position > 8 * audio.output().effects.rate)
            throw std::runtime_error("Invalid SDL device position");
        auto pcm = audio.render(bytes / stride - trace.position);
        audio.timer();
        trace.interval(pcm);
    }
    audio.close();
    trace.check(audio.close_ms, 4, "close duration");
    audio.unload();
    trace.check(audio.active(), 1, "device active");
    trace.check(audio.playing(), 1, "playing");
    trace.check(audio.loaded(), 2, "loaded");
    trace.check(audio.channels(), 1, "channels");
    input.finish();
    std::cout << "Matched " << rows.size() << " device callbacks over "
              << rows.back().u32(0) << " PCM bytes\n";
    return 0;
}
