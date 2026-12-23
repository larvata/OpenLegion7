"""Compare VehicleShoot and its ground-order caller in the installed PE."""
from pathlib import Path
import struct
import sys
from probe import BASE, child
from tables import compare


def prepare_shots(app, mapped):
    data = child(app, "data")
    for i, line in enumerate(child(data, "gametext.txt").read_bytes().splitlines()):
        struct.pack_into("<80s", mapped, 0x85ef60 - BASE + 80*i, line)
    for name, addr in (("tox", 0x9e5000), ("toy", 0x9e3c00), ("w1ox", 0x9d93d0),
                       ("w1oy", 0x9de410), ("w2ox", 0x9d6bd0), ("w2oy", 0x9dbc00)):
        raw = child(data, name + ".bin").read_bytes()
        mapped[addr-BASE:addr-BASE+len(raw)] = raw
    # 0x41376a..0x414a1e. The silent driver still records channel ownership.
    channels = (6,1,4,4,5,2,1,1,6,1,1,1,1,3,3,3,3,1,2,5,5,1,1,3,1,1,6,6,4,4,
                2,5,5,6,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,6,3,6,6,6,2,3,2,6,6,5,
                2,4,6,6,1,2,1,2,1,2,1,5,6,5,6,6,6,6)
    struct.pack_into("<78I", mapped, 0x719fd0-BASE, *channels)


class Weapon:
    source = "weapon.s"
    buffered_trace = (0x4000000, 256)

    def prepare(self, app, boot, mapped):
        prepare_shots(app, mapped)
        start = BASE + len(mapped)
        count = 0

        def case(kind=4, weapon=15, *, order=0, aim=1, side=0, dx=105, dy=-32, dt=4, flags=1024,
                 reload=0, previous=0, burst=0, wait=0, rank=0, speed=0, state=1, hp=100,
                 frame=32, sequence=0, turret=8, hull=13, offset=0, active=1, hidden=0,
                 turn=0, x=1603, y=1216, radius=150, limit=0, job=0, shooter=1,
                 back=(52, 44), moved=0, floor=0, block=0, occupant=0, old=0, cursor=0, resume=2):
            nonlocal count
            count += 1
            tx, ty = x+dx, y+dy
            mapped.extend(struct.pack("<IIi10h", count * 13, frame, sequence, order, dt,
                                      tx, ty, limit, job, floor, block, occupant, old))
            for n in range(2):
                u = bytearray(1744)
                for at, val in ((0, 2 if n else shooter), (2, 6 if n else kind), (4, side), (12, active if n else 1),
                                (0x14, 120), (0x40, tx if aim == 0 else -1), (0x42, ty if aim == 0 else -1),
                                (0x46, 0 if aim == 2 else -1), (0x48, 1 if aim == 1 else -1),
                                (0x4c, offset), (0x4e, -offset), (0x62, 3), (0x64, resume), (0x6a, back[0]), (0x6c, back[1]),
                                (0x6e, state), (0x70, turn), (0x92, radius), (0x94, weapon), (0x96, 38),
                                (0x98, reload), (0x9a, previous), (0xae, rank), (0xd6, 2), (0x654, hidden if n else 0),
                                (0x82, -1), (0x63e, cursor), (0x642, moved), (0x5ec, 2),
                                (0x5ee, 51 if old else -1), (0x616, 39 if old else -1),
                                (0x670, wait), (0x676, burst), (0x684, speed), (0x6a2, 7)):
                    struct.pack_into("<h", u, at, val)
                for at, val in ((0x10, (hp if n else 45) << 16), (0x18, ((tx if n else x) << 16)+0x9807),
                                (0x1c, ((ty if n else y) << 16)+0x3373), (0x34, (hull << 16)+3200),
                                (0x50, (turret << 16)+333), (0x74, 120 << 16), (0x688, flags)):
                    struct.pack_into("<i", u, at, val)
                mapped.extend(u)
            b = bytearray(224)
            for at, val in ((0, 2), (4, 6 if block == 4 else 10), (8, active),
                            (0x18, 51 if block == 4 else tx >> 5), (0x1c, 39 if block == 4 else ty >> 5),
                            (0x20, 3), (0x24, 2), (0x54, 100 << 16)):
                struct.pack_into("<i", b, at, val)
            mapped.extend(b)

        for kind in range(39):
            for side in (0, 1):
                for angle in (0, 19, 46, 63):
                    case(kind, 2 if angle & 1 else 15, side=side, dx=131-angle*6, dy=35-angle,
                         hull=angle, x=1600+angle, speed=angle & 1, wait=14)
                for dt in (0, 1, 7):
                    case(kind, flags=0, dt=dt, turn=dt & 1, turret=(kind*5+dt) % 64, dx=-90)
        for weapon in (2, 15, 18, 20, 31, 33, 34, 35, 38, 39, 40, 43):
            for aim in (0, 1, 2):
                for shift in (-490, 85, 429):
                    case(8, weapon, aim=aim, dx=shift, frame=33, offset=9, reload=-5)
                    case(33, weapon, aim=aim, dx=shift, rank=1, hull=23, order=1, state=8)
                    case(36, weapon, aim=aim, dx=shift, rank=0, hull=47, order=1, state=9)
        for amount in (0, 1, 2, 3):
            case(17, 39, burst=amount)
        for wait in (0, 1, 12, 13):
            case(16, 15, wait=wait)
        for distance in (30, 179, 180, 181):
            for reload in (-1, 0, 1, 2, 29, 30):
                for prev in (29, 30):
                    case(37, 35, reload=reload, previous=prev, dx=distance, dy=0, frame=33)
        for side in (0, 1):
            for sequence in range(-2, 20):
                case(6, 18, side=side, sequence=sequence, limit=sequence & 1)
        for order in (0, 1):
            for aim in (1, 2):
                case(order=order, aim=aim, active=0)
                case(order=order, aim=aim, hp=-1)
                case(order=order, aim=aim, flags=2048)
                case(order=order, aim=aim, hidden=121)
                case(order=order, aim=aim, shooter=0 if not order else 2)
        for state in (1, 6, 8, 9):
            for dx in (224, 225, 226, 450, 451):
                case(order=1, aim=0, state=state, dx=dx, dy=0)
        for job in (0, 3):
            for dx in (64, 384):
                case(order=1, flags=8, job=job, dx=dx)
        for home in ((-1, 5), (128, 16), (50, 38), (52, 40), (48, 44), (52, 39), (50, 1)):
            for block in (0, 1, 4):
                for old in (0, 1):
                    case(order=1, state=9, aim=0, floor=1, back=home, block=block, old=old,
                         cursor=19, shooter=2 if block == 4 else 1)
        for occupant in (1, 2):
            for kind in (4, 6, 8):
                case(kind, order=1, state=9, aim=0, floor=1, block=1, occupant=occupant)
        for kind in (4, 6, 17, 19, 33):
            for hull in (2, 8, 24, 31):
                for dx, dy in ((-1, -1), (0, 0), (5, 5), (7, -6)):
                    for dt in (0, 1, 7):
                        case(kind, order=1, state=9, aim=0, floor=1, moved=1, dt=dt, hull=hull, rank=1,
                             x=1616+dx, y=1232+dy, block=4, back=(57, 44))
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "weapon", Weapon())
