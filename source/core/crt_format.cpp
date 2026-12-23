#include "crt_format.hpp"
#include <stdexcept>
#include <string>

namespace legion {
std::size_t crt_sprintf(std::span<std::uint8_t> out, std::string_view format,
                        std::span<const CrtArg> args) {
    std::string text;
    std::size_t next = 0;
    auto arg = [&] {
        if (next >= args.size()) throw std::runtime_error("Missing sprintf argument at 0x49c430");
        return args[next++];
    };
    auto dword = [&] {
        const auto& a = arg();
        if (a.pointer && !a.null) throw std::runtime_error("String passed for a sprintf number");
        return a.value;
    };
    for (std::size_t i = 0; i < format.size() && format[i]; ++i) {
        if (format[i] != '%') {
            text += format[i];
            continue;
        }
        bool left = false, zero = false;
        while (++i < format.size() && (format[i] == '-' || format[i] == '0'))
            (format[i] == '-' ? left : zero) = true;
        std::size_t width = 0;
        while (i < format.size() && format[i] >= '0' && format[i] <= '9') width = width * 10 + unsigned(format[i++] - '0');
        if (i >= format.size()) throw std::runtime_error("Truncated sprintf format at 0x49c430");
        std::string field;
        bool numeric = true;
        switch (format[i]) {
        case 'd': case 'i': {
            const auto v = std::int32_t(dword());
            field = std::to_string(v);
            break;
        }
        case 'u': field = std::to_string(dword()); break;
        case 'x': case 'X': {
            auto v = dword();
            const char* digits = format[i] == 'x' ? "0123456789abcdef" : "0123456789ABCDEF";
            do field.insert(field.begin(), digits[v & 15]); while (v >>= 4);
            break;
        }
        case 'c': field = char(dword()); numeric = false; break;
        case 's': {
            const auto& a = arg();
            if (!a.pointer) throw std::runtime_error("Number passed for a sprintf string");
            if (a.null) field = "(null)";
            else for (std::size_t k = 0;; ++k) {
                if (k >= a.text.size()) throw std::runtime_error("Unterminated sprintf string");
                if (!a.text[k]) break;
                field += char(a.text[k]);
            }
            numeric = false;
            break;
        }
        case '%': field = "%"; numeric = false; break;
        default: throw std::runtime_error("Unported sprintf conversion at 0x49c430");
        }
        if (field.size() < width) {
            const auto pad = width - field.size();
            if (left) field.append(pad, ' ');
            else if (zero && numeric) field.insert(field[0] == '-' ? 1 : 0, pad, '0');
            else field.insert(0, pad, ' ');
        }
        text += field;
    }
    if (text.size() + 1 > out.size()) throw std::runtime_error("sprintf output beyond the modelled buffer");
    for (std::size_t i = 0; i < text.size(); ++i) out[i] = std::uint8_t(text[i]);
    out[text.size()] = 0;
    return text.size();
}

int crt_strncmp(std::span<const std::uint8_t> a, std::span<const std::uint8_t> b, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        if (i >= a.size() || i >= b.size()) throw std::runtime_error("strncmp beyond the modelled buffer");
        if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
        if (!a[i]) return 0;
    }
    return 0;
}

std::size_t crt_strlen(std::span<const std::uint8_t> text) {
    for (std::size_t i = 0; i < text.size(); ++i)
        if (!text[i]) return i;
    throw std::runtime_error("Unterminated string");
}
}
