"""Compare each call to 0x438fb0, including the frontier before backtracking."""
from pathlib import Path
import random
import struct
import sys
from probe import BASE
from tables import compare


class GroundPath:
    source = "ground_path.s"
    buffered_trace = (0x5000000, 160)

    def prepare(self, app, boot, mapped):
        count = 0
        start = BASE + len(mapped)

        def case(x, y, tx, ty, *, order=1, slots=0, kind=4, state=1, radius=100,
                 obstacles=(), occupants=(), enemy=-1, building=-1, terrain=1, goal=1,
                 influence=0, mines=(), mine_team=1, valid=1):
            nonlocal count
            count += 1
            unit = bytearray(0x6d0)
            for at, v in ((0, 1), (2, kind), (12, 1), (0x46, building), (0x48, enemy),
                          (0x40, tx*32 if enemy == building == -1 else -1),
                          (0x42, ty*32 if enemy == building == -1 else -1),
                          (0x62, 5), (0x64, order), (0x6e, state), (0x92, radius),
                          (0xd4, 1), (0xd6, -1), (0xda, x), (0xdc, y), (0xde, tx), (0xe0, ty),
                          (0x5aa, 23), (0x5e4, 8)):
                struct.pack_into("<h", unit, at, v)
            grid = bytearray([terrain])*16384
            occ = bytearray(16384)
            tiles = bytearray(32768)
            own = bytearray(16384)
            for a, b in obstacles:
                grid[a*128+b] = 0
            for a, b, slot in occupants:
                occ[a*128+b] = slot
            for a, b in mines:
                at = a*128+b
                struct.pack_into("<H", tiles, 2*at, 997+(a & 1))
                own[at] = 0xa0 | mine_team
            grid[128*tx+ty] = goal
            mapped.extend(struct.pack("<4H", slots, influence, valid, count))
            mapped.extend(unit + grid + occ + tiles + own)

        for slot in range(14):
            case(28, 18, 92, 90, slots=slot)
        for a, b in ((0, 0), (0, 127), (127, 0), (127, 127), (65, 65), (80, 56), (42, 41)):
            case(65, 65, a, b)
            case(a, b, 65, 65, order=2, radius=32)
        wall = [(64, y) for y in range(10, 114)]
        for state in (1, 6, 9):
            for influence in (0, 4, 9999):
                case(50, 64, 80, 64, obstacles=wall, state=state, influence=influence)
        for kind in (1, 4, 13):
            for slot in range(1, 7):
                case(50, 40, 58, 40, kind=kind, occupants=[(52, 40, slot)])
            case(40, 50, 42, 50, kind=kind, goal=2)
            for team in (1, 2):
                case(50, 40, 58, 40, kind=kind, mines=[(51, 40), (52, 40)], mine_team=team)
        for valid in (0, 1):
            for radius in (0, 31, 32, 33, 200):
                case(39, 51, 52, 51, order=2, radius=radius, valid=valid, building=1,
                     goal=0, obstacles=[(x, y) for x in range(50, 54) for y in range(50, 53)])
                case(45, 45, 56, 53, order=2, radius=radius, valid=valid, enemy=1,
                     occupants=[(56, 53, 2)])
        case(48, 20, 66, 20, terrain=0)
        case(48, 20, 66, 20, obstacles=[(64, y) for y in range(128)])
        # A single corridor doubles back twice. Backtracking reaches the
        # 299-word stop even though the goal cell was found.
        corridor = {(x, y) for x in range(2, 125) for y in (3, 6, 9)}
        corridor.update(((124, 4), (124, 5), (2, 7), (2, 8)))
        case(2, 3, 124, 9, obstacles=[(x, y) for x in range(128) for y in range(128)
                                     if (x, y) not in corridor])
        rng = random.Random(0x438fb0)
        for i in range(24):
            case(9, 9, 105, 100, obstacles=[(x, y) for x in range(128) for y in range(128)
                                          if rng.randrange(100) < 10 + i*2])
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "ground-path", GroundPath())
