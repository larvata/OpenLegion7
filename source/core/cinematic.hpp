#pragma once
#include "ws1.hpp"

namespace legion {
// One poll follows one message pump. The caller presents only on draw.
class Cinematic {
public:
    enum class Action { wait, draw, skip, cancel };
    explicit Cinematic(std::uint32_t start) : previous(start) {}

    template<class Clock>
    Action poll(Ws1& clip, Frame& frame, bool pressed, Clock ticks) {
        // 0x40e6f6 and 0x40e72c test the input word at different times.
        const bool cancel = pressed && count > 4;
        if (waiting && cancel) return Action::cancel;
        auto now = ticks();
        const std::uint32_t delta = now - previous;
        elapsed += (delta & 0x80000000u) ? 0u - delta : delta;
        previous = now;
        if (cancel) return Action::cancel;
        waiting = static_cast<std::int32_t>(elapsed) < 100;
        if (waiting) return Action::wait;

        // 0x40e76d uses a strict threshold. Carry overshoot into the next poll.
        const bool late = elapsed > 150;
        more = late ? clip.skip() : clip.next(frame);
        elapsed -= 100;
        ++count;
        return late ? Action::skip : Action::draw;
    }

    bool playing() const { return more; }
    std::array<std::uint32_t, 3> state() const { return {more, elapsed, previous}; }

private:
    std::uint32_t previous, elapsed{}, count{};
    bool waiting{}, more{true};
};
}
