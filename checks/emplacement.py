"""Check the original emplacement callback, shot allocations, sound and sight."""
from pathlib import Path
import struct
import sys
from probe import BASE, LOAD
from tables import compare


class Emplacement:
    source = "emplacement.s"
    buffered_trace = (0x4000000, 128)

    def prepare(self, app, boot, mapped):
        # Record the arguments to the channel player after positional attenuation.
        struct.pack_into("<Bi", mapped, 0x6f6b0, 0xe9, LOAD + 32 + 1024 - 0x46f6b5)
        for cell in range(16384):
            struct.pack_into("<I", mapped, 0x77b770-BASE+cell*4, ((cell & 127) << 16) | (cell >> 7))
            mapped[0x6e0e80-BASE+cell] = cell % 197 + 1
        start = BASE + len(mapped)
        count = 0

        def case(kind=10, side=0, *, index=0, tick=0, dt=4, power=0, target=-1, busy=0,
                 spot=0, fast=0, tag=0, heading=0, desired=0, sweep=0, pause=0, remain=0,
                 free=2, scale=1, light=16, x=47, y=54, flags=0, points=(), active=1):
            nonlocal count
            count += 1
            mapped.extend(struct.pack("<II12H", tick, count & 1023, index, dt, power, spot,
                                      fast, free, scale, light, len(points), x, y, 0))
            b = bytearray(224)
            for at, value in ((0, 2), (4, kind), (8, 1), (0x10, side), (0x18, x), (0x1c, y),
                              (0x20, 2), (0x24, 3), (0x3c, 14), (0x44, 93), (0x84, busy),
                              (0x8c, target), (0x94, 0x45a520), (0xc4, heading), (0xc8, desired),
                              (0xcc, sweep), (0xd0, pause), (0xd4, remain), (0xd8, flags)):
                struct.pack_into("<i", b, at, value)
            mapped.extend(b)
            units = bytearray(4*1744)
            for i, (team, dx, dy) in enumerate(points):
                offset = i*1744
                struct.pack_into("<h", units, offset, team)
                struct.pack_into("<h", units, offset+12, active)
                struct.pack_into("<h", units, offset+0x654, tag)
                struct.pack_into("<ii", units, offset+0x18, ((x+1)*32+dx)*65536+25,
                                 ((y+1)*32+dy)*65536+97)
            mapped.extend(units)

        for kind in (10, 22):
            for side in range(2):
                for i in range(32):
                    case(kind, side, index=i, heading=i, desired=12, remain=i % 4, dt=i % 5)
                for i in (0, 5, 15):
                    for sweep in range(2):
                        for n in (-1, 0, 1):
                            case(kind, side, index=i, pause=126+4*i+n, sweep=sweep)
                for d in (0, 34, 35, 36, 48, 63, 64, 65, 300, 301, 500, 501):
                    case(kind, side, points=[(1, d, 0)])
                for team in (0, 1, 2, 3, 90, 91, 92, 99):
                    for target in (-1, 0):
                        case(kind, side, points=[(team, 81, -37)], target=target)
                for tag in (120, 121):
                    for spot in range(2):
                        case(kind, side, points=[(1, -37, 35)], tag=tag, spot=spot)
                        case(kind, side, points=[(1, -37, 35)], tag=tag, spot=spot, target=0)
                case(kind, side, points=[(1, 72, -15), (1, 48, 48), (3, -48, -48), (1, 70, 0)])
                case(kind, side, points=[(1, 99, 0)], power=1)
                case(kind, side, points=[(1, 99, 0)], tick=1)
                case(kind, side, points=[(1, 99, 0)], active=0)
                case(kind, side, points=[(1, 99, 0)], target=0, active=0)
            for dx, dy in ((56, -1), (-57, 1), (50, 73), (-88, -33), (0, 80), (0, -100)):
                for busy in (-2, 0, 1, 15):
                    for fast in (0, 1):
                        case(kind, 1, points=[(1, dx, dy)], busy=busy, fast=fast)
            for free in range(3):
                for scale in (1, 2):
                    for light in (3, 210, 65532):
                        case(kind, 1, points=[(1, 129, 73)], free=free, scale=scale, light=light)
            for x, y in ((1, 1), (3, 124), (126, 2), (125, 125)):
                case(kind, 1, points=[(1, -96, 0)], x=x, y=y)
            case(kind, 1, points=[(1, 35, 60)], flags=1)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "emplacement", Emplacement())
