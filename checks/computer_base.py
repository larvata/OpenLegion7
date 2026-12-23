"""Compare base selection and the caller at 0x447d80."""
from pathlib import Path
import struct
import sys
from probe import BASE
from tables import compare


class ComputerBase:
    source = "computer_base.s"
    buffered_trace = (0x2000000, 96)

    def prepare(self, app, boot, mapped):
        for i in range(16384):
            struct.pack_into("<I", mapped, 0x77b770-BASE + 4*i, (i % 128 << 16) | (i >> 7))
        start = BASE + len(mapped)
        count = 0
        for seed in (0, 1, 2, 3, 5, 11, 16, 29, 63, 149, 551, 1023):
            for mode in (0, 1, 2):
                for owner in (2, 3, 5):
                    for side in (0, 1):
                        # The last two have only a small square of available land.
                        terrain = (seed+owner+side) % 5
                        mapped.extend(struct.pack("<I6H", seed, mode, owner, side, terrain,
                                                  (seed*7+12) % 113, (seed*11+4) % 111))
                        count += 1
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "computer-base", ComputerBase())
