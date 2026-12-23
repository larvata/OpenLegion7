#pragma once
#include <cstdint>
#include <span>
#include <string_view>

namespace legion {
// One stacked sprintf argument: a dword, or the string a pointer names.
struct CrtArg {
    std::uint32_t value{};
    std::span<const std::uint8_t> text{};
    bool pointer{}, null{};
    CrtArg(std::uint32_t v) : value(v) {}
    CrtArg(std::span<const std::uint8_t> s) : text(s), pointer(true) {}
    static CrtArg null_pointer() {
        CrtArg arg(0u);
        arg.pointer = arg.null = true;
        return arg;
    }
};

// CRT sprintf at 0x49c430. Writes the text and its terminator and leaves
// later bytes intact. Supports %d, %i, %u, %x, %X, %c, %s and %% with '-'
// and '0' flags and a width; other conversions throw. A null %s prints
// "(null)". Returns the length without the terminator.
std::size_t crt_sprintf(std::span<std::uint8_t> out, std::string_view format,
                        std::span<const CrtArg> args);

// CRT strncmp at 0x49c4a0.
int crt_strncmp(std::span<const std::uint8_t> a, std::span<const std::uint8_t> b, std::size_t n);

// Length of a terminated string; throws if the span holds no terminator.
std::size_t crt_strlen(std::span<const std::uint8_t> text);
}
