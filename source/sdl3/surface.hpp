#pragma once
#include "sprite.hpp"
#include <SDL3/SDL.h>
#include <memory>
#include <stdexcept>

namespace legion_sdl {
inline void present(SDL_Window* window, const legion::Frame& frame, bool readback) {
    auto* surface = SDL_GetWindowSurface(window);
    if (!surface) throw std::runtime_error(SDL_GetError());
    if (surface->w != 640 || surface->h != 480)
        throw std::runtime_error("Expected a 640x480 window surface");
    if (!SDL_ConvertPixels(640, 480, SDL_PIXELFORMAT_RGB565, frame.data(), 1280,
                           surface->format, surface->pixels, surface->pitch) || !SDL_UpdateWindowSurface(window))
        throw std::runtime_error(SDL_GetError());
    if (readback) {
        auto actual = std::make_unique<legion::Frame>();
        surface = SDL_GetWindowSurface(window);
        if (!surface || !SDL_ConvertPixels(640, 480, surface->format, surface->pixels, surface->pitch,
                                           SDL_PIXELFORMAT_RGB565, actual->data(), 1280))
            throw std::runtime_error(SDL_GetError());
        if (*actual != frame) throw std::runtime_error("Window surface differs from frame");
    }
}
}
