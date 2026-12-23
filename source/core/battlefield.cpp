#include "battlefield.hpp"
#include "bim.hpp"
#include "x87.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <stdexcept>

namespace legion {
namespace {
using Tile = std::array<std::uint16_t, 1024>;

constexpr std::uint16_t half(std::uint16_t pixel) {
    return (pixel >> 1) & 0x7bef; // 0x4d8a98 in RGB565 mode
}

// 0x498ae8 jumps into one of 15 blocks. Each right shift is masked
// separately, so multiplying components by an alpha gives different pixels.
std::uint16_t blend(std::uint16_t dst, std::uint16_t src, unsigned level) {
    if (!level) return dst;
    if (level >= 16) return src;
    const auto a = half(src), b = half(dst);
    auto pixel = std::uint16_t(a + b);
    for (auto bit = 2u << std::countr_zero(level); bit < 16; bit <<= 1)
        pixel = std::uint16_t(half(pixel) + ((level & bit) ? a : b));
    return pixel;
}

// 0x498960. One 12-bit fraction per pair of pixels, rounded alternately
// up and down across the row. Each new scanline reverses that parity.
void shade_tile(Frame& frame, Tile& levels, const Tile& fog, unsigned origin, int tl, int tr, int bl, int br) {
    int left = tl * 4096, across = (tr - tl) * 256;
    const int down = (bl - tl) * 128, delta = ((br - bl) * 256 - across) >> 5;
    for (unsigned y = 0; y < 32; ++y, left += down, across += delta) {
        int fraction = left;
        for (unsigned i = 0; i < 16; ++i, fraction += across) {
            const unsigned level = ((fraction + (((i ^ y) & 1) ? 0 : 2048)) >> 12) & 63;
            levels[32 * y + 2 * i] = std::uint16_t(level);
            levels[32 * y + 2 * i + 1] = 0;
            for (unsigned k = i * 2; k < i * 2 + 2; ++k) {
                auto& dst = frame[origin + y * 640 + k];
                dst = blend(dst, fog[y * 32 + k], level);
            }
        }
    }
}

struct SpriteRenderer {
    Battlefield& r;
    Frame& frame;
    MissionGraphics& gfx;
    bim::Bytes fire_colors{};
    int remap{};

    std::uint16_t color(int bank, int index) const {
        return gfx.palette.rgb565.u16(unsigned(512 * bank + 2 * index));
    }

    // 0x499440 and 0x499e40. An entire run starting at x=639 is
    // rejected, even though a longer run starting earlier can cover it.
    void run(std::span<const std::uint8_t> pixels, int width, int x, int y, int mode, int table,
             int level, bool pointer = false) {
        if (x > 638 || y < 0 || y >= r.height || y >= 480) return;
        const int end = std::min(640, x + width);
        const int left = std::max(0, x);
        const int length = end - left;
        // 0x4994e1 and 0x4995b2 use the packed table, including
        // for the odd trailing pixel. Only the low word is stored
        // then. It is independent of the high index in 0x497ec0's
        // table, including when the run ends at the end of a bank.
        if (mode == 4 || (mode == 8 && !table && !pointer)) {
            for (int i = 0; i < length; i += 2) {
                const auto at = std::size_t(left - x + i);
                const auto high = at + 1 < pixels.size() ? pixels[at + 1] : 0;
                const auto pair = gfx.palette.pairs.u32(4 * (pixels[at] | (high << 8)));
                for (int j = 0; j < 2 && i + j < length; ++j) {
                    auto& dst = frame[std::size_t(y * 640 + left + i + j)];
                    const auto src = std::uint16_t(pair >> (16*j));
                    dst = mode == 4 ? std::uint16_t(half(dst) + half(src)) : src;
                }
            }
            return;
        }
        if (mode == 11 || mode == 12) {
            if (length < 0) return;
            for (int i = 0; i < length; ++i) {
                const auto index = pixels[std::size_t(left - x + i)];
                if (mode == 11) { // 0x4996b3
                    r.span_level[i] = std::uint16_t(level);
                    r.span_color[i] = color(table, index);
                } else {
                    // 0x499965. The descriptor's +0xa3c table comes from
                    // 0x4977db. These are eight-bit channels, unlike .pal.
                    if (fire_colors.size() < 48) throw std::runtime_error("Missing flame colors at 0x499965");
                    const auto& rgb = fire_colors;
                    const int base = (index & 15) * 3;
                    r.span_level[i] = index >> 4;
                    r.span_color[i] = std::uint16_t(((rgb[base] >> 3) << 11) +
                                                    ((rgb[base + 1] >> 2) << 5) + (rgb[base + 2] >> 3));
                }
            }
            // Both 0x499719 and 0x4999cf enter the pair loop before
            // testing the count. Each pair uses the first pixel's level.
            for (int i = 0; i < std::max(2, length & ~1); ++i) {
                auto& dst = frame[std::size_t(y * 640 + left + i)];
                dst = blend(dst, r.span_color[i], r.span_level[i & ~1]);
            }
            return;
        }
        for (int i = 0; i < length; ++i) {
            auto& dst = frame[std::size_t(y * 640 + left + i)];
            const auto index = pixels[std::size_t(left - x + i)];
            switch (mode) {
            case 7: dst = half(dst); break;
            case 8: dst = color(table, index); break;
            default: throw std::runtime_error("Unported sprite span at 0x499965");
            }
        }
    }

    // 0x499c50 and the software cursor at 0x49a2b1. The pixels for
    // clipped runs still consume their full lengths in the source stream.
    void sprite(bim::Bytes bank, int id, int x, int y, int mode, int level, bool pointer = false) {
        if (id < 0) throw std::runtime_error("Negative frame at 0x499c63");
        const auto base = std::size_t(bim::dword(bank, unsigned(id) * 4));
        // 0x49a2b1 saves all runs before 0x499e40 draws the
        // pointer. A left clip advances the save destination at
        // 0x49a3ac, leaving the clipped words untouched.
        auto visit = [&](bool save) {
            auto pixels = base + bim::word(bank, base);
            const auto height = bim::word(bank, base + 2);
            std::size_t pos = base + 4, saved = 0;
            for (unsigned row = 0; row < height; ++row) {
                const int sy = y + int(row);
                const auto runs = bim::word(bank, pos);
                pos += 2;
                for (unsigned k = 0; k < runs; ++k) {
                    const int sx = x + int(bim::word(bank, pos));
                    const auto n = bim::word(bank, pos + 2);
                    pos += 4;
                    if (pixels > bank.size() || bank.size() - pixels < n)
                        throw std::runtime_error("Truncated BIM run at 0x499cc7");
                    if (save) {
                        if (sy >= 0 && sy < r.height && sy < 480) {
                            const int start = std::max(0, sx), end = std::min(640, sx + int(n));
                            for (int i = start; i < end; ++i)
                                r.saved.at(saved + std::size_t(i - sx)) = frame[std::size_t(sy * 640 + i)];
                        }
                        saved += n;
                    } else {
                        run(bank.subspan(pixels), n, sx, sy, mode, pointer ? 0 : remap, level, pointer);
                    }
                    pixels += n;
                }
            }
        };
        if (pointer) visit(true);
        visit(false);
    }

};

struct Renderer : SpriteRenderer {
    const MissionStart& s;
    ObjectWorld& world;
    const SetupOptions& options;

    // 0x49a4e0 and 0x49a530 expand 1024 consecutive indices. The input
    // is based at the frame's first word minus 28, including for fog.
    void tile(Tile& result, bim::Bytes data, unsigned id, int bank) const {
        const auto base = std::size_t(bim::dword(data, 4 * id));
        const auto pixels = base + bim::word(data, base) - 28;
        if (pixels > data.size() || data.size() - pixels < 1024)
            throw std::runtime_error("Short tile at 0x49a4f9");
        const auto* src = data.data() + pixels;
        if (!bank || bank == 8) {
            for (unsigned i = 0; i < result.size(); i += 2) {
                const auto pair = gfx.palette.pairs.u32(4 * (src[i] + 256 * src[i + 1]));
                result[i] = std::uint16_t(pair);
                result[i + 1] = std::uint16_t(pair >> 16);
            }
        } else {
            for (unsigned i = 0; i < result.size(); ++i) result[i] = color(bank, src[i]);
        }
    }

    void copy_tile(const Tile& source, unsigned origin) {
        for (unsigned j = 0; j < 32; ++j)
            std::copy_n(source.begin() + j * 32, 32, frame.begin() + origin + j * 640);
    }

    // 0x4967e0 always covers the 640 by 416 playfield.
    void map(bim::Bytes bank, int x, int y) {
        r.camera_x = x;
        r.camera_y = y;
        Tile block;
        for (unsigned j = 0; j < 13; ++j) {
            for (unsigned i = 0; i < 20; ++i) {
                const auto cell = std::size_t((x + int(i)) * 128 + y + int(j));
                const auto id = bim::word(world.layers.t, 2 * cell);
                const auto owner = s.grid_8464f0.at(cell);
                int table = owner & 15;
                if (!table && owner) table = std::int8_t(owner) >> 4;
                if (s.field_803c40 == 1 && !options.mode) table = 0;
                else if (s.team_rows.field_6df140.at(std::size_t(table)) == 1) table += 8;
                tile(block, bank, id, table);
                copy_tile(block, j * 20480 + i * 32);
            }
        }
    }

    // 0x49c240. The fourteen silhouettes are lists of inclusive
    // horizontal runs. Each component is truncated three times.
    void particle(const Battlefield::Particle& p) {
        const auto& tables = world.tables;
        const int shape = std::clamp(p.age * 13 / 84, 0, 13);
        int x = int(p.x) - r.camera_x * 32 - 16;
        int y = int(p.y) - r.camera_y * 32 - 16;
        const auto& spans = tables.smoke_spans;
        auto at = tables.smoke_shapes.u32(4 * shape) - 0x4d8b08;
        for (; spans.i32(at) != -1; at += 12) {
            const int row = y + spans.i32(at);
            if (row < 0 || row >= r.height || row >= 480) continue;
            const int begin = std::max(0, x + spans.i32(at + 4));
            const int end = std::min(640, x + spans.i32(at + 8) + 1);
            for (int i = begin; i < end; ++i) {
                auto& pixel = frame[row * 640 + i];
                pixel = std::uint16_t(half(pixel) + half(half(pixel)) + half(half(half(pixel))));
            }
        }
    }

    void particles() {
        r.clock += 2;
        if (std::int32_t(r.updated) > std::int32_t(r.clock)) {
            r.count = 0;
            r.updated = r.clock;
        }
        while (std::int32_t(r.updated) < std::int32_t(r.clock)) {
            // 0x495f00 stores back to binary32 after each x87 expression.
            r.wind = ((Extended(r.wind) + Extended(r.velocity)) * Extended(0.97)).single();
            const int noise = int(world.random.draw() & 63) - 32;
            r.velocity = ((Extended(noise) * Extended(0.00009765625) + Extended(r.velocity)) * Extended(0.95)).single();
            for (unsigned i = 0; i < r.count; ++i) {
                auto& p = r.smoke.at(i);
                if (p.life <= 0) continue;
                p.x = (Extended(p.dx) + Extended(p.x)).single();
                p.y = (Extended(p.y) + Extended(p.dy)).single();
                --p.life;
                const auto bits = world.random.draw();
                p.dy = (Extended(p.dy) + Extended(-0.02)).single();
                const int dx = int(bits & 63) - 25, dy = 15 - int((bits >> 6) & 63);
                ++p.age;
                p.dx = (Extended(dx) * Extended(0.015625) + Extended(p.dx) + Extended(r.wind)).single();
                p.dy = (Extended(dy) * Extended(0.0022222222222222222) + Extended(p.dy)).single();
                p.dx = (Extended(p.dx) * Extended(0.85)).single();
                p.dy = (Extended(p.dy) * Extended(0.9)).single();
            }
            while (r.count && r.smoke.at(r.count - 1).life <= 0) --r.count;
            // Even a zero count scans the last palette bank at 0x54c680.
            if (!r.count && gfx.palette.variants.back().i32(760) <= 0)
                throw std::runtime_error("Particle scan below 0x54c680 at 0x49601b");
            ++r.updated;
        }
        for (unsigned i = 0; i < r.count; ++i)
            if (r.smoke.at(i).life > 0) particle(r.smoke[i]);
    }

    // 0x4969ac and 0x496a40 fetch the right corners at x+1 even on
    // the last column. The next dword is the troop2d bank pointer,
    // followed by 12 bytes of BSS and a saved array at 0x67ad90.
    std::uint16_t light(std::size_t cell) const {
        const auto& grid = world.mission.grids.grid_672d80;
        if (cell < grid.size() / 2) return std::uint16_t(grid[2 * cell] | grid[2 * cell + 1] << 8);
        const auto row = cell - grid.size() / 2;
        if (row >= 129) throw std::runtime_error("Light outside grid at 0x4969ac");
        if (row >= 8) return s.commands.field_67ad90.u16(unsigned(row - 8) * 2);
        if (row >= 2) return 0;
        const auto pointer = gfx.memory.mission_address(gfx.panels.troop2d, "Unknown troop2d address at 0x4969ac");
        return std::uint16_t(pointer >> (16 * row));
    }

    // 0x496950. The corner light grid is column-major, the fog bank
    // uses a ten-entry stride and a four-by-four repeating pattern.
    void fog(bim::Bytes bank) {
        particles();
        auto shade = [&](std::size_t cell) {
            const int level = (192 - int(light(cell))) >> 2;
            return std::min(r.maximum, std::max(r.minimum, level));
        };
        Tile block;
        for (unsigned j = 0; j < 13; ++j) {
            for (unsigned i = 0; i < 20; ++i) {
                const int x = r.camera_x + int(i), y = r.camera_y + int(j);
                const auto cell = std::size_t(x * 128 + y);
                const auto tl = shade(cell), tr = shade(cell + 128), bl = shade(cell + 1), br = shade(cell + 129);
                if (!(tl | tr | bl | br)) continue;
                tile(block, bank, unsigned((x & 3) + (y & 3) * 10), 0);
                const auto origin = j * 20480 + i * 32;
                r.span_color = block;
                if (tl & tr & bl & br & 16) copy_tile(block, origin);
                else {
                    shade_tile(frame, r.span_level, block, origin, tl, tr, bl, br);
                }
            }
        }
    }

    void box(int x, int y, int w, int h, int index) {
        if (x > 638) return;
        // 0x496558 and 0x49659d fetch the pair before clipping.
        const auto pair = gfx.palette.pairs.u32(4 * 257 * std::abs(index));
        const int start = std::max(0, x);
        for (int j = std::max(0, y); j < std::min({480, r.height, y + h}); ++j)
            for (int i = start; i < std::min(640, x + w); ++i) {
                const auto value = std::uint16_t(pair >> (16*((i - start) & 1)));
                auto& dst = frame[std::size_t(640 * j + i)];
                dst = index > 0 ? value : std::uint16_t(half(value) + half(dst));
            }
    }

    // 0x49776e constructs two root tables and a cosine table. Both
    // 0x49ac90 and 0x49b380 fill the two halves of each row in pairs.
    void glow(int x, int y, int radius, int strength, std::uint16_t tint, bool pulse = false) {
        if (!radius) throw std::runtime_error("Zero glow radius at 0x49acab");
        if (radius < 0) return;
        if (radius > 255) throw std::runtime_error("Glow span outside scratch buffer at 0x49ad5a");
        static const auto tables = [] {
            std::array<std::array<int, 256>, 3> t{};
            for (int i = 0; i < 256; ++i) {
                t[0][i] = int(std::sqrt(65536 - i * i) * 256);
                t[1][i] = int(std::sqrt(i) * 4096);
                t[2][i] = int(std::cos(i * 0.02453125) * 8 + 8);
            }
            return t;
        }();
        const auto factor = 0x400000 / (4 * radius * radius);
        for (int j = 0; j < radius; ++j) {
            const int width = (tables[0][j * 256 / radius] * radius) >> 15;
            int k = 0;
            for (; k < width; k += 2) {
                const int at = ((4 * j * j + k * k) * factor) >> 14;
                // Integer rounding can produce 256 or 257, reading
                // the low word of the next dword at +0x83c or +0x840.
                const auto radial = at < 256 ? tables[1][at] : tables[2].at((at - 256) * 2);
                int level;
                if (pulse) {
                    // 0x49b420 uses the low word twice, with different
                    // shifts. Only the first cosine has a phase offset.
                    const auto phase = ((radial >> 7) - strength) & 255;
                    level = (tables[2][phase] * tables[2][radial >> 9]) >> 4;
                } else {
                    const auto drop = std::int32_t(std::uint32_t(radial) * std::uint16_t(strength)) >> 16;
                    level = strength - drop;
                }
                for (int start : {512 - k, 512 + k}) {
                    r.span_level[start] = r.span_level[start + 1] = std::uint16_t(level);
                    r.span_color[start] = r.span_color[start + 1] = tint;
                }
            }
            const int left = std::max(x - k, 0);
            const int count = std::min(x + k, 640) - left;
            if (count <= 3) continue;
            const int from = 515 - k + left - (x - k);
            for (int row : {y + j + 1, y - j}) {
                if (row < 0 || row >= r.height || row >= 480) continue;
                for (int i = 0; i < (count - 1) / 2; ++i) {
                    const int pos = from + 2 * i;
                    for (int p = 0; p < 2; ++p) {
                        auto& dst = frame[row * 640 + left + 2 * i + p];
                        dst = blend(dst, r.span_color.at(pos + p), r.span_level.at(pos));
                    }
                }
            }
        }
    }

    // 0x497880. Reject using the *initial* pair of outcodes. The
    // four clipping passes then adjust both coordinates and intensities.
    void ray(int x, int y, int u, int v, int begin, int end, int index) {
        if (x > 4000) lightning(x - 4000, y, 15, u, v, 12, 0, index);
        auto edges = [](int a, int b) {
            return (b < 0) | ((b > 479) << 1) | ((a < 0) << 2) | ((a >= 639) << 3);
        };
        const int first = edges(x, y), last = edges(u, v);
        if (first & last) return;
        auto clip = [](int bound, int& a, int& b, int& light, int p, int q, int other) {
            if (p != a) {
                const auto factor = Extended(bound - a) / Extended(p - a);
                b += (factor * Extended(q - b)).truncate();
                light += (factor * Extended(other - light)).truncate();
            }
            a = bound;
        };
        const int mask = first | last;
        if (mask & 1) {
            if (y < 0) clip(0, y, x, begin, v, u, end);
            if (v < 0) clip(0, v, u, end, y, x, begin);
        }
        if (mask & 2) {
            if (y >= 479) clip(479, y, x, begin, v, u, end);
            if (v >= 479) clip(479, v, u, end, y, x, begin);
        }
        if (mask & 4) {
            if (x < 0) clip(0, x, y, begin, u, v, end);
            if (u < 0) clip(0, u, v, end, x, y, begin);
        }
        if (mask & 8) {
            if (x >= 639) clip(639, x, y, begin, u, v, end);
            if (u >= 639) clip(639, u, v, end, x, y, begin);
        }
        const int dx = std::abs(u - x), dy = std::abs(v - y);
        const int n = std::max(dx, dy);
        if (!n) return;
        const int sx = x > u ? -1 : 1, sy = y > v ? -640 : 640;
        const int primary = dx > dy ? sx : sy, secondary = dx > dy ? sy : sx;
        const int minor = 2 * std::min(dx, dy);
        int pos = y * 640 + x, error = minor - n;
        auto level = std::uint32_t(begin) << 16;
        const int step = std::int32_t((std::uint32_t(end) << 16) - level) / n;
        const auto tint = gfx.palette.pairs.u16(4 * 257 * index);
        // 0x49bd10. Advance the error before the branch, then write
        // only the low pixel of the pair. The last endpoint is omitted.
        for (int i = 0; i < n; ++i) {
            auto& dst = frame.at(pos);
            dst = blend(dst, tint, (level >> 16) & 15);
            level += step;
            pos += primary;
            error += minor;
            if (error > 0) {
                pos += secondary;
                error -= 2 * n;
            }
        }
    }

    // 0x49bfd0. A flagged line draws the recursive branches first.
    void lightning(int x, int y, int a, int u, int v, int b, int depth, int index) {
        int dx = x - u, dy = y - v;
        const int length = std::abs(dx) + std::abs(dy);
        if (++depth > 6 || length < 20) {
            if (std::abs(dx) > std::abs(dy)) {
                dx = dx < 0 ? -1 : 1;
                dy = 0;
            } else {
                dy = dy < 0 ? -1 : 1;
                dx = 0;
            }
            ray(x, y, u, v, a, b, index);
            ray(x - dy, y + dx, u - dy, v + dx, a >> 1, b >> 1, index);
            ray(x + dy, y - dx, u + dy, v - dx, a >> 1, b >> 1, index);
            return;
        }
        const int spread = length >> 2;
        if (spread < 30) {
            dx >>= 1;
            dy >>= 1;
        }
        const int middle = (a + b) >> 1;
        int bits;
        do {
            bits = world.random.draw();
            const int mx = ((x + u - spread) >> 1) + int(world.random.draw()) % spread;
            const int my = ((y + v - spread) >> 1) + int(world.random.draw()) % spread;
            lightning(x, y, a, mx, my, middle, depth, index);
            lightning(mx, my, middle, u, v, b, depth, index);
            if (bits < (spread < 30 ? 6096 : 128)) {
                const int bx = (bits & 8) ? mx + dy - dx : mx - dy - dx;
                const int by = (bits & 8) ? my - dy - dx : my + dx - dy;
                lightning(mx, my, middle, bx, by, 2, depth, index);
            }
        } while (!(bits & 7));
    }

    // 0x498650 initializes the entire scratch area even when no rows
    // are visible. The game uses this for the mission exit fade.
    void fade(int index, int strength) {
        const auto tint = color(0, index);
        const auto level = std::clamp(strength, 0, 16);
        r.span_level.fill(std::uint16_t(level));
        r.span_color.fill(tint);
        if (r.height > 480) throw std::runtime_error("Invalid fade height at 0x4986a1");
        for (int i = 0; i < r.height * 640; ++i) frame[i] = blend(frame[i], tint, level);
    }

    // 0x49baa0 first replaces every pair index in place. The next
    // pass addresses rows in 640 *bytes* and writes only the low word.
    void points(bim::Bytes data) {
        const auto count = bim::dword(data, 0);
        if (!count || count > (data.size() - 4) / 16)
            throw std::runtime_error("Invalid point count at 0x49baaa");
        const auto end = 4 + std::size_t(count) * 16;
        for (std::size_t i = 4; i < end; i += 16) {
            const auto index = bim::dword(data, i + 8);
            if (index >= 65536) throw std::runtime_error("Invalid pair index at 0x49bac3");
            const auto pair = gfx.palette.pairs.u32(4 * index);
            bim::store(data, i + 8, pair);
            bim::store(data, i + 10, pair >> 16);
        }
        for (std::size_t i = 4; i < end; i += 16) {
            const auto pos = bim::dword(data, i) + 320 * bim::dword(data, i + 4);
            const auto src = std::uint16_t(bim::word(data, i + 8));
            const auto offset = bim::dword(data, i + 12);
            if (!offset || offset > 0x200 || (offset & 31))
                throw std::runtime_error("Invalid point blend at 0x49bb0d");
            auto& dst = frame.at(pos);
            dst = offset == 0x200 ? std::uint16_t(2 * half(src)) : blend(dst, src, offset >> 5);
        }
    }

    void dispatch(const Record<28>& cmd) {
        const auto id = cmd.u32(0);
        const bool valid = id && id != 0xffffffff;
        const int x = cmd.i16(8), y = cmd.i16(10), image = cmd.i16(12), level = cmd.i16(14);
        const int w = cmd.i16(16), h = cmd.i16(18), type = cmd.bytes[24];
        switch (type) { // 0x496718, 0x496770
        case 1: case 4: case 7: case 9: case 12: case 99: case 100:
            if (valid) sprite(gfx.memory.bytes(id), image, x, y,
                              type == 4 ? 7 : type == 7 ? 4 : type == 99 ? 12 : type == 100 ? 11 : 8, level);
            break;
        case 3:
            if (level >= 0 && level <= 255 && x >= 0 && x < 640 && y >= 0 && y < std::min(480, r.height))
                frame[std::size_t(y * 640 + x)] = color(0, level);
            break;
        case 5:
            if (valid) {
                if (cmd.u32(4) != 0x773450) throw std::runtime_error("Unknown tile source at 0x496867");
                map(gfx.memory.bytes(id), x, y);
            }
            break;
        case 6:
            if (valid) {
                if (cmd.u32(4) != 0x672d80) throw std::runtime_error("Unknown light source at 0x4969a2");
                fog(gfx.memory.bytes(id));
            }
            break;
        case 8:
            if (!valid) break;
            if (id != 0x85a760) throw std::runtime_error("Unknown image at 0x49641c");
            if (w < 0 || w * h > int(s.grid_85a760.size())) throw std::runtime_error("Invalid image at 0x496427");
            for (int j = 0; j < h; ++j)
                run(std::span(s.grid_85a760).subspan(std::size_t(j * w)), w, x, y + j, 8, 0, 0);
            break;
        case 10: {
            const auto value = gfx.palette.pairs.u16(4 * 257 * (level == -1 ? 1 : level));
            if (level == -1) draw_selection(frame, r.height, x, y, w, h, value, &r);
            else draw_corners(frame, r.height, x, y, w, h, value);
            break;
        }
        case 11: r.height = y; break;
        case 13: remap = y; break;
        case 14: box(x, y, w, h, level); break;
        case 15: glow(x, y, w, h, color(0, level)); break;
        case 16: glow(x, y, w, h, color(0, level), true); break;
        case 17: ray(x, y, w, h, cmd.i16(20), cmd.i16(22), level); break;
        case 18: r.minimum = x; r.maximum = y; break;
        case 19: fade(x, y); break;
        case 20:
            if (valid) points(gfx.memory.bytes(id));
            break;
        default: break; // 0x4966f5
        }
    }
};
}

// 0x498500: short corner marks. The bottom row is y+h-1, but
// the right column is x+w. Reject the whole box at either limit.
void draw_corners(Frame& frame, int height, int x, int y, int w, int h, std::uint16_t value) {
    if (x < 0 || x + w >= 640 || y < 0 || y + h >= height) return;
    const int right = x + w, bottom = y + h - 1;
    auto dot = [&](int px, int py) { frame.at(std::size_t(640 * py + px)) = value; };
    for (int i = 0; i < std::min(5, h / 2); ++i) {
        dot(x, y + i);
        dot(right, y + i);
        dot(x, bottom - i);
        dot(right, bottom - i);
    }
    for (int i = 0; i < std::min(6, w / 2); ++i) {
        dot(x + i, y);
        dot(x + i, bottom);
        dot(right - i, y);
        dot(right - i, bottom);
    }
}

// 0x498050. Clipped vertical and horizontal edges exclude the endpoint.
// The interior is rounded up to even coordinates, then shaded in pairs at
// level 2 by the block at 0x4982f0. The first pair can cover an edge.
void draw_selection(Frame& frame, int height, int x, int y, int w, int h, std::uint16_t value,
                    Battlefield* descriptor) {
    if (x >= 640 || y >= height || x + w < 0 || y + h < 0) return;
    const auto left = std::max(0, x), top = std::max(0, y);
    const auto right = std::min(639, x + w), bottom = std::min(height - 1, y + h);
    auto at = [&](int px, int py) -> std::uint16_t& { return frame.at(std::size_t(py * 640 + px)); };
    for (int row = top; row < bottom; ++row) {
        if (x >= 0) at(left, row) = value;
        if (x + w < 640) at(right, row) = value;
    }
    for (int col = left; col < right; ++col) {
        if (y >= 0) at(col, top) = value;
        if (y + h < height) at(col, bottom) = value;
    }
    const int x0 = (left + 1) & ~1, y0 = (top + 1) & ~1;
    if (right - 1 - x0 < 2 || bottom - 1 - y0 < 2) return;
    // 0x4981f3 initializes every scratch pair, even in a small box.
    // Subsequent one-pixel shaded runs can reuse the adjacent word.
    if (descriptor) {
        descriptor->span_level.fill(2);
        descriptor->span_color.fill(value);
    }
    for (int row = y0; row < bottom; ++row) {
        for (int col = x0; col < right; col += 2) {
            for (int i = 0; i < 2; ++i) {
                auto& pixel = at(col + i, row);
                pixel = blend(pixel, value, 2);
            }
        }
    }
}

// 0x495e50 scans for holes, then extends the high index. Each
// allocation consumes one CRT draw for both offset and lifetime.
void Battlefield::emit(ObjectWorld& world, int x, int y, int number) {
    unsigned i = 0;
    for (; number > 0 && i < smoke.size(); ++i) {
        auto& p = smoke[i];
        if (i < count && p.life > 0) continue;
        --number;
        const auto bits = world.random.draw();
        p = {float(x - 3 + int(bits & 7)), float(y), 0.0f, -1.0f, int(((bits >> 6) + 20) & 127), 0};
    }
    count = std::max(count, i);
}

// 0x493f7e and 0x4960f0. The two flips before 0x4752b0 still
// see the last live mission cursor, including its saved pixel runs.
void Battlefield::draw_cursor(LoadingDisplay& display, MissionGraphics& gfx) {
    if (display.pointer_bank_4c4e70) {
        cursor_bank = display.pointer_bank_4c4e70;
        cursor_frame = display.pointer_frame_4c4e74;
        cursor_x = std::int32_t(display.cursor[0]);
        cursor_y = std::int32_t(display.cursor[1]);
        SpriteRenderer draw{*this, *display.back, gfx};
        draw.sprite(gfx.memory.bytes(cursor_bank), std::int32_t(cursor_frame), cursor_x, cursor_y, 8, 0, true);
    }
}

void Battlefield::submit(LoadingDisplay& display, const DrawQueue& queue, MissionGraphics& gfx,
                         const MissionStart& s, ObjectWorld& world, const SetupOptions& options) {
    if (!display.primary) return;
    display.back = display.lock_back();
    display.locked = true; // 0x492c6f
    if (!display.back) throw std::runtime_error("Unported failed back lock at 0x492c7f");
    Renderer draw{{*this, *display.back, gfx, world.tables.fire_colors.bytes}, s, world, options};
    for (unsigned i = 0; i < queue.count; ++i) draw.dispatch(queue.commands.at(i));
    draw_cursor(display, gfx);
    display.copy_back();
}
}
