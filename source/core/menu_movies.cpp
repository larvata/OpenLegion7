#include "menu_movies.hpp"
#include <algorithm>
#include <string>

namespace legion {
// 0x475612–0x4756ec. Only the starting index consumes a random number.
MenuMovies::MenuMovies(const std::filesystem::path& path, Random& random)
    : app(path), initial(random.draw() & 7), index(initial) {
    for (unsigned slot = 0; slot < movies.size(); ++slot) {
        open(slot);
        index = (index + 1) & 7;
    }
}

void MenuMovies::open(unsigned slot) {
    selected[slot] = index;
    movies[slot].emplace(app, "Tease" + std::to_string(index + 1), Ws1::Mode::menu);
}

// 0x476b12–0x476d19. The last frame stays visible until the next update.
void MenuMovies::advance(Frame& surface, Random& random) {
    for (unsigned slot = 0; slot < movies.size(); ++slot) {
        if (movies[slot]->next(surface, slot % 2 * 320, slot / 2 * 240)) continue;
        movies[slot].reset();
        index = random.draw() & 7;
        // Exclude the outgoing clip as well as earlier replacements this update.
        while (std::find(selected.begin(), selected.end(), index) != selected.end())
            index = (index + 1) & 7;
        open(slot);
    }
}
}
