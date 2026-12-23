"""Compare packed sprite runs, RGB565 conversion and both scratch arrays."""
from pathlib import Path
import struct
import sys
from probe import BASE
from tables import compare


class FireSpan:
    source = "fire_span.s"
    buffered_trace = (0x4000000, 144)

    def prepare(self, app, boot, mapped):
        mapped[0x497840 - BASE] = 0xc3  # after filling descriptor +0xa3c
        cases = [(x, y, length) for x in (0, -1, -3, 637, 638, 639)
                 for y in (0, 479) for length in (256, 5, 3, 1, 0, 641)]
        cases.extend((12, y, 64) for y in (-1, 480))
        struct.pack_into("<I", boot, 0x80000, len(cases))
        for i, args in enumerate(cases):
            struct.pack_into("<hhHH", boot, 0x81000 + 8*i, *args, (i*8191 + 0x738c) & 65535)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "fire-span", FireSpan())
