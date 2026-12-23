"""Original Shift-G and Ctrl-Shift-S handlers with memory-backed CRT output."""
from pathlib import Path
import struct
import sys
from tables import compare


class ScreenCapture:
    source = "screen_capture.s"
    buffered_trace = (0x3000000, 96)

    def prepare(self, app, boot, mapped):
        cases = []
        for depth in (1, 0):
            for num, shift, ctrl, g, s in ((0, 0, 0, 1, 0), (1, 0, 1, 1, 1),
                                          (2, 1, 0, 0, 1), (3, 1, 1, 0, 0),
                                          (8, 1, 0, 1, 0), (99, 1, 1, 0, 1),
                                          (100, 1, 1, 0, 1), (999, 1, 1, 1, 1),
                                          (32767, 1, 1, 1, 1), (65535, 1, 0, 1, 1)):
                stream = 0x18a0fc if num == 100 else 0x4d98e8
                cases.append((depth, stream, num, shift, ctrl, g, s))
        cases.append((1, 0, 101, 1, 0, 1, 0))  # BMP open failure
        struct.pack_into("<II", boot, 0x80000, len(cases), 0x181000)
        for i, fields in enumerate(cases):
            struct.pack_into("<II5H", boot, 0x81000+i*18, *fields)
        struct.pack_into("<12I", boot, 0x82000, 0x200000, 0, 0,
                         31, 11, 5, 63, 5, 6, 31, 0, 5)
        # Include the extra row at +0x96000, with a distinctive 565 ramp.
        for i in range(640*481):
            struct.pack_into("<H", boot, 0x100000+i*2, (i*3331 + i//640) & 0xffff)
        for i in range(768):
            boot[0x83000+i] = (i*37 + 81) & 255


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "screen-capture", ScreenCapture())
