"""Run actual dispatcher 0x496140 and compare full RGB565 images and scratch words."""
from pathlib import Path
import struct
import sys

from tables import compare


class SurfaceCommands:
    source = "surface_commands.s"
    buffered_trace = (0x4000000, 224)

    def prepare(self, app, boot, mapped):
        cases = []
        for height in (0, 1, 416, 480):
            for strength in (-128, -1, *range(18), 32767):
                cases.append((19, height, 7, strength, 0, 0))
        for x, y in ((0, 0), (321, 245), (-16, 22), (512, -4), (639, 479),
                     (630, 410), (675, 570), (220, 12), (1, 112)):
            for radius, phase in ((1, 0), (3, 1), (6, -3), (17, 63), (32, 64),
                                  (59, 159), (96, 255), (112, 512), (123, 32767)):
                cases.append((16, 416 if x == 630 else 480, x, y, radius, phase))
        for radius in (59, 123, 126, 127, 158, 181):
            for kind in (15, 16):
                for strength in (1, 13, 16):
                    cases.append((kind, 480, 321, 200, radius, strength))
        for i in range(18):
            cases.append((20, 480, 0, 0, 0, 0))
        struct.pack_into("<I", boot, 0x80000, len(cases))
        for i, args in enumerate(cases):
            at = 0x81000 + 276 * i
            struct.pack_into("<6hIHH", boot, at, *args, (0xa57d3219*i+0x1234bacd) & 0xffffffff,
                             (i*813+43) & 65535, (i*44443+137) & 65535)
            for j in range(16):
                x = 21 if i & 1 else 37 * j
                y = 249 if i & 1 else j * 61
                struct.pack_into("<4I", boot, at+20+16*j, x, y, 0x107+j*257, (j+1)*32)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "surface-commands", SurfaceCommands())
