"""Exercise the original factory callback, including the two spawn searches."""
from pathlib import Path
import struct
import sys

from probe import BASE, child
from tables import compare


class Production:
    source = "production.s"
    buffered_trace = (0x3000000, 64)

    def prepare(self, app, boot, mapped):
        for i, line in enumerate(child(child(app, "data"), "gametext.txt").read_bytes().splitlines()):
            struct.pack_into("<80s", mapped, 0x85ef60 - BASE + 80*i, line)
        start = BASE + len(mapped)
        count = 0

        def case(unit, *, owner=1, action=2, time=0, level=0, cash=200000, limit=0,
                 factory=3, quantity=1, rally=-1, terrain=1, power=0, tick=0,
                 occupied=0, openings=(), slot=0, tail=0, player=1):
            nonlocal count
            count += 1
            buildings = bytearray(0xe0*3)
            for at, value in ((0, owner), (4, factory), (8, 1), (0x18, 48), (0x1c, 52),
                              (0x20, 4), (0x24, 3), (0x68, action), (0x6c, time),
                              (0x70, 60), (0x94, 0x459a80), (0xa4, unit), (0xa8, quantity),
                              (0xac, rally), (0xb0, rally+4)):
                struct.pack_into("<i", buildings, at, value)
            for k in (1, 2):
                struct.pack_into("<iii", buildings, 0xe0*k, owner, 16, 1)
                struct.pack_into("<i", buildings, 0xe0*k + 0xa0, int(slot >= k))
            ground = bytearray([terrain])*16384
            for x, y in openings:
                for dx in range(-1, 2):
                    for dy in range(-1, 2):
                        ground[(x + dx)*128 + y + dy] = 1
            mapped.extend(struct.pack("<II8H", cash, tick, level, limit, power, owner,
                                      occupied, tail, player, 0))
            mapped.extend(buildings)
            mapped.extend(ground)

        for owner in (1, 2):
            for kind in (-1, 0, 1, 2, 13, 19, 20, 26, 33, 38, 42):
                case(kind, owner=owner)
            for kind in range(27, 33):
                for level in range(6):
                    case(kind, owner=owner, level=level)
            for slot in range(3):
                case(12, owner=owner, slot=slot)
            for kind in (39, 40, 41):
                case(kind, owner=owner, factory=11)
        for action in (0, 1, 2, 904):
            for time in (0, 4, 5):
                for cash in (0, 200000):
                    case(4, action=action, time=time, cash=cash)
        for order in (1, 2, 4):
            for tail in (0, 2, 3):
                case(8, quantity=order, rally=62, tail=tail)
        for cells in ((), ((45, 55),), ((49, 57),), ((60, 50),), ((35, 41),), ((61, 40),)):
            case(6, terrain=0, openings=cells)
        for tick in range(9):
            case(3, power=1, time=1, tick=tick)
        for limit in (7, 8, 89, 90):
            for owner in (1, 2):
                case(4, limit=limit, owner=owner)
        case(3, occupied=1)
        case(3, terrain=2)
        case(3, player=2)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "production", Production())
