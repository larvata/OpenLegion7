#pragma once
#include "wave_output.hpp"

namespace legion_sdl {
// Optional capture at the SDL boundary. Both callbacks run while the
// stream is locked. Normal playback leaves the observer null.
struct AudioObserver {
    virtual ~AudioObserver() = default;
    // Called between streams when the sound dialog replaces the device.
    virtual void reopened(const legion::WaveOutput&) {}
    virtual void submitted(std::span<const std::uint8_t> pcm) = 0;
    virtual void updated(const legion::WaveOutput&) = 0;
};
}
