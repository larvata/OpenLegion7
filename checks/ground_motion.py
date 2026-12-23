"""Probe the original per-unit order-6 update 0x44e8d0."""
from pathlib import Path
import struct
import sys
from probe import BASE
from tables import compare


class GroundMotion:
    source = "ground_motion.s"
    buffered_trace = (0x3000000, 64)

    def prepare(self, app, boot, mapped):
        start = BASE + len(mapped)
        count = 0

        def case(kind, angle, *, ticks=4, speed=0, dx=1, dy=0, gap=32, moving=0,
                 cursor=1, length=4, order=1, terrain=0, occupant=0, ground=1,
                 mode=1, error=0, duplicate=0, next_x=44, team=1, phase=3,
                 retries=0, target=-1, building=-1, radius=128):
            nonlocal count
            count += 1
            unit = bytearray(0x6d0)
            x, y = 43, 55
            for offset, value in ((0, team), (2, kind), (12, 1), (0x40, 1664), (0x42, 1760),
                                  (0x44, angle & 0x38), (0x46, building), (0x48, target),
                                  (0x62, 6), (0x64, order), (0x6e, 1), (0x82, -1),
                                  (0x92, radius), (0xae, speed), (0xd0, retries), (0xd4, phase),
                                  (0xd6, 2), (0xd8, mode), (0xda, 42), (0xdc, 55),
                                  (0xde, 52), (0xe0, 55), (0xe2, x), (0xe4, y),
                                  (0xf6, error), (0xf8, cursor), (0x5aa, length),
                                  (0xfa+2*cursor, x), (0x352+2*cursor, y),
                                  (0xfc+2*cursor, x if duplicate else next_x),
                                  (0x354+2*cursor, y), (0x5ac, 3), (0x5ae, -3),
                                  (0x5b0, 1), (0x5b2, 0), (0x5b4, -1), (0x5b6, 1)):
                struct.pack_into("<h", unit, offset, value)
            for offset, value in ((0x18, ((32*x + 16 - gap*dx) << 16) + 144),
                                  (0x1c, ((32*y + 16 - gap*dy) << 16) + 321),
                                  (0x2c, moving*65536), (0x30, moving*-32768),
                                  (0x34, (angle << 16) + 0x3000),
                                  (0x50, ((63 - angle) << 16) + 0x1400), (0x54, angle & 0x38)):
                struct.pack_into("<I", unit, offset, value & 0xffffffff)
            mapped.extend(struct.pack("<4H", ticks, terrain, occupant, ground))
            mapped.extend(unit)

        for kind in (1, 2, 4, 8, 13, 16, 19, 20, 33, 42):
            for angle in range(64):
                for moving in range(2):
                    case(kind, angle, dx=angle % 3 - 1, dy=(angle // 3) % 3 - 1, moving=moving)
            for speed in (-6, 0, 3):
                for gap in range(5):
                    for ticks in (0, 1, 3, 7):
                        case(kind, 16, speed=speed, gap=gap, ticks=ticks)
        for order in (1, 2, 6, 7):
            for length in (0, 1, 2, 3):
                for duplicate in range(2):
                    case(4, 16, length=length, order=order, duplicate=duplicate)
            for next_x in (0, 42, 43, 44, 9999, -1):
                for gap in (0, 17):
                    for retries in (0, 1):
                        case(4, 16, gap=gap, order=order, next_x=next_x, retries=retries)
            for mode in range(2):
                for error in (-2, 0, 3):
                    for gap in (0, 64):
                        case(1, 16, mode=mode, error=error, gap=gap, order=order, cursor=0)
        for kind in (4, 13):
            for occupant in range(7):
                for terrain in (0, 3):
                    for ground in range(5):
                        case(kind, 16, occupant=occupant, terrain=terrain, ground=ground)
        for radius in (20, 95, 100, 120, 130, 200):
            case(2, 16, order=2, radius=radius, gap=0, target=1)
            case(2, 16, order=2, radius=radius, gap=0, building=0)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "ground-motion", GroundMotion())
