#pragma once
#include "sprite.hpp"
#include <fstream>

namespace legion {
class Ws1 {
public:
    enum class Mode { briefing, cinematic, menu };
    Ws1(const std::filesystem::path& app, std::string_view stem, Mode mode = Mode::briefing);
    bool skip();
    bool next(Frame& frame, unsigned left = 0, unsigned top = 0);
    std::array<unsigned, 3> position() const { return {current, read, write}; }
    const std::vector<std::uint32_t>& colors() const;
    unsigned length() const { return frames; }

private:
    using Bytes = std::vector<std::uint8_t>;
    unsigned width, height, capacity, chunk;
    std::ifstream stream;
    Bytes ring, luma, u, v, decoded_u, decoded_v;
    unsigned current{}, read{}, write{}, frames{};
    std::array<int, 768> table{};
    bool decode(bool skipping);
    unsigned byte();
    void block(Bytes& plane, unsigned offset, unsigned pitch);
    bool chroma(const Bytes& plane, Bytes& output);
    std::array<int, 4> indices(const Bytes& plane, unsigned pitch, unsigned height,
                               unsigned offset) const;
};
}
