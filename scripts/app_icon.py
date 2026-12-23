#!/usr/bin/env python3
"""Make a macOS icon from the largest icon in the user's legion.exe.

Usage: python3 scripts/app_icon.py LEGION_EXE OUTPUT.icns
Needs iconutil from macOS. The result contains original artwork, so keep
it in build/ and out of the repository.
"""
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path


def icons(d):
    """Yield the bytes of each RT_ICON resource."""
    pe = struct.unpack_from("<I", d, 0x3c)[0]
    count, optional = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    sections = [struct.unpack_from("<IIII", d, pe + 24 + optional + 40 * i + 8) for i in range(count)]

    def offset(rva):
        for virtual, start, raw, at in sections:
            if start <= rva < start + max(virtual, raw):
                return at + rva - start
        raise ValueError(f"Address {rva:#x} is outside the sections")

    root = offset(struct.unpack_from("<I", d, pe + 24 + 96 + 16)[0])

    def walk(table, wanted=None):
        named, ids = struct.unpack_from("<HH", d, root + table + 12)
        for i in range(named + ids):
            name, target = struct.unpack_from("<II", d, root + table + 16 + 8 * i)
            if wanted is not None and name != wanted:
                continue
            if target & 0x80000000:
                yield from walk(target & 0x7fffffff)
            else:
                rva, size = struct.unpack_from("<II", d, root + target)
                yield d[offset(rva):offset(rva) + size]

    return walk(0, 3)


def decode(icon):
    """Return the width and top-down RGBA rows of a palette icon."""
    header, width, height, _, bits, compression = struct.unpack_from("<IiiHHI", icon)
    height //= 2  # the colour image and the transparency mask
    if width != height or bits not in (1, 4, 8) or compression:
        raise ValueError("Unsupported icon format")
    colours = struct.unpack_from("<I", icon, 32)[0] or 1 << bits
    pixels = header + 4 * colours
    stride, mask_stride = (width * bits + 31) // 32 * 4, (width + 31) // 32 * 4
    mask = pixels + stride * height
    if len(icon) < mask + mask_stride * height:
        raise ValueError("Truncated icon")
    rows = []
    for y in reversed(range(height)):
        row = []
        for x in range(width):
            byte = icon[pixels + y * stride + x * bits // 8]
            index = byte >> (8 - bits - x * bits % 8) & ((1 << bits) - 1)
            blue, green, red = icon[header + 4 * index:header + 4 * index + 3]
            clear = icon[mask + y * mask_stride + x // 8] >> (7 - x % 8) & 1
            row.append((0, 0, 0, 0) if clear else (red, green, blue, 255))
        rows.append(row)
    return width, rows


def trim(width, rows, margin=2):
    """Center the visible pixels in a square with a small clear margin."""
    ys = [y for y in range(width) if any(p[3] for p in rows[y])]
    xs = [x for x in range(width) if any(row[x][3] for row in rows)]
    if not ys:
        raise ValueError("The icon is empty")
    wide, high = xs[-1] - xs[0] + 1, ys[-1] - ys[0] + 1
    side = max(wide, high) + 2 * margin
    out = [[(0, 0, 0, 0)] * side for _ in range(side)]
    left, top = (side - wide) // 2, (side - high) // 2
    for y in range(high):
        out[top + y][left:left + wide] = rows[ys[0] + y][xs[0]:xs[-1] + 1]
    return side, out


def scale(width, rows, size):
    """Average the covered area, which keeps enlarged pixels sharp."""
    spans = []
    for i in range(size):
        begin, end = i * width, (i + 1) * width  # in 1/size source pixels
        spans.append([(p, min(end, (p + 1) * size) - max(begin, p * size))
                      for p in range(begin // size, (end - 1) // size + 1)])
    out = bytearray()
    for down in spans:
        out.append(0)  # PNG filter type
        for across in spans:
            total = [0, 0, 0, 0]
            for y, high in down:
                for x, wide in across:
                    *colour, alpha = rows[y][x]
                    weight = high * wide * alpha
                    for c in range(3):
                        total[c] += colour[c] * weight
                    total[3] += weight
            out += bytes([round(c / total[3]) for c in total[:3]] if total[3] else [0, 0, 0])
            out.append(round(total[3] / (width * width)))
    return bytes(out)


def png(size, data):
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(data, 9)) + chunk(b"IEND", b""))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    # Most pixels first, then most colours.
    best = max(icons(Path(sys.argv[1]).read_bytes()),
               key=lambda i: (struct.unpack_from("<i", i, 4)[0], struct.unpack_from("<H", i, 14)[0]))
    original, rows = decode(best)
    width, rows = trim(original, rows)
    images = {size: png(size, scale(width, rows, size)) for size in (16, 32, 64, 128, 256, 512, 1024)}
    with tempfile.TemporaryDirectory(suffix=".iconset") as folder:
        for size in (16, 32, 128, 256, 512):
            Path(folder, f"icon_{size}x{size}.png").write_bytes(images[size])
            Path(folder, f"icon_{size}x{size}@2x.png").write_bytes(images[2 * size])
        subprocess.run(["iconutil", "-c", "icns", folder, "-o", sys.argv[2]], check=True)
    print(f"Made {sys.argv[2]} from a {original}x{original} icon")


if __name__ == "__main__":
    main()
