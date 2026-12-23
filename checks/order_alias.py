"""The 0x423f70 kept-order path with campaign pixel arguments at 0x4241c2."""
from pathlib import Path
import struct
import sys

from probe import BASE
from tables import compare


class OrderAlias:
    source = "order_alias.s"
    buffered_trace = (0x1000000, 32)

    def prepare(self, app, boot, mapped):
        start = BASE + len(mapped)
        count = 0
        for x, y in ((1420, 1932), (1420, 1931), (1439, 1951), (1453, 1111),
                     (908, 2700), (908, 3212), (1804, 2700), (1036, 524),
                     (268, 3596), (1292, 268), (652, 1548), (268, 2444)):
            for terrain in (0, 1, 2, 255):
                for unit in (0, 1, 255):
                    for ground in (0, 1):
                        count += 1
                        mapped.extend(struct.pack("<HHBBBB", x, y, terrain, unit, ground, 0))
        # Zero-filled records reached by G3, G6, G7, G13, B3, B4 and B15. The first
        # byte rejects the order without reading the occupancy map.
        for x, y in ((3468, 2700), (2188, 2828), (2060, 396), (1164, 1164),
                     (2188, 1676), (2188, 780), (1036, 3596), (2188, 2700)):
            for ground in (0, 1):
                count += 1
                mapped.extend(struct.pack("<HHBBBB", x, y, 0, 0, ground, 0))
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "order-alias", OrderAlias())
