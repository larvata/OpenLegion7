"""Direct editor sessions at 0x4368a0. File I/O stays in memory in QEMU."""
from pathlib import Path
import struct
import sys
from probe import BASE, child
from tables import compare


class MapEditor:
    source = "map_editor.s"
    buffered_trace = (0x6000000, 192)

    def prepare(self, app, boot, mapped):
        data = child(app, "data")
        for i, line in enumerate(child(data, "gametext.txt").read_bytes().splitlines()):
            struct.pack_into("<80s", mapped, 0x85ef60-BASE + 80*i, line)
        start = BASE + len(mapped)
        for name in ("mapt", "mapo", "mapl", "mapcx", "mapcy", "mapct"):
            payload = child(data, name + ".001").read_bytes()
            mapped.extend(struct.pack("<I", len(payload)))
            mapped.extend(payload)
        inputs = BASE + len(mapped)
        for i in range(128*128):
            struct.pack_into("<H", mapped, 0x773450-BASE + 2*i, i % 3891)
            struct.pack_into("<H", mapped, 0x83e4e0-BASE + 2*i, (i + 63) % 1934)
            struct.pack_into("<I", mapped, 0x7633a0-BASE + 4*i, (i//128 << 16) + i % 128)
            mapped[0x8352f0-BASE+i] = 1
        count = 0

        def frame(*keys, x=84, y=93, left=0, right=0, prev=0, shift=0, ctrl=0):
            nonlocal count
            count += 1
            mapped.extend(struct.pack("<12h", x, y, left, right, prev, shift, ctrl,
                                      len(keys), *keys, *([0] * (4-len(keys)))))

        for x, y in ((11, 19), (12, 18), (12, 19), (555, 434), (556, 434), (555, 435)):
            frame(x=x, y=y)
        frame(0x33)
        frame(0x3b)
        frame(0x3b, x=350, y=100)
        frame(0x39)
        frame(left=1)
        frame(prev=1)
        frame(left=1)
        for backward in (False, True):
            for alternate in (False, True):
                if alternate:
                    frame(0x39)
                a, b = (8, 3) if backward else (3, 8)
                frame(x=12 + a*32, y=19 + a*32, right=1)
                frame(x=12 + b*32, y=19 + b*32, right=1)
                frame()
                frame(left=1, x=482, y=362)
                frame(0x32)
        for scan in (0x33, 0x34, 0x34, 0x33, 0x30, 0x32, 0x31, 0x33):
            frame(scan)
        for key in (2, 3, 3, 3, 2):
            frame(key)
            frame(4)
            frame(4, x=450, y=183)
            frame(5, x=450, y=183)
            frame(5)
        frame(4)
        frame(4, y=419)
        frame(0xb)
        frame(0x1e)
        frame(shift=1)
        frame(left=1, shift=1)
        frame(left=1, shift=1, x=54, y=20)
        frame(0x1d, left=1, shift=1)
        frame(right=1)
        frame(ctrl=1)
        frame(ctrl=1, right=1)
        frame(ctrl=1, right=1)
        frame(right=1, x=54, y=20)
        frame(0x13)
        frame(0x18)
        frame(0xf)
        frame(0x1f, 1)
        frame(0x1f, 0xd0, 0x1c)
        frame(0x26, 0xc8, 0x1c)
        frame(0xf)
        frame(0x2e)
        frame(0x18)
        frame(0x3e, 0x44)
        for i in range(44):
            frame(0x18, 0x10, 0x34, 0x11, shift=i & 1)
            frame(0x19, 0x1e, 0x33, 0x30, shift=1 - (i & 1))
            frame(0xd, 0x1f)
        frame(0xc)
        frame(0x3e)
        frame(0x2d)
        frame(1, shift=1)
        struct.pack_into("<III", boot, 0x80000, count, inputs, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "map-editor", MapEditor())
