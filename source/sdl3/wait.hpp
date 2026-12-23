#pragma once
#include <SDL3/SDL.h>
#include <algorithm>

namespace legion_sdl {
// Keep the original Sleep duration, but let the OS deliver window
// events so a long wait does not look like a hang. Pumping leaves the
// events in the SDL queue for the game's next poll. Main thread only.
inline void responsive_wait(Uint32 ms) {
    const auto end = SDL_GetTicksNS() + SDL_MS_TO_NS(Uint64(ms));
    SDL_PumpEvents();
    for (auto now = SDL_GetTicksNS(); now < end; now = SDL_GetTicksNS()) {
        SDL_DelayNS(std::min<Uint64>(end - now, SDL_MS_TO_NS(10)));
        SDL_PumpEvents();
    }
}
}
