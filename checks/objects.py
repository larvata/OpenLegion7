"""Type 29 in the original object table with the installed rules loaded."""
import struct
import sys
from pathlib import Path
from probe import BASE
from tables import TableScenario, compare


def fixture(mode, reduced, frame, first, steps, occupied):
    # Full records. Each target includes a previous attacker and fractional
    # health so a truncated write or an incorrect kill credit is visible.
    buildings = bytearray(0xe0 * 15)
    units = bytearray(0x6d0 * 15)
    slots = bytearray(0x410 * 220)

    def building(i, x, y, hp, owner=1, kind=2, width=2, height=2):
        b = 0xe0 * i
        struct.pack_into("<iii", buildings, b, owner, kind, 1)
        struct.pack_into("<iiii", buildings, b + 0x18, x, y, width, height)
        struct.pack_into("<ii", buildings, b + 0x54, (hp << 16) + 15, 3000)
        struct.pack_into("<ii", buildings, b + 0x7c, 0x12340002, 0x23450003)

    def unit(i, dx, dy, hp, kind=14, state=0, flags=0, disabled=0, owner=1, maximum=1500):
        u = 0x6d0 * i
        struct.pack_into("<hh", units, u, owner, kind)
        struct.pack_into("<h", units, u + 12, 1)
        struct.pack_into("<ih", units, u + 16, (hp << 16) + 19, maximum)
        struct.pack_into("<ii", units, u + 24, ((1600 + dx) << 16) + 65535, ((960 + dy) << 16) + 1)
        struct.pack_into("<hh", units, u + 0xa4, 2, 3)
        struct.pack_into("<h", units, u + 0x656, state)
        units[u + 0x689] = flags
        struct.pack_into("<h", units, u + 0x6cc, disabled)

    building(0, 49, 29, 3000, owner=2, kind=0)
    building(1, 48, 28, 200, owner=2, width=3, height=3)
    building(2, 53, 30, 2000)
    building(3, 57, 29, 1200)
    building(4, 61, 29, 800, owner=2)
    building(5, 64, 31, 2100, width=1, height=1)  # 464 + 48/4
    building(6, 65, 29, 300)
    building(7, 49, 29, 1800)
    building(8, 48, 29, -1)
    building(14, 49, 29, 2100, owner=2)
    unit(0, 0, 0, 1499, flags=4)
    unit(1, 127, 3, 1200, kind=2)
    unit(2, 127, 4, 1200)
    unit(3, 250, 0, 800, owner=2)
    unit(4, 251, 0, 800)
    unit(5, 0, -500, 200, state=501)
    unit(6, -501, 0, 200)
    unit(7, 64, 0, 5, kind=2)
    unit(8, 0, 0, 70, state=915)
    unit(9, 0, 0, 50, kind=3, disabled=1)
    unit(10, 0, 0, 0, kind=4)
    unit(11, 90, 85, 1200, maximum=600)
    unit(12, 0, 0, -1, kind=4)
    unit(13, 32, 64, 25, owner=0)
    unit(14, 0, 0, 10)
    for i in range(220):
        offset = i * 0x410
        slots[offset:offset + 0x410] = bytes([0x55 ^ i]) * 0x410
        struct.pack_into("<i", slots, offset, int(i < occupied))
    # Start from an expired object. The normal allocator is tested separately.
    for offset, value in [(0, 2), (4, 29), (0x10, 1600 << 16), (0x14, 960 << 16),
                          (0x30, 55), (0x5c, first), (0x88, 0), (0x8c, 0), (0xac, 0)]:
        struct.pack_into("<i", slots, offset, value)
    return (struct.pack("<6i", mode, reduced, frame, occupied - 1, steps, 0x3758 + frame) +
            buildings + units + slots)


class ObjectScenario(TableScenario):
    source = "objects.s"

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        cases = [(0, 0, 5, 0, 8, 1), (0, 0, 4, 0, 8, 1), (0, 1, 5, 0, 8, 1),
                 (1, 0, 5, 1, 8, 1), (0, 0, 4, 0, 1, 204), (0, 0, 5, 0, 8, 205)]
        struct.pack_into("<II", boot, 0x81000, BASE + len(mapped), len(cases))
        for arguments in cases:
            mapped.extend(fixture(*arguments))


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "objects", ObjectScenario())
