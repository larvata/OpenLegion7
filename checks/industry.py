"""Compare mine, refinery, foundation, land mine, silo and shield updates."""
from pathlib import Path
import struct
import sys
from probe import BASE, child
from tables import compare


class Industry:
    source = "industry.s"
    buffered_trace = (0x2000000, 160)

    def prepare(self, app, boot, mapped):
        for i, line in enumerate(child(child(app, "data"), "gametext.txt").read_bytes().splitlines()):
            struct.pack_into("<80s", mapped, 0x85ef60 - BASE + 80*i, line)
        for i in range(16384):
            struct.pack_into("<I", mapped, 0x77b770-BASE+4*i, (i % 128 << 16) | (i >> 7))
        start = BASE + len(mapped)
        count = 0

        def case(kind, *, owner=1, action=0, timer=0, stock=1, working=0, carry=75,
                 tick=1, delta=4, speed=3, power=0, ore=((0, 0),), hp=300 << 16,
                 frame=15, delay=1, dirty=0, camera=42, side=0, x=48, y=39, block=0):
            nonlocal count
            count += 1
            rule = 0x4bb7b8 + 516 * kind - BASE
            dims = struct.unpack_from("<4h", mapped, rule)
            update, = struct.unpack_from("<I", mapped, rule + 40)
            b = bytearray(224)
            for at, value in ((0, owner), (4, kind), (8, 1), (16, side), (24, x), (28, y),
                              (32, dims[side]), (36, dims[side+2]), (44, frame), (48, delay),
                              (60, 0x1234), (68, 333), (72, -62), (76, -132), (84, hp),
                              (88, 300), (104, action), (108, timer), (148, update),
                              (160, stock), (164, working), (168, carry)):
                struct.pack_into("<i", b, at, value)
            deposits = [(x+dx)*128+y+1+dy for dx, dy in ore]
            mapped.extend(struct.pack("<I6h4H", speed, tick, delta, power, dirty, camera, block,
                                      *(deposits + [16383] * (4-len(deposits)))))
            mapped.extend(b)

        for kind in (1, 3, 4, 14, 16, 17):
            for owner in (1, 2):
                for action in (0, 1, 2, 5):
                    for timer in (3, 4, 5):
                        case(kind, owner=owner, action=action, timer=timer)
        case(1, timer=2)
        case(16, frame=30)
        for dx in range(-4, 5):
            for dy in range(-4, 5):
                case(3, ore=((dx, dy),))
        for ore in ((), ((2, 2), (-2, -2), (-2, 2)), ((1, 0), (0, 3)), ((0, -2), (0, 2))):
            for tick in range(4):
                case(3, ore=ore, tick=tick, stock=992, carry=79)
        for x, y in ((1, 1), (2, 2), (124, 124), (125, 125)):
            for dx, dy in ((0, 0), (1, 1), (-1, -1), (-2, 2)):
                if x + dx >= 0 and x + dx < 128 and y + 1 + dy < 128:
                    case(3, ore=((dx, dy),), x=x, y=y)
        for hp in ((100 << 16) - 1, 100 << 16, 300 << 16):
            for stock in (0, 999, 1000, 1001):
                for camera in (28, 29, 49, 50):
                    case(3, stock=stock, side=1, camera=camera, hp=hp, working=1)
        for power in (0, 1, 10, 73, 74, 75, 150):
            for tick in (0, 6, 7, 38, 39, 42, 43, 44, 62, 63):
                case(4, stock=100, power=power, tick=tick, frame=7, timer=20)
        for timer in (-185, -3, -2, 0, 3, 4, 20):
            for stock in (0, 1, 7, 8, 9, 100):
                case(4, stock=stock, timer=timer, working=1, camera=50)
        for block in (0, 1):
            case(4, action=1, timer=3, block=block)
        for hp in (0, 1, (300 << 16) - 1, 301 << 16):
            for action in (0, 5):
                case(17, hp=hp, delta=7, action=action)
        for kind in (3, 4, 16):
            for delay in (4, 5):
                for dirty in (0, 1):
                    for stock in (0, 1, 2):
                        case(kind, stock=stock, frame=31, delay=delay, dirty=dirty)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "industry", Industry())
