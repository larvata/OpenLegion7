#pragma once
#include <bit>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace legion {
// The PE's finite FLD/FILD, FADD, FMUL, FDIV and FSTP m32real path with the
// reset x87 control word (64 significant bits, nearest even). The host's
// long double can have just 53 significant bits. Keep the leading one
// in bit 63 and round the discarded half after each instruction.
class Extended {
    using Word = std::uint64_t;
    static constexpr Word top = Word{1} << 63;
    Word bits{};
    int exponent{}; // value = (-1)^negative * bits * 2^(exponent-63)
    bool negative{};

    static Extended rounded(Word high, Word low, int power, bool sign) {
        if (low > top || (low == top && (high & 1))) {
            if (++high == 0) {
                high = top;
                ++power;
            }
        }
        Extended v;
        v.bits = high;
        v.exponent = power;
        v.negative = sign;
        return v;
    }

public:
    Extended() = default;
    explicit Extended(double value) {
        if (!std::isfinite(value)) throw std::runtime_error("Non-finite x87 input");
        negative = std::signbit(value);
        const auto fraction = std::frexp(std::abs(value), &exponent);
        bits = Word(std::ldexp(fraction, 64));
        --exponent;
    }

    friend Extended operator*(Extended a, Extended b) {
        if (!a.bits || !b.bits) return Extended(a.negative != b.negative ? -0.0 : 0.0);
        // 64 x 64 -> 128 using four portable 32-bit limb products.
        const Word ah = a.bits >> 32, al = std::uint32_t(a.bits);
        const Word bh = b.bits >> 32, bl = std::uint32_t(b.bits);
        const Word p = al * bl;
        const Word q = ah * bl + (p >> 32);
        const Word t = al * bh + std::uint32_t(q);
        Word high = ah * bh + (q >> 32) + (t >> 32);
        Word low = (t << 32) | std::uint32_t(p);
        int power = a.exponent + b.exponent + 1;
        if (!(high & top)) {
            high = (high << 1) | (low >> 63);
            low <<= 1;
            --power;
        }
        return rounded(high, low, power, a.negative != b.negative);
    }

    friend Extended operator+(Extended a, Extended b) {
        if (!a.bits) return b;
        if (!b.bits) return a;
        if (a.exponent < b.exponent || (a.exponent == b.exponent && a.bits < b.bits)) std::swap(a, b);
        const auto shift = a.exponent - b.exponent;
        if (shift > 64) {
            // A power of two has a half-sized gap to its predecessor.
            if (shift == 65 && a.bits == top && a.negative != b.negative && b.bits > top)
                return rounded(~Word{}, 0, a.exponent - 1, a.negative);
            return a;
        }
        const Word high = shift == 64 ? 0 : b.bits >> shift;
        const Word low = shift == 0 ? 0 : b.bits << (64 - shift);
        if (a.negative == b.negative) {
            const Word sum = a.bits + high;
            if (sum >= a.bits) return rounded(sum, low, a.exponent, a.negative);
            const auto tail = (sum << 63) | (low >> 1) | (low & 1);
            return rounded(top | (sum >> 1), tail, a.exponent + 1, a.negative);
        }
        const Word diff = a.bits - high - (low != 0);
        const Word tail = 0 - low;
        if (!diff) {
            if (!tail) return {};
            const auto left = std::countl_zero(tail);
            return rounded(tail << left, 0, a.exponent - 64 - left, a.negative);
        }
        const auto left = std::countl_zero(diff);
        if (!left) return rounded(diff, tail, a.exponent, a.negative);
        return rounded((diff << left) | (tail >> (64 - left)), tail << left, a.exponent - left, a.negative);
    }

    friend Extended operator/(Extended a, Extended b) {
        if (!b.bits) throw std::runtime_error("Zero x87 divisor");
        if (!a.bits) return Extended(a.negative != b.negative ? -0.0 : 0.0);
        int power = a.exponent - b.exponent;
        Word remainder = a.bits;
        if (remainder < b.bits) {
            remainder <<= 1;
            --power;
        }
        remainder -= b.bits;
        Word quotient = top;
        for (Word bit = top >> 1; bit; bit >>= 1) {
            const bool take = remainder >= b.bits - remainder;
            remainder <<= 1;
            if (take) {
                remainder -= b.bits;
                quotient |= bit;
            }
        }
        const Word complement = b.bits - remainder;
        const Word tail = remainder < complement ? 0 : top + (remainder > complement);
        return rounded(quotient, tail, power, a.negative != b.negative);
    }

    // Low dword from the CRT's truncating FISTP qword at 0x49cae0.
    std::int32_t truncate() const {
        if (!bits || exponent < 0 || exponent >= 63) return 0;
        const auto n = std::uint32_t(bits >> (63 - exponent));
        return std::int32_t(negative ? 0u - n : n);
    }

    float single() const {
        if (!bits || exponent < -150) return negative ? -0.f : 0.f;
        const int power = exponent < -126 ? -126 : exponent;
        const int shift = 40 + power - exponent;
        Word n = shift == 64 ? 0 : bits >> shift;
        const Word tail = bits << (64 - shift);
        if (tail > top || (tail == top && (n & 1))) ++n;
        const auto magnitude = std::ldexp(float(n), power - 23);
        return negative ? -magnitude : magnitude;
    }
};
}
