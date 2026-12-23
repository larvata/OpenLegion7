#include "transition_device.hpp"
#include "voice_records.hpp"
#include <iostream>

int verify_early_effect(const char* reference, const char* app) {
    Reference trace(reference);
    unsigned waits = 0;
    PlaybackClock playback{trace, waits, true};
    legion::MusicPlayback audio(app);
    Trace config{trace.stream(), "initial format", audio, false};
    const auto rate = config.read(4);
    const auto mode = config.read(4);
    audio.reopen(app, {64, 64, rate, mode, 1});
    playback.name = "mode " + std::to_string(mode);
    Device device(audio, playback);
    check_voices(trace, audio, "before start ");
    audio.menu_click();
    audio.play_handle(1, 3, 27, 4000, 9);
    device.ramp(120, 1);
    check_voices(trace, audio, "tick zero ");
    device.advance(125);
    check_voices(trace, audio, "first callback ");
    audio.menu_click();
    check_voices(trace, audio, "second click ");
    device.advance(875);
    check_voices(trace, audio, "last callback ");
    trace.finish();
    std::cout << "Compared 40 effect records in " << playback.name << ", " << playback.callbacks
              << " timers and " << playback.played << " played bytes across the first tick\n";
    return 0;
}
