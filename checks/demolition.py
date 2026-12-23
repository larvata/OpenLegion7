"""Trace removal, damaged terrain, reports and the queued demolition path."""
from pathlib import Path
import struct
import sys
from probe import BASE
from tables import compare
from weapon import prepare_shots


class Demolition:
    source = "demolition.s"
    buffered_trace = (0x4000000, 192)

    def prepare(self, app, boot, mapped):
        prepare_shots(app, mapped)
        # One controlled variant of type 22 has a hole and apron tiles.
        at = 0x4bb7b8-BASE + 516*22 + 56 + 200
        struct.pack_into("<h", mapped, at, -1)
        struct.pack_into("<2h", mapped, at + 40, 6, 7)
        for i in range(16384):
            struct.pack_into("<I", mapped, 0x77b770-BASE+4*i, (i % 128 << 16) | (i >> 7))
        start = BASE + len(mapped)
        count = 0

        def case(kind, action=2, *, side=0, team=1, terrain=0, mode=3, game=2, delay=0,
                 camera=40, other=0, remaining=1, hq=0, active=1, wreck=0, tile=0, edge=0,
                 alert=0, computer=1):
            nonlocal count
            dims = struct.unpack_from("<4h", mapped, 0x4bb7b8-BASE+516*kind)
            width, height = dims[side], dims[side + 2]
            count += 1
            mapped.extend(struct.pack("<I18H", count * 187, action, kind, team, side, terrain, mode, game, delay,
                                      camera, other, remaining, hq, active, wreck, tile, edge, alert, computer))
            for n in range(3):
                row = bytearray(224)
                if n == 1 or other:
                    for at, val in ((0, team), (4, kind), (8, active if n == 1 else int(other == n+1)),
                                    (16, side), (24, 48), (28, 39), (32, width), (36, height),
                                    (0x54, -10), (0x58, 500), (0x8c, -1)):
                        struct.pack_into("<i", row, at, val)
                mapped.extend(row)

        for kind in range(23):
            for side in (0, 1):
                for action in (0, 1, 2):
                    for terrain in (0, 3):
                        case(kind, action, side=side, terrain=terrain, team=1+side, hq=kind == 0,
                             other=3 if terrain else 0, remaining=1+side, wreck=side)
        for tile in (*range(0x1072, 0x1089), *range(0x10bb, 0x10d2), 0x470, 0x484, 0x48e):
            case(6, tile=tile, edge=tile)
            case(6, tile=tile, edge=0x109d + (tile & 31))
        for team in (1, 2):
            for alert in (0, 1, 2):
                for remaining in (1, 3):
                    case(0, hq=1, team=team, alert=alert, remaining=remaining)
            for delay in (0, 1):
                for mode in (0, 1, 2, 3):
                    case(0, team=team, game=1, delay=delay, mode=mode)
                    case(10, team=team, delay=delay, mode=mode, computer=mode & 1)
                    case(2, team=team, delay=delay, mode=mode, camera=2, wreck=200)
                    case(3, team=team, delay=delay, mode=mode, active=0, other=1)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "demolition", Demolition())
