#pragma once
#include "audio_observer.hpp"
#include "music_playback.hpp"
#include "wait.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <exception>
#include <memory>
#include <span>
#include <stdexcept>
#include <vector>

namespace {
SDL_AudioSpec wave_spec(unsigned rate, unsigned mode) {
    return {(mode & 2) ? SDL_AUDIO_S16LE : SDL_AUDIO_U8, (mode & 1) ? 2 : 1, int(rate)};
}

using legion_sdl::AudioObserver;

class AudioStream {
    std::unique_ptr<legion::MusicPlayback> owned;
    legion::MusicPlayback& sound;
    AudioObserver* observer{};
    std::exception_ptr error;
    std::unique_ptr<SDL_AudioStream, decltype(&SDL_DestroyAudioStream)> stream{nullptr, SDL_DestroyAudioStream};
    bool scripted;
    unsigned rate{}, stride{};
    std::uint64_t elapsed{}, next = sound.period_ms, origin{};

    static void SDLCALL supply(void* data, SDL_AudioStream* stream, int needed, int) noexcept {
        auto& self = *static_cast<AudioStream*>(data);
        if (self.error || needed <= 0) return;
        try {
            auto pcm = self.sound.render((unsigned(needed) + self.stride - 1) / self.stride);
            if (!SDL_PutAudioStreamData(stream, pcm.data(), int(pcm.size())))
                throw std::runtime_error(SDL_GetError());
            if (self.observer) self.observer->submitted(pcm);
        } catch (...) {
            self.error = std::current_exception();
        }
    }

    template<class F>
    void locked(F action) {
        if (!SDL_LockAudioStream(stream.get())) throw std::runtime_error(SDL_GetError());
        struct Guard {
            SDL_AudioStream* stream;
            ~Guard() { SDL_UnlockAudioStream(stream); }
        } guard{stream.get()};
        if (error) std::rethrow_exception(error);
        action();
    }

    void transition(void (legion::MusicPlayback::*action)()) {
        locked([&] { (sound.*action)(); });
    }

    void wait(unsigned ms) {
        if (scripted) { advance(ms); return; }
        const auto end = SDL_GetTicks() + ms;
        while (stream && SDL_GetTicks() < end) {
            advance(0);
            legion_sdl::responsive_wait(1);
        }
        if (stream) advance(0);
        else legion_sdl::responsive_wait(ms);
    }

    void open() {
        elapsed = 0;
        next = sound.period_ms;
        rate = sound.output().effects.rate;
        stride = sound.output().stride;
        auto spec = wave_spec(rate, sound.output().effects.tables.format);
        if (scripted) {
            stream.reset(SDL_CreateAudioStream(&spec, &spec));
            if (!stream || !SDL_SetAudioStreamGetCallback(stream.get(), supply, this))
                throw std::runtime_error(SDL_GetError());
        } else {
            if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO))
                throw std::runtime_error(SDL_GetError());
            stream.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, supply, this));
            origin = SDL_GetTicks();
            if (!stream || !SDL_ResumeAudioStreamDevice(stream.get()))
                throw std::runtime_error(SDL_GetError());
        }
    }

    void stop_and_close() {
        transition(&legion::MusicPlayback::stop);
        wait(sound.stop_ms);
        stream.reset();
        if (error) std::rethrow_exception(error);
        sound.close();
        wait(sound.close_ms);
        sound.unload();
    }

public:
    using Screen = legion::MusicPlayback::Screen;
    AudioStream(const char* app, std::optional<std::string_view> stem, bool smoke,
                Screen screen = Screen::menu)
        : owned(stem ? std::make_unique<legion::MusicPlayback>(app, *stem)
                     : std::make_unique<legion::MusicPlayback>(app, screen)),
          sound(*owned), scripted(smoke) {
        if (!sound.active()) return;
        open();
    }

    AudioStream(legion::MusicPlayback& playback, bool smoke, AudioObserver* capture = nullptr)
        : sound(playback), observer(capture), scripted(smoke) {
        if (!sound.active()) return;
        open();
    }

    void enter_menu(const char* app) {
        if (stream) {
            stop_and_close();
            sound.open_menu(app);
            if (sound.active()) open();
        }
        wait(sound.menu_ms);
    }

    // 0x4864f7 polls the device at wall-clock intervals. A scripted
    // stream is pulled here and returns the frames delivered by SDL.
    // An open playback device pulls from supply on its own thread.
    std::vector<std::uint8_t> advance(unsigned ms) {
        std::vector<std::uint8_t> pcm;
        if (!stream) return pcm;
        const auto end = scripted ? elapsed + ms : SDL_GetTicks() - origin;
        while (elapsed < end) {
            const auto until = std::min(end, next);
            if (scripted) {
                auto frames = until * rate / 1000 - elapsed * rate / 1000;
                const auto offset = pcm.size();
                const auto bytes = stride * frames;
                pcm.resize(offset + bytes);
                const int count = SDL_GetAudioStreamData(stream.get(), pcm.data() + offset, int(bytes));
                if (error) std::rethrow_exception(error);
                if (count != int(bytes)) throw std::runtime_error("Short audio stream read");
            }
            elapsed = until;
            if (elapsed == next) {
                locked([&] {
                    sound.timer();
                    if (observer) observer->updated(sound.output());
                });
                next += sound.period_ms;
            }
        }
        return pcm;
    }

    void click() {
        if (stream) transition(&legion::MusicPlayback::menu_click);
    }

    void centered_click() {
        if (stream) transition(&legion::MusicPlayback::centered_click);
    }

    void ramp(std::uint8_t level, std::uint8_t speed) {
        if (stream) locked([&] { sound.music_level().set(level, speed); });
    }

    void volume(unsigned index, std::uint8_t level) {
        if (stream) locked([&] { sound.set_volume(index, level); });
    }

    void reopen(const std::filesystem::path& app, const legion::AudioOptions& settings) {
        if (!stream) return;
        advance(0);
        stream.reset();
        if (error) std::rethrow_exception(error);
        sound.reopen(app, settings);
        if (observer) observer->reopened(sound.output());
        open();
    }

    void delay(unsigned ms) { wait(ms); }
    void fade() { if (stream) transition(&legion::MusicPlayback::fade); }
    void stop() { if (stream) transition(&legion::MusicPlayback::stop); }
    void close() { if (stream) stop_and_close(); }

    void finish() {
        if (!stream) return;
        transition(&legion::MusicPlayback::fade);
        wait(sound.fade_ms);
        stop_and_close();
    }
};
}
