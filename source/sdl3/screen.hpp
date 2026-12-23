#pragma once
#include "sprite.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>

namespace legion_sdl {
// Scale the finished 640x480 frame to a window of any size. The game
// never sees the window size: mouse positions are mapped back first.
class Screen {
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> target;
    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> picture{nullptr, SDL_DestroyTexture};

    static void check(bool result) {
        if (!result) throw std::runtime_error(SDL_GetError());
    }

    void compose() {
        check(SDL_SetRenderDrawColor(target.get(), 0, 0, 0, 255));
        check(SDL_RenderClear(target.get()));
        check(SDL_RenderTexture(target.get(), picture.get(), nullptr, nullptr));
    }

    // The OS runs its own loop while the user drags an edge, so repaint
    // the last frame from the event itself.
    static bool SDLCALL repaint(void* data, SDL_Event* event) {
        auto& self = *static_cast<Screen*>(data);
        if (event->type == SDL_EVENT_WINDOW_EXPOSED && SDL_IsMainThread() &&
            event->window.windowID == SDL_GetWindowID(SDL_GetRenderWindow(self.target.get()))) {
            SDL_RenderClear(self.target.get());
            SDL_RenderTexture(self.target.get(), self.picture.get(), nullptr, nullptr);
            SDL_RenderPresent(self.target.get());
        }
        return true;
    }

public:
    static constexpr SDL_WindowFlags window_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;

    explicit Screen(SDL_Window* window) : target(SDL_CreateRenderer(window, nullptr), SDL_DestroyRenderer) {
        check(target != nullptr);
        check(SDL_SetRenderLogicalPresentation(target.get(), 640, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX));
        picture.reset(SDL_CreateTexture(target.get(), SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, 640, 480));
        check(picture != nullptr);
#if SDL_VERSION_ATLEAST(3, 4, 0)
        check(SDL_SetTextureScaleMode(picture.get(), SDL_SCALEMODE_PIXELART));
#else
        check(SDL_SetTextureScaleMode(picture.get(), SDL_SCALEMODE_LINEAR));
#endif
        // A streaming texture starts undefined, and an expose can come first.
        const auto black = std::make_unique<legion::Frame>();
        check(SDL_UpdateTexture(picture.get(), nullptr, black->data(), 1280));
        check(SDL_AddEventWatch(repaint, this));
    }
    ~Screen() { SDL_RemoveEventWatch(repaint, this); }
    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;

    // Compose without showing, so a test can read the pixels back.
    void draw(const legion::Frame& frame) {
        check(SDL_UpdateTexture(picture.get(), nullptr, frame.data(), 1280));
        compose();
    }
    void present(const legion::Frame& frame) {
        draw(frame);
        check(SDL_RenderPresent(target.get()));
    }

    // Window coordinates to game pixels. The black bars map to the edge.
    std::pair<float, float> position(float x, float y) const {
        check(SDL_RenderCoordinatesFromWindow(target.get(), x, y, &x, &y));
        return {std::clamp(x, 0.f, 639.f), std::clamp(y, 0.f, 479.f)};
    }
    SDL_Renderer* renderer() const { return target.get(); }
};
}
