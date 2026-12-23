#pragma once
#include "audio_stream.hpp"
#include "front_startup.hpp"
#include <optional>

namespace {
// Keep device changes on the same path for the window and the
// scripted SDL stream. The observer runs under the existing lock.
inline void play_front_audio(legion::FrontStartup::Audio stage, legion::MusicPlayback& sound,
                             std::optional<AudioStream>& stream, const std::filesystem::path& app,
                             const legion::AudioOptions& options, bool scripted,
                             AudioObserver* observer = nullptr) {
    using Audio = legion::FrontStartup::Audio;
    auto close_device = [&] {
        stream.reset();
        if (sound.active()) sound.close();
    };
    switch (stage) {
    case Audio::initial_device:
    case Audio::reopen_device:
        close_device();
        sound.open_front_device(app, options, stage == Audio::initial_device);
        break;
    case Audio::intro:
        close_device();
        sound.music_level().set(0, 0); // 0x40e652
        sound.open_cinematic(app, "intro", options);
        break;
    case Audio::finish_intro: stream->finish(); stream.reset(); return;
    case Audio::title:
        close_device();
        sound.open_title(app);
        break;
    case Audio::menu:
        stream->close();
        stream.reset();
        sound.open_menu(app);
        break;
    case Audio::fade: stream->fade(); return;
    case Audio::close: stream->close(); stream.reset(); return;
    }
    stream.emplace(sound, scripted, observer);
}
}
