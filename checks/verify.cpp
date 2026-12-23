#include "verification.hpp"
#include "random.hpp"
#include "tracker.hpp"
#include <array>
#include <fstream>
#include <iostream>
#include <string_view>

#define LEGION_CHECK(name, fn) int fn(const char*, const char*);
#include "verification.inc"
#undef LEGION_CHECK
int verify_soundtrack(const char*, const char*, bool);
int verify_tracker(const char*, const char*, legion::XmTracker::Mixer, bool);
int verify_ws1(const char*, const char*, const char*);

namespace {

bool read_word(std::istream& input, std::uint32_t& value) {
    std::array<unsigned char, 4> bytes{};
    if (!input.read(reinterpret_cast<char*>(bytes.data()), bytes.size())) return false;
    value = 0;
    for (unsigned i = 0; i < bytes.size(); ++i)
        value |= std::uint32_t{bytes[i]} << (8 * i);
    return true;
}

int verify_rng(const char* reference) {
    std::ifstream input(reference, std::ios::binary);
    if (!input) {
        std::cerr << "Cannot open " << reference << '\n';
        return 1;
    }
    legion::Random rng;
    constexpr std::array seeds{1u, 0u, 1u, 2u, 0xffffffffu};
    for (unsigned run = 0; run < seeds.size(); ++run) {
        if (run) rng.seed(seeds[run]);
        for (unsigned i = 0; i < 256; ++i) {
            std::uint32_t result{}, state{};
            if (!read_word(input, result) || !read_word(input, state)) {
                std::cerr << "Truncated RNG reference\n";
                return 1;
            }
            auto actual = rng.draw();
            if (result != actual || state != rng.state()) {
                std::cerr << "RNG run " << run << " draw " << i << " expected "
                          << result << '/' << state << " got " << actual << '/'
                          << rng.state() << '\n';
                return 1;
            }
        }
    }
    if (input.peek() != std::char_traits<char>::eof() || input.bad()) {
        std::cerr << "Unexpected RNG reference ending\n";
        return 1;
    }
    std::cout << "Matched 1280 RNG draws and states\n";
    return 0;
}

using Mixer = legion::XmTracker::Mixer;
struct Check {
    std::string_view name;
    int (*run)(const char* reference, const char* app);
};

constexpr Check checks[]{
#define LEGION_CHECK(name, fn) {name, fn},
#include "verification.inc"
#undef LEGION_CHECK
    {"soundtrack", [](const char* ref, const char* app) { return verify_soundtrack(ref, app, false); }},
    {"menu-audio", [](const char* ref, const char* app) { return verify_soundtrack(ref, app, true); }},
    {"xm-heap", [](const char* ref, const char* app) { return verify_tracker(ref, app, Mixer::mmx, true); }},
    {"tracker", [](const char* ref, const char* app) { return verify_tracker(ref, app, Mixer::mmx, false); }},
    {"scalar-tracker", [](const char* ref, const char* app) { return verify_tracker(ref, app, Mixer::scalar, false); }},
};
}

int run_verification(int argc, char** argv) {
    const std::string_view mode = argc ? argv[0] : "";
    if (argc == 1 && mode == "--list") {
        std::cout << "rng\n";
        for (auto& check : checks) std::cout << check.name << '\n';
        std::cout << "ws1\n";
        return 0;
    }
    if (argc == 1) return verify_rng(argv[0]); // original positional form
    if (argc == 2 && mode == "rng") return verify_rng(argv[1]);
    if (argc == 4 && mode == "ws1") return verify_ws1(argv[1], argv[2], argv[3]);
    if (argc == 3)
        for (auto& check : checks)
            if (mode == check.name) return check.run(argv[1], argv[2]);
    std::cerr << "Use --verify-diff --list, --verify-diff rng REFERENCE, "
                 "--verify-diff MODE REFERENCE APP or --verify-diff ws1 REFERENCE APP STEM.\n";
    return 2;
}
