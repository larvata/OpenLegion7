"""Exercise both building services, the staggered unit scan and completion."""
from pathlib import Path
import struct
import sys
from probe import BASE, child
from tables import compare


class Repair:
    source = "repair.s"
    buffered_trace = (0x3000000, 64)

    def prepare(self, app, boot, mapped):
        for i, line in enumerate(child(child(app, "data"), "gametext.txt").read_bytes().splitlines()):
            struct.pack_into("<80s", mapped, 0x85ef60 - BASE + 80*i, line)
        count, start = 0, BASE + len(mapped)

        def case(kind, *, team=1, action=0, time=0, last=15, tick=0, order=2, cash=100,
                 need=50, hp=20, tag=899, owner=None, active=1, wrong=False, x=48, y=52):
            nonlocal count
            count += 1
            b = bytearray(224)
            for at, value in ((0, team), (4, kind), (8, 1), (0x18, 48), (0x1c, 52),
                              (0x20, 4), (0x24, 3), (0x68, action), (0x6c, time), (0x94, 0x458b40)):
                struct.pack_into("<i", b, at, value)
            mapped.extend(struct.pack("<iIhh", cash, tick, need, last))
            mapped.extend(b)
            unit = 0 if (kind == 12) != wrong else 13
            for i in range(16):
                u = bytearray(1744)
                struct.pack_into("<hh", u, 0, team if owner is None else owner, unit)
                struct.pack_into("<hiH", u, 0xe, 0, (hp << 16) + i*100, 100)
                struct.pack_into("<h", u, 12, active)
                struct.pack_into("<ii", u, 0x18, (x << 21) + i, (y << 21) + i)
                struct.pack_into("<h", u, 0x62, order)
                struct.pack_into("<h", u, 0x656, tag)
                mapped.extend(u)

        for kind in (8, 12):
            for team in (1, 2):
                for tick in range(8):
                    case(kind, team=team, tick=tick+56, order=tick)
                for time in (3, 4, 5):
                    case(kind, team=team, action=1, time=time)
            for cash in (-1, 0, 1, 4, 9, 10, 29, 30, 40):
                case(kind, cash=cash)
            for hp in (69, 70, 76, 99, 100, 101):
                case(kind, hp=hp)
            for x in (47, 48, 51, 52):
                for y in (51, 52, 54, 55, 56):
                    case(kind, x=x, y=y)
            for last in (-1, 0, 1, 7, 8):
                case(kind, last=last)
            case(kind, tag=900)
            case(kind, wrong=True)
            case(kind, need=51)
            case(kind, need=-1)
            case(kind, active=0)
            case(kind, owner=0)
            case(kind, owner=2)
            case(kind, action=2)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "repair", Repair())
