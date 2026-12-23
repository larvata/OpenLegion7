#pragma once
#include "random.hpp"
#include "ws1.hpp"
#include <optional>

namespace legion {
class MenuMovies {
public:
    MenuMovies(const std::filesystem::path& app, Random& random);
    void advance(Frame& surface, Random& random);
    std::array<unsigned, 4> selection() const { return selected; }
    unsigned initial_index() const { return initial; }
    unsigned next_index() const { return index; }
    const Ws1& movie(unsigned slot) const { return *movies.at(slot); }

private:
    std::filesystem::path app;
    unsigned initial, index;
    std::array<unsigned, 4> selected{};
    std::array<std::optional<Ws1>, 4> movies;
    void open(unsigned slot);
};
}
