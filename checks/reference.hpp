#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <span>
#include <stdexcept>
#include <string>

class Reference {
public:
    explicit Reference(const char* path) : input(path, std::ios::binary) {
        if (!input) throw std::runtime_error("Cannot open reference");
    }
    std::ifstream& stream() { return input; }
    void read(std::span<std::uint8_t> values) {
        if (!input.read(reinterpret_cast<char*>(values.data()), values.size()))
            throw std::runtime_error("Truncated reference input");
    }
    void check(std::uint32_t value, unsigned width, const std::string& field) {
        for (unsigned i = 0; i < width; ++i)
            byte(std::uint8_t(value >> (8 * i)), field, i);
    }
    void bytes(std::span<const std::uint8_t> values, const std::string& field) {
        // Campaign traces contain hundreds of megabytes of contiguous records.
        std::array<std::uint8_t, 8192> buffer;
        for (std::size_t offset = 0; offset < values.size();) {
            auto actual = values.subspan(offset, std::min(buffer.size(), values.size() - offset));
            read(std::span(buffer).first(actual.size()));
            auto at = std::mismatch(actual.begin(), actual.end(), buffer.begin());
            if (at.first != actual.end())
                throw std::runtime_error(field + " byte " + std::to_string(offset + (at.first - actual.begin()))
                                         + " expected " + std::to_string(*at.second) + " got " +
                                         std::to_string(*at.first));
            offset += actual.size();
        }
    }
    void rows(const auto& records, const std::string& field) {
        unsigned index = 0;
        for (const auto& record : records)
            bytes(record.bytes, field + " " + std::to_string(index++));
    }
    void finish() {
        if (input.peek() != EOF || input.bad()) throw std::runtime_error("Unexpected reference ending");
    }
private:
    std::ifstream input;
    void byte(unsigned actual, const std::string& field, unsigned offset) {
        const int expected = input.get();
        if (int(actual) != expected)
            throw std::runtime_error(field + " byte " + std::to_string(offset) + " expected "
                                     + std::to_string(expected) + " got " + std::to_string(actual));
    }
};
