"""Compare clipped light gradients, including 0x49bfd0 recursive bolts."""
from pathlib import Path
import struct
import sys
from tables import compare


class Ray:
    source = "ray.s"
    buffered_trace = (0x4000000, 192)

    def prepare(self, app, boot, mapped):
        cases = []
        for x, y in [(30, 10), (0, 0), (1, 0), (0, 1), (639, 479), (638, 480), (639, 0),
                     (850, -100), (-1, 1), (-20, 240), (50, 481), (390, -13), (650, 460),
                     (720, 512), (17, 17), (-11, 480), (-190, -47), (979, 37)]:
            for a, b in [(0, 16), (7, 2), (15, 0), (3, 11)]:
                cases.append((x, y, 30, 10, a, b))
                cases.append((30, 10, x, y, b, a))
        for dx, dy in ((1, 0), (0, 1), (-5, 1), (-133, -64), (9, 240), (300, 244), (-260, 190)):
            cases.append((4321, 240, 321+dx, 240+dy, 1, 15))
        struct.pack_into("<I", boot, 0x80000, len(cases))
        for i, args in enumerate(cases):
            struct.pack_into("<6h2HI", boot, 0x81000+20*i, *args, (i*523+43) & 65535,
                             (i*10703+19) & 65535, 24234*i+19)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "ray", Ray())
