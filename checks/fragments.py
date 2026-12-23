"""Exercise fragmentation, burning figures and trails in the original effect callback loop."""
from pathlib import Path
import struct
import sys
from tables import compare


class Fragments:
    source = "fragments.s"
    buffered_trace = (0x4000000, 192)

    def prepare(self, app, boot, mapped):
        mapped[0x18af2] = 0xc3  # return after 0x431040
        cases = [(terrain, mode, camera, seed) for terrain in (0, 3)
                 for mode in (1, 2, 3) for camera, seed in ((40, 1022), (0, 42), (50, 129))]
        struct.pack_into("<I", boot, 0x80000, len(cases))
        for n, args in enumerate(cases):
            struct.pack_into("<4H", boot, 0x81000+8*n, *args)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "fragments", Fragments())
