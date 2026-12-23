#pragma once
#include "record.hpp"

namespace legion {
class TableCursor {
public:
    explicit TableCursor(const Record<4096>& table) : values(table) {}
    void set_state(std::uint32_t value) { cursor = value & 1023; }
    // 0x433a60 reads the entire saved dword without reducing it modulo 1024.
    void restore_state(std::uint32_t value) { cursor = value; }
    std::uint32_t state() const { return cursor; }
    std::uint32_t mask(std::uint32_t bits);
    std::uint32_t remainder(std::uint32_t divisor);

private:
    std::uint32_t next();
    const Record<4096>& values;
    std::uint32_t cursor{};
};

// 0x40c9e0 seeds both cursors. Neither advances the CRT state.
struct TableRandom {
    explicit TableRandom(const Record<4096>& table) : main(table), effects(table) {}
    void seed(std::uint32_t value) {
        main.set_state(value);
        effects.set_state(value);
    }
    TableCursor main;    // 0x90a27c
    TableCursor effects; // 0x9d49c0
};

class Random {
public:
    void seed(std::uint32_t value) { state_ = value; }
    std::uint32_t state() const { return state_; }
    std::uint32_t draw();

private:
    std::uint32_t state_ = 1;
};
}
