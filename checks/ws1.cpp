#include "cinematic.hpp"
#include "menu_movies.hpp"
#include "ws1.hpp"
#include <iostream>
#include <memory>
#include <type_traits>
#include <stdexcept>

int verify_ws1(const char* path, const char* app, const char* name) {
    std::ifstream input(path, std::ios::binary);
    using Mode = legion::Ws1::Mode;
    const std::string_view request(name);
    const auto stem = request.substr(0, request.find(':'));
    const bool menu = stem.starts_with("Tease");
    const auto mode = menu ? Mode::menu : stem.size() == 2 ? Mode::briefing : Mode::cinematic;
    const unsigned quadrant = menu ? (stem.back() - '1') % 4 : 0;
    input.seekg(0x180034);
    std::uint32_t end{};
    input.read(reinterpret_cast<char*>(&end), sizeof(end));
    input.seekg(0x4000000);
    unsigned call = 0;
    auto compare = [&](const auto& values, const char* field) {
        using T = typename std::decay_t<decltype(values)>::value_type;
        std::vector<T> ref(values.size());
        if (!input.read(reinterpret_cast<char*>(ref.data()), ref.size() * sizeof(T)))
            throw std::runtime_error("Short WS1 trace");
        for (unsigned i = 0; i < values.size(); ++i)
            if (ref[i] != values[i]) {
                std::cerr << name << " call " << call << " " << field << "[" << i
                          << "] expected " << ref[i] << " got " << values[i] << '\n';
                throw std::runtime_error("WS1 mismatch");
            }
    };
    auto frame = std::make_unique<legion::Frame>();
    frame->fill(0xa5a5);
    if (stem != request) {
        legion::Ws1 clip(app, stem, Mode::cinematic);
        compare(clip.colors(), "colors");
        std::ifstream script(path, std::ios::binary);
        script.seekg(0x180048);
        std::uint32_t cancel{};
        script.read(reinterpret_cast<char*>(&cancel), sizeof(cancel));
        script.seekg(0x1b0000);
        std::array<unsigned, 3> events{};
        auto ticks = [&] {
            std::uint32_t tick{};
            if (++events[0] > 4096 || !script.read(reinterpret_cast<char*>(&tick), sizeof(tick)))
                throw std::runtime_error("Cinematic clock exhausted");
            return tick;
        };
        legion::Cinematic movie(ticks());
        using Action = legion::Cinematic::Action;
        while (movie.playing()) {
            const auto action = movie.poll(clip, *frame, ++events[1] >= cancel, ticks);
            if (action == Action::cancel) break;
            if (action == Action::wait) continue;
            ++call;
            if (action == Action::draw) ++events[2];
            compare(movie.state(), "timing");
            compare(events, "events");
            compare(clip.position(), "cursor");
            compare(*frame, "screen");
        }
        compare(events, "exit");
        std::cout << events[2] << " flips, " << events[1] << " pumps, " << events[0] << " ticks. ";
    } else if (stem.starts_with("menu-")) {
        legion::Random random;
        random.seed(std::stoul(name + 5));
        legion::MenuMovies movies(app, random);
        auto state = [&] {
            compare(std::array<unsigned, 3>{random.state(), movies.next_index(), movies.initial_index()}, "rng/index");
            compare(movies.selection(), "selection");
            for (unsigned slot = 0; slot < 4; ++slot) compare(movies.movie(slot).position(), "cursor");
        };
        state();
        while (call < 320) {
            ++call;
            movies.advance(*frame, random);
            state();
            compare(*frame, "screen");
        }
    } else {
        legion::Ws1 clip(app, name, mode);
        compare(clip.colors(), "colors");
        while (call <= clip.length()) {
            ++call;
            const bool more = clip.next(*frame, quadrant % 2 * 320, quadrant / 2 * 240);
            compare(std::array<unsigned, 1>{more}, "more");
            compare(clip.position(), "cursor");
            compare(*frame, "screen");
            if (!more && call < clip.length()) break;
        }
    }
    if (input.tellg() != std::streampos(end)) throw std::runtime_error("WS1 trace length mismatch");
    std::cout << name << " matched " << call << " WS1 calls\n";
    return 0;
}
