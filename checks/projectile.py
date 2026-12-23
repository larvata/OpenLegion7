"""Compare sorted shots, target checks and damage at the original entry points."""
from pathlib import Path
import struct
import sys
from probe import BASE
from weapon import prepare_shots
from tables import compare


class Projectile:
    source = "projectile.s"
    motion = special = edges = False
    buffered_trace = (0x4000000, 256)

    def prepare(self, app, boot, mapped):
        # Stop command 14 at its shared completion block.
        mapped[0x4460ea - BASE] = 0xc3
        prepare_shots(app, mapped)
        for cell in range(16384):
            struct.pack_into("<I", mapped, 0x77b770-BASE+cell*4, ((cell & 127) << 16) | (cell >> 7))
            mapped[0x6e0e80-BASE+cell] = cell % 197 + 1
        start = BASE + len(mapped)
        count = 0

        def case(kind=39, path=1, *, aim=1, dt=3, heading=64, x=1600, y=1216, age=0, target=14,
                 hp=100, shield=0, flags=0, mode=3, dx=0, dy=0, hit=0, wall=0, tile=0,
                 team=1, terrain=0, seed=42, rank=0, state=0, delay=1, value=1, progress=0,
                 defense=1, strength=2, job=0, offset=0, dist=80, velocity=0, mark=0, busy=0,
                 home=0, spent=0, threshold=0, nearby=16, alias=0, local=1, attacker=2, shooter=6,
                 carriers=0, protected=0):
            nonlocal count
            count += 1
            # path 0 draws, 1 checks a collision, 2 applies raw damage,
            # 3 runs a label update and draw, 4 receives command 14.
            # Path 5 runs the update dispatcher then draws slot zero if active.
            tower = 0 if aim == 0 else -1
            source = 2 if aim else -1
            mapped.extend(struct.pack("<II18hiI2H", seed, value & 0xffffffff, path, kind, dt, mode,
                                      x, y, heading, age, tower, source, hit, wall, tile, terrain,
                                      delay, defense, strength, job, offset, progress, alias, local))
            for n in range(2):
                b = bytearray(224)
                for at, val in ((0, 2 if not n else team), (4, 10 if not n else (6 if wall else home)),
                                (8, 1), (0x18, 46 if not n else (50 if wall else 49)),
                                (0x1c, 38 if wall and n else 37), (0x20, 1 if wall and n else 2),
                                (0x24, 1 if wall and n else 2), (0x28, mark), (0x54, hp << 16),
                                (0x58, 100), (0x7c, source), (0x80, tower), (0x8c, 1)):
                    struct.pack_into("<i", b, at, val)
                if path == 7 and n:
                    struct.pack_into("<ii", b, 0x18, ((x << 16) + offset) >> 21, y >> 5)
                if self.special:
                    struct.pack_into("<I", b, 0xb4, (protected >> n) & 1)
                mapped.extend(b)
            for n, (owner, kind_u, px, py) in enumerate(((team, 10, x+nearby, y), (team, target, x+dx, y+dy),
                                                         (attacker, shooter, x-dist, y), (attacker, 0, x+12, y+3))):
                u = bytearray(1744)
                named = aim in (1, 3) or not aim
                for at, val in ((0, owner), (2, kind_u), (12, 1), (0x14, 100), (0x28, mark),
                                (0x40, x if aim in (3, 4) else -1), (0x42, y if aim in (3, 4) else -1),
                                (0x46, 1 if aim == 2 else -1), (0x48, 1 if named else -1),
                                (0x62, 3), (0x92, 444), (0xa4, source), (0xa6, tower),
                                (0xae, rank), (0xb0, threshold), (0x656, state if n == 1 else 0),
                                (0x688, flags if n == 2 else shield), (0x6cc, spent)):
                    struct.pack_into("<h", u, at, val)
                for at, val in ((0x10, (hp if n == 1 else 24) << 16), (0x18, (px << 16)+15),
                                (0x1c, (py << 16)+165), (0x2c, velocity if n == 1 else 0),
                                (0x30, busy if n == 2 else 0)):
                    struct.pack_into("<i", u, at, val)
                if self.special:
                    struct.pack_into("<h", u, 0xc2, 0 if (carriers >> n) & 1 else -1)
                    struct.pack_into("<h", u, 0x650, (protected >> n) & 1)
                mapped.extend(u)

        if self.edges:
            # 0x42a6f7 in G6 reads a wall byte at a negative column.
            # Put an active wall on the same cell. Probe both sides of
            # the thumbnail, team balances, chat, counts and key array.
            addresses = (0x8319f0, 0x834910, 0x83491e, 0x83499e, 0x8349ef,
                         0x834a00, 0x834a10, *range(0x834a1c, 0x834a20),
                         *range(0x834a20, 0x834a38),
                         0x834a80, 0x834b07, 0x834b88, 0x834c09, 0x834d0a, 0x834e0b, 0x834f0c,
                         0x834f7f, *range(0x834f80, 0x834f97), 0x834f9f, 0x834fa0, 0x834faf,
                         *range(0x834fb0, 0x834fb7), 0x834ffc, 0x83500d, 0x83502f,
                         *range(0x835030, 0x835037), 0x83503f, 0x835040, 0x835053,
                         0x835054, 0x83505f, 0x835060, 0x83507b, 0x8350cd, 0x8350ce,
                         0x8350cf, 0x8350d0, 0x8350df, 0x8350e0, 0x8350e1, 0x8350e2)
            for address in addresses:
                col, row = divmod(address - 0x8352f0, 128)
                for kind in (2, 18):
                    for value in (0, 4, 4 << 8, 4 << 16, 4 << 24, 0x02015986):
                        case(kind, 7, x=48, y=32 * row + 16, offset=(col - 1) << 21,
                             value=value, wall=1, hit=1, aim=1, dx=76)
            struct.pack_into("<II", boot, 0x80000, count, start)
            return

        if self.special:
            # Path 6 prepares state normally left by a firing unit, a
            # flag carrier or the preceding draw.
            for angle in range(64):
                for speed in (0, 0x2001, 0x10000, 0x2ffff):
                    case(16, 6, dt=angle % 8, heading=angle, dx=(angle-32)*5, dy=angle-22,
                         seed=angle+41, value=speed, mode=angle % 4, progress=0xfe000)
            for dx in (-1, 0, 1, 2, 7, 8, 9, 14, 15, 16, 17, 35):
                for dy in (-12, -11, -5, 1, 2, 8):
                    for nearby in (dx, -200):
                        case(16, 6, dt=1, dx=dx, dy=dy, nearby=nearby, heading=17, value=0x2000,
                             progress=0x100000, protected=dx & 3, age=1, dist=77)
            for kind in (16, 17, 19, 44):
                for x in (1183, 1215, 1216, 1247, 1248, 1249, 1600, 1951, 1952, 2015, 2016):
                    for dt in (0, 1, 3, 7):
                        case(kind, 6, x=x, dt=dt, heading=3, mode=dt % 4, nearby=29, dx=50)
            for age in (0, 1, 7, 12, 26, 49, 100, 160):
                for angle in range(0, 256, 13):
                    for aim in (0, 1):
                        case(34, 6, aim=aim, dt=angle % 8, age=age, heading=angle, dx=93,
                             value=0 if angle % 4 else 3, seed=age+angle, offset=0x120,
                             defense=angle % 2, strength=(angle >> 1) % 2, progress=age & 1)
            for dist in (16, 20, 35, 63, 100):
                for aim in (0, 1):
                    for dx in (-16, 0, 16):
                        case(34, 6, aim=aim, dt=1, age=76, heading=64, dx=dx, dist=dist, value=0)
            for tile in (0, 0x490, 0x491, 0x492, 0x49b, 0x49c, 0x49d):
                for team in (1, 2):
                    for carriers in (0, 1, 4, 15):
                        for side in (1, 2, 0x33):
                            case(44, 6, dt=7, team=team, hit=side, tile=tile, carriers=carriers,
                                 x=1601, y=1220, dx=25, nearby=28 if carriers else 19)
            struct.pack_into("<II", boot, 0x80000, count, start)
            return

        if self.motion:
            for kind in (2, 15, 18, 20, 31, 33, 38, 40, 41, 42, 43):
                for angle in range(0, 256, 5):
                    case(kind, 5, dt=angle % 8, heading=angle, dx=160, seed=angle+7, offset=0x8000,
                         age=angle % 25 if kind != 2 and angle % 3 else 0, shooter=16 if angle % 7 == 0 else 6)
                for dx in (-1, 0, 17, 24, 40, 121):
                    for dt in (1, 3, 7):
                        case(kind, 5, dx=dx, dt=dt, wall=1, seed=dx+16)
                        case(kind, 5, dx=dx, dt=dt, terrain=3, wall=64, seed=dx+19)
                for x in (1247, 1248, 1249, 1951, 1952):
                    case(kind, 5, x=x, dx=210, dt=0)
                for age in (1, 89, 98, 99, 100, 139, 140):
                    case(kind, 5, age=age, dx=200, dt=3, value=19)
            for seed in range(32):
                case(31, 5, dx=0, seed=seed, wall=1)
                case(2, 5, dx=0, seed=seed, wall=1)
            struct.pack_into("<II", boot, 0x80000, count, start)
            return

        for kind in (35, 39):
            for angle in range(0, 256, 5):
                for aim in (0, 1):
                    case(kind, 0, aim=aim, heading=angle, dt=angle % 8, dx=60, age=angle % 73,
                         seed=1020+angle, offset=0x7fff)
            for x in (1279, 1280, 1281, 1282, 1600, 1918, 1919, 1920, 1921):
                for age in (0, 99, 139):
                    case(kind, 0, x=x, age=age, dx=100)
        for kind in (2, 15, 18, 20, 31, 33, 34, 35, 38, 39, 40, 41, 42, 43):
            for aim in range(5):
                for target in (0, 14, 20):
                    case(kind, aim=aim, target=target, hit=1, shield=64, busy=1, rank=1, mode=aim % 4)
                case(kind, aim=aim, wall=1, hit=1, x=1617, y=1232)
                case(kind, aim=aim, hp=1, delay=0, hit=1, job=2, flags=1152, threshold=5)
            for dist in (10, 35, 36, 37, 492, 493):
                case(kind, dist=dist, defense=4, flags=128, terrain=3 if dist == 10 else 0)
        for dx in (-65, -64, -63, -23, -22, -21, -20, -18, -17, -16, -1, 0, 1, 16, 17, 18, 19, 63, 64, 65):
            for aim in (1, 3, 4):
                case(35, aim=aim, dx=dx, nearby=dx, tile=997, flags=1024, offset=0x4000)
        for x in (1580, 1581, 1599, 1600, 1619, 1620):
            for hit in (0, 1):
                case(35, x=x, aim=2, hit=hit)
        for seed in range(125):
            case(18, seed=seed, delay=seed & 1)
        for aim in (0, 1, 2):
            for target in (6, 14):
                for hp in (1, 15, 17, 100):
                    for value in (-0x1800000, 0, 0x130000, 0x640000, 0x1000000):
                        case(path=2, aim=aim, hp=hp, value=value, delay=0, target=target,
                             job=2 if aim == 1 else 1, threshold=5, seed=5)
                    for state in (500, 501, 915, 916):
                        case(path=2, aim=aim, hp=hp, value=0x1400000, delay=0, target=target,
                             shield=1024, state=state, mark=state & 1, spent=1)
        for reward in (*range(13), 999):
            for age in (0, 31, 270, 298):
                case(28, 3, value=reward, age=age)
        for alias in (0, 1, 2):
            for busy in (0, 1):
                case(42, aim=0, alias=alias, busy=busy, shield=64)
        for path in (2, 4):
            for aim in (0, 1, 2):
                for local in (1, 2):
                    for progress in (3, 4):
                        for value in (0x40000, 0x1400000):
                            case(path=path, aim=aim, target=6, hp=18, value=value, delay=0, seed=5,
                                 offset=0x234567, shield=1024, threshold=5, progress=progress, local=local)
        for cell in range(48, 56):
            for tile in (997, 998):
                case(35, aim=4, x=cell * 32 + 4, y=39 * 32 + 4, tile=tile)
        for attacker in range(90, 100):
            for aim in (1, 2):
                case(path=2, aim=aim, hp=1, value=0x120000, delay=0, attacker=attacker, threshold=5)
        for label in range(500, 551):
            case(28, 3, value=label)
        struct.pack_into("<II", boot, 0x80000, count, start)


class Shots(Projectile):
    motion = True


class SpecialEffects(Projectile):
    special = True


class StrayShots(Projectile):
    edges = True


if __name__ == "__main__":
    modes = {"--special": SpecialEffects, "--shots": Shots, "--edges": StrayShots}
    probe = modes[sys.argv[3]]() if len(sys.argv) > 3 else Projectile()
    compare(sys.argv[1], Path(sys.argv[2]), "projectile", probe)
