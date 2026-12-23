"""Exercise the PE's unit draw function table with synthetic bank handles."""
from pathlib import Path
import struct
import sys

from probe import BASE
from tables import compare


class UnitDraw:
    source = "unit_draw.s"
    buffered_trace = (0x3000000, 128)
    types = tuple(range(44))
    banks = (0x804064, 0x8046e0, 0x762f58, 0x66cdb4, 0x75ed44,
             0x66cda8, 0x85304c, 0x83a4b8, 0x8574f0, 0x6dd2e4, 0x70d824,
             0x71b320, 0x70e360,
             0x6dd2e8, 0x70db70, 0x6dd2e0, 0x716d60, 0x70da48, 0x6e5c20,
             0x803110, 0x672d44, 0x8056c4, 0x8042f8, 0x71a164, 0x6ccad4,
             0x6dd178, 0x804308, 0x70d850, 0x67fd90, 0x77b4d0, 0x803434,
             0x804330, 0x7568c4, 0x66cdb0, 0x71b3b4, 0x66d900, 0x672d70,
             0x83a3f8, 0x7166b0, 0x6dd2d4, 0x6e5c40, 0x6683bc, 0x6724a0,
             0x70db1c, 0x6ccf00, 0x804300, 0x75ed4c, 0x6df0f4, 0x66cd2c)

    def prepare(self, app, boot, mapped):
        for addr in self.banks:
            struct.pack_into("<I", mapped, addr - BASE, addr)
        for at in range(80 * 32):
            struct.pack_into("<h", mapped, 0x9e5000 - BASE + at * 2, at % 89 - 44)
            struct.pack_into("<h", mapped, 0x9e3c00 - BASE + at * 2, at % 59 - 29)
        start = BASE + len(mapped)
        count = 0

        def unit(kind, angle, pose, *, side=0, x=130, y=114, order=0, flags=0,
                 players=3, flash=0, last=0, fade=0, lift=0, moving=False, banner=0, timer=0):
            nonlocal count
            count += 1
            row = bytearray(0x6d0)
            for offset, value in ((0, 1), (2, kind), (4, side), (12, 1), (0x62, order),
                                  (0x98, timer), (0x652, bool(fade)), (0x654, fade), (0x656, pose),
                                  (0x65e, 1), (0x660, 2), (0x662, 3), (0x664, 4), (0x670, flash), (0x680, banner)):
                struct.pack_into("<h", row, offset, value)
            for offset, value in ((0x18, (x + 160) << 16), (0x1c, (y + 192) << 16),
                                  (0x34, (63 - angle) << 16), (0x50, angle << 16),
                                  (0x38, lift), (0x2c, moving * 0x16000), (0x30, moving * -0x8000),
                                  (0x67c, 2), (0x688, flags)):
                struct.pack_into("<I", row, offset, value & 0xffffffff)
            mapped.extend(struct.pack("<HH", players, last))
            mapped.extend(row)

        for kind in self.types:
            for side in range(2):
                for angle in range(64):
                    unit(kind, angle, -1, side=side, flash=angle & 1, lift=angle * 4003)
                for pose in (-1, 0, 1, 7, 11, 19, 99, 899, 900, 907, 914, 915, 916, 917, 918, 919, 920):
                    unit(kind, pose & 63, pose, side=side, flash=3, banner=1)
                if 33 <= kind <= 38 or kind == 43:
                    for pose in range(20):
                        unit(kind, 27, pose, side=side, timer=30 + (pose & 1))
                if kind == 16:
                    for pose, order, flash in ((-1, 0, 13), (-1, 0, 14), (-1, 0, 3),
                                               (-1, 0, 5), (99, 3, 1), (99, 0, 1), (-1, 0, 15)):
                        unit(kind, 40, pose, side=side, order=order, flash=flash)
            for x in (-177, -176, -109, -108, -97, -96, -91, -90, -81, -80, -61, -60, -51, -50,
                      -39, -38, -32, -1, 0, 543, 544, 575, 576, 639, 640, 671, 672, 735, 736):
                unit(kind, 11, 0, x=x)
            for y in (-132, -131, -75, -74, -66, -65, -62, -61, -59, -58, -49, -48, -39, -38, -36,
                      -35, -33, -32, -1, 0, 415, 416, 447, 448, 479, 480, 511, 512, 575, 576):
                unit(kind, 47, 99, y=y)
            for flags in (0, 1, 4, 12, 0x40, 0x401, 0x4000, 0x8000):
                for fade in (0, 1, 19, 20, 55, 120, 127):
                    unit(kind, 35, 5, flags=flags, fade=fade, moving=True, lift=65536)
            for order in (12, 13, 14, 15):
                for players in (1, 3):
                    unit(kind, 23, 99, order=order, players=players, lift=35288)
        for angle in range(64):
            for pose in (-2, -1, 0, 11, 99, 899, 900, 914, 915):
                unit(20, angle, pose, side=1, flash=1)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "unit-draw", UnitDraw())
