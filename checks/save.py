"""Compare original save streams, loaded fields and the first post-load frames."""
from pathlib import Path
import re
import struct
import sys
from live_loop import LiveScenario
from probe import BASE
from tables import compare


def ranges(mapped):
    # Independently recover the pushes before fwrite/fread. This keeps
    # the test's layout and order independent of save_layout.inc.
    def collect(start, end, target):
        result = []
        pattern = rb"\x56(\x6a.|\x68....)\x6a\x01\x68(....)\xe8(....)"
        for call in re.finditer(pattern, mapped[start - BASE:end - BASE], flags=re.DOTALL):
            if start + call.end() + int.from_bytes(call[3], "little", signed=True) == target:
                result.append((int.from_bytes(call[2], "little"), int.from_bytes(call[1][1:], "little")))
        return result
    fields = collect(0x4322a3, 0x433980, 0x49d090)
    if len(fields) != 310 or fields != collect(0x433bff, 0x43540c, 0x49c980):
        raise ValueError("Unexpected state file calls")
    return fields


class SaveScenario(LiveScenario):
    buffered_trace = (0x6000000, 144)
    frames = 124
    labels = (b"Extended trial label with bytes", b"G1", b"", b"missing", b"unavailable", b"Field test", b"Radar")
    slots = (3, 0, 9, -3, 1, 7, 4)

    def __init__(self, variant):
        self.variant = variant
        self.source = "save_live.s" if variant == 5 else "save.s"

    def prepare(self, app, boot, mapped):
        if self.variant == 5:
            super().prepare(app, boot, mapped)
        self.stage_slot(boot, mapped)

    def stage_slot(self, boot, mapped):
        case = self.variant
        for i, (address, length, flags) in enumerate((
                (0x5000000, 0x300000, 0x142), (0x5400000, 0x300000, 0x142),
                (0x5000000, 0x239d7a, 0x141), (0x5400000, 0, 0x141),
                (0x5800000, 0x300000, 0x142), (0x5800000, 0x239d7a, 0x141))):
            struct.pack_into("<7I", boot, 0xd0100 + 32*i, address, length, address, flags, 0, 0, 0x300000)
        struct.pack_into("<iI", boot, 0xd0070, self.slots[case], case)
        struct.pack_into("<64s", boot, 0xd0080, self.labels[case])
        for j, (address, size) in enumerate(ranges(mapped)):
            struct.pack_into("<II", boot, 0xd1000 + 8*j, address, size)
            if case in (0, 2):
                for i in {*range(min(5, size)), size - 1, size // 2}:
                    mapped[address - BASE + i] = (j*31 + i*17 + 45) & 255
        if case == 5:
            return

        def put(address, fmt, *values):
            struct.pack_into("<" + fmt, mapped, address - BASE, *values)
        put(0x83a404, "I", 0x23456789)
        put(0x4af678, "I", 0)
        put(0x668cce, "H", 0)
        put(0x83e4d0, "I", 2)
        for base, stride, kinds, high, callbacks in (
                (0x67fe10, 0x6d0, (2, 3, 8, 9), 0x6e5b38, (0xc8, 0xcc)),
                (0x805df0, 0xe0, (1, 3, 4, 5), 0x83a402, (0x94,)),
                (0x71b600, 0x410, (4, 11, 29, 13), 0x804310, (0x98, 0x9c, 0xa0))):
            put(high, "h", 2 if case in (0, 2) else -1)
            for i, kind in enumerate(kinds):
                put(base + i*stride, "HH" if base == 0x67fe10 else "II", i != 1, kind)
                for pos in callbacks:
                    put(base + i*stride + pos, "I", 0x1234a000 + i*256 + pos)


if __name__ == "__main__":
    for case in range(7):
        compare(sys.argv[1], Path(sys.argv[2]), "save", SaveScenario(case))
