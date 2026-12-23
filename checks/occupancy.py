"""Compare the ground and air marks left by 0x451b00 at both map edges."""
from pathlib import Path
import struct
import sys

from tables import compare


class Occupancy:
    source = "occupancy.s"
    buffered_trace = (0x1000000, 96)

    def prepare(self, app, boot, mapped):
        rows = bytearray()
        for x in (0, 127):
            for y in range(128):
                for wide, mark, flying in ((1, 0, 0), (1, 7, 0), (0, 0, 0), (1, 0, 1), (1, 8, 1)):
                    rows.extend(struct.pack("<5B", x, y, wide, mark, flying))
        struct.pack_into("<I", boot, 0x80000, len(rows) // 5)
        boot[0x80004:0x80004 + len(rows)] = rows


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "occupancy", Occupancy())
