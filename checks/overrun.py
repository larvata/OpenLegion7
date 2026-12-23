"""Check 0x454690 against the original overrun, cloak and mine operations."""
from pathlib import Path
import struct
import sys
from probe import BASE
from tables import compare
from weapon import prepare_shots


class Overrun:
    source = "overrun.s"
    buffered_trace = (0x4000000, 192)

    def prepare(self, app, boot, mapped):
        prepare_shots(app, mapped)
        start = BASE + len(mapped)
        count = 0

        def case(kind=4, *, enemy=2, target=14, tile=20, move=1, dx=24, dy=0,
                 col=1, row=0, center=0, second=False, cloak=0, fade=0, flags=0,
                 hp=100, dt=2, order=0, queue=0, x=50, y=36, unit=0, active=1):
            nonlocal count
            count += 1
            cell = x * 128 + y
            target_cell = (x + col) * 128 + y + row
            other = 2 - unit
            if second:
                second_cell = (x - 1) * 128 + y
                marker = other + 1
            else:
                second_cell = cell
                marker = center
            mapped.extend(struct.pack("<II8H", count*23, count*9, unit, queue, dt, cell, tile,
                                      target_cell, second_cell, marker))
            for n in range(3):
                u = bytearray(1744)
                self_unit = n == unit
                for at, v in ((0, 1 if self_unit else enemy), (2, kind if self_unit else target),
                              (12, 1 if self_unit else active), (0x14, 120), (0x62, order), (0x8c, 77),
                              (0xa4, -1), (0xa6, -1), (0x652, cloak), (0x654, fade)):
                    struct.pack_into("<h", u, at, v)
                px = x * 32 + 16 + (0 if self_unit else (dx if n == 1 else -23))
                py = y * 32 + 16 + (0 if self_unit else dy)
                for at, v in ((0x10, (hp if self_unit else 40) << 16),
                              (0x18, (px << 16)+0xf123), (0x1c, (py << 16)+0x80),
                              (0x2c, int(move == 1)), (0x30, -int(move == 2)), (0x688, flags)):
                    struct.pack_into("<i", u, at, v)
                mapped.extend(u)

        for kind in range(39):
            for move in (0, 1, 2):
                case(kind, move=move, second=True)
                case(kind, move=move, tile=0x3e5, queue=1)
                case(kind, move=move, col=0, dx=49, unit=2)
                case(target=kind, move=move, dx=30)
        for col in (-1, 0, 1):
            for row in (-1, 0, 1):
                for dist in (0, 2, 29, 30, 31, 63):
                    for enemy in (1, 2):
                        case(col=col, row=row, enemy=enemy, dx=col*dist, dy=row*dist,
                             active=int(dist != 29))
        for center in (1, 2, 3):
            for dist in (5, 30, 31, 255):
                case(dx=dist, center=center)
        for col in (-3, -2, -1, 0, 1, 2, 3):
            for fade in (0, 1, 3, 125, 127):
                for hp in (40, 41):
                    for enemy in (1, 2):
                        for flags, order in ((0, 0), (0, 3), (8, 0)):
                            case(cloak=1, fade=fade, hp=hp, enemy=enemy, flags=flags,
                                 order=order, col=col, dt=3)
        for x, y in ((0, 0), (127, 127), (0, 127), (126, 0)):
            case(x=x, y=y, col=-1 if x == 127 else 1, cloak=1, fade=127, tile=0x3e6)
        for x in (1, 2, 3):
            for y in (0, 1, 2):
                case(x=x, y=y, tile=0x3e5, queue=1)
        for x in range(48, 56):
            for tile in (0x3e4, 0x3e5, 0x3e6, 0x3e7):
                for unit in (0, 2):
                    for queue in (0, 1):
                        case(x=x, queue=queue, unit=unit, tile=tile, hp=4, move=0, fade=77)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "overrun", Overrun())
