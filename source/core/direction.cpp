#include "direction.hpp"
#include "files.hpp"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <stdexcept>

namespace legion {
DirectionTable::DirectionTable(const std::filesystem::path& app) {
    std::ifstream exe(find_file(app, "legion.exe"), std::ios::binary);
    exe.seekg(0xab290); // 0x4ad690 followed by the eight octant transforms
    for (auto& value : angles) {
        int lo = exe.get(), hi = exe.get();
        if (!exe) throw std::runtime_error("Missing direction tables at 0x4ad690");
        value = lo | hi << 8;
    }
}

// 0x402300. DIV DX:AX by the larger magnitude and truncate to nine bits.
std::uint16_t DirectionTable::operator()(std::int16_t x, std::int16_t y) const {
    unsigned octant = (y < 0 ? 4 : 0) | (x < 0 ? 2 : 0);
    unsigned a = std::abs(x), b = std::abs(y);
    if (a > b) {
        octant ^= 1;
        std::swap(a, b);
    }
    unsigned angle = a == b ? 0x2000 : angles[((a << 16) / b) >> 7];
    return (angle ^ angles[512 + 2 * octant]) + angles[513 + 2 * octant];
}

}
