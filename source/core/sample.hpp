#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace legion {
struct Sample {
    // The pointer at +0x38 is represented by the owned sample buffer.
    std::array<std::uint8_t, 56> header{};
    std::vector<std::uint8_t> pcm;
    void unpack(std::span<const std::uint8_t> data);
    std::uint32_t length() const;
    std::uint32_t loop_start() const;
    std::uint32_t rate() const;
    bool wide() const { return header[0x26] & 4; }
};

class SampleBank {
public:
    unsigned count() const { return static_cast<unsigned>(samples.size() - 1); }
    // 0x46fb14 increments the index before storing even a failed load.
    unsigned load(const std::filesystem::path& app, std::string_view filename);
    const std::optional<Sample>& at(unsigned index) const { return samples.at(index); }

private:
    std::vector<std::optional<Sample>> samples{std::nullopt};
};
}
