#include "transition_device.hpp"
#include "voice_records.hpp"
#include <iostream>

int verify_effect_lifetime(const char* reference, const char* app) {
    Reference trace(reference);
    unsigned waits = 0;
    PlaybackClock playback{trace, waits, true};
    playback.name = "first menu";
    legion::MusicPlayback audio(app);
    std::optional<Device> device;
    device.emplace(audio, playback);
    device->advance(audio.menu_ms);
    check_voices(trace, audio, "first menu ");
    audio.menu_click();
    audio.play_handle(1, 3, 27, 4000, 9);
    check_voices(trace, audio, "before mixing ");
    device->advance(125);
    check_voices(trace, audio, "before stop ");
    device->close();
    device.reset();
    check_voices(trace, audio, "after unload ");

    playback.name = "second menu";
    audio.open_menu(app);
    device.emplace(audio, playback);
    device->advance(audio.menu_ms);
    check_voices(trace, audio, "after reload ");
    audio.menu_click();
    check_voices(trace, audio, "next click ");
    device->advance(4000);
    check_voices(trace, audio, "after release ");
    trace.finish();
    std::cout << "Compared 56 effect records, " << playback.callbacks << " timers and "
              << playback.played << " played bytes across a complete audio unload\n";
    return 0;
}
