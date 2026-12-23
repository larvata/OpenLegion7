"""Compare smoke and light pairs on a deterministic 640 by 480 surface."""
from pathlib import Path
import struct
import sys
from probe import BASE
from tables import compare


class ParticleLight:
    source = "particle_light.s"
    buffered_trace = (0x4000000, 192)

    def prepare(self, app, boot, mapped):
        # Return after the descriptor's three lookup tables have been filled.
        mapped[0x4977db - BASE] = 0xc3
        cases = []
        for i in range(165):
            x = (-8, -1, 0, 1, 2, 3, 4, 5, 625, 635, 638, 639, 640, 646, 231)[i % 15]
            y = (7, 400, -2, 0, 200, 414, 478, 480, 485, 5, 160)[i // 15]
            # Smoke crosses all four edges, reuses holes, saturates
            # the array and then ages to zero without new allocations.
            count = 525 if i == 80 else (2 if i < 70 else 0)
            if i == 81:
                count = 32
            cases.append((x, y, 1+i % 20, i % 22, (i*8911+0x3aff) & 65535, count,
                          (1, 100, 628, 339)[i % 4], (7, 315, 419, 480)[i // 4 % 4]))
        struct.pack_into("<I", boot, 0x80000, len(cases))
        for i, row in enumerate(cases):
            struct.pack_into("<4h4H", boot, 0x81000+i*16, *row)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "particle-light", ParticleLight())
