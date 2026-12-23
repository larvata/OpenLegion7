"""Run local-player input through the original 0x45f3a0 and all its callees."""
from pathlib import Path
import re
import struct
import sys
from probe import BASE
from tables import compare
from weapon import prepare_shots


class PlayerControls:
    source = "player_controls.s"
    buffered_trace = (0x7000000, 384)

    def __init__(self, focus="select"):
        self.focus = focus

    def prepare(self, app, boot, mapped):
        prepare_shots(app, mapped)
        for i in range(16384):
            struct.pack_into("<I", mapped, 0x7633a0-BASE + 4*i, (i >> 7 << 16) | (i & 127))
        table = BASE + len(mapped)
        fields = Path(__file__).with_name("player_fields.inc").read_text()
        if self.focus == "blocked":
            fields += Path(__file__).with_name("group_fields.inc").read_text()
        offset = {}
        length = 0
        for addr, width in re.findall(r"FIELD\((0x\w+), (\d+),", fields):
            address, n = int(addr, 16), int(width)
            mapped.extend(struct.pack("<II", address, n))
            offset[address] = length
            length += n
        if self.focus == "blocked":
            # 0x424497 reads unit 799's X and Y from the message queue.
            mapped.extend(struct.pack("<II", 0x7d4158, 8))
            offset[0x7d4158] = length
            length += 8
        if self.focus == "indoor":
            slices = Path(__file__).with_name("indoor_fields.inc").read_text()
            for row in re.findall(r"^SLICE\((.*)\)$", slices, re.M):
                addr, _, _, *size = row.split(",")
                address = int(addr, 16)
                n = int(size[0], 16) if size else 0x98
                mapped.extend(struct.pack("<II", address, n))
                offset[address] = length
                length += n
            # Both grids already appear in player_fields.inc.
            offset[0x70ef10] = offset[0x70e620] + 0x70ef10 - 0x70e620
            offset[0x848510] = offset[0x8464f0] + 0x848510 - 0x8464f0
        mapped.extend(bytes(8))
        start = BASE + len(mapped)
        count = 0
        focus = "select"

        def case(action="click", x=128, y=96, *, anchor=None, shift=0, primary=-1, members=(),
                 units=(), building=-1, owner=1, side=0, fog=1, terrain=0, key=-1, group=(),
                 cx=10, cy=20, origin=(0, 0), hidden=0, full=0, redraw=0, label=9,
                 mode=0, command=2, tracking=1, choice=0, point=(128, 96), control=0, radar=0,
                 spotted=0, land=1, tile=15, width=0, placing=6, quality=2, old=(-1, -1),
                 surface=0, occupant=0, cash=100000, close=True, sight=None, capacity=2,
                 region=None, level=1, state=0, repair=0, hp=45, shown=True, available=(), products=(),
                 page=1, slide=50, hover=-1, delta=(8, 46), jam=False, extra=(), num=0,
                 enabled=True, locked=False, discount=0, upgrades=0, ticks=4, missiles=0, deficit=0,
                 picker=-1, old_type=-1, frame=0, alive=True, position=None,
                 map_kind=None, reserved=None, formation=None):
            nonlocal count
            if self.focus != focus:
                return
            data = bytearray(length)

            def word(addr, value, n=0):
                struct.pack_into("<H", data, offset[addr]+2*n, value & 65535)

            def dword(addr, value):
                struct.pack_into("<I", data, offset[addr], value & 0xffffffff)

            def fill(addr, n, value):
                data[offset[addr]:offset[addr]+n] = bytes([value])*n

            count += 1
            for addr in (0x668ccc, 0x75ba10, 0x803c40, 0x71667c):
                word(addr, 1)
            for addr in (0x716674, 0x66d418, 0x858514):
                word(addr, -1)
            for addr, value in (
                (0x834f88, 2), (0x6df0f8, 3), (0x4c1db8, label), (0x7168ce, cx), (0x71693e, cy),
                (0x80315c, 20), (0x7166a4, 13), (0x7733ae, 424), (0x7733b2, 10),
                (0x85e76a, origin[0]), (0x85e768, origin[1]), (0x70db34, terrain),
                (0x66d3f0, x), (0x66d3f2, y), (0x716632, shift), (0x67fdbc, key),
                (0x66cd84, action in ("press", "hold")), (0x754fa0, action in ("hold", "click")),
                (0x8056c0, action == "right"), (0x66d3f4, action == "right-held"),
                (0x8564e0, hidden), (0x78bd70, primary), (0x6dd208, 40 if full else len(members)),
                (0x83a3f4, 2), (0x6729b0, 6), (0x6e5b38, len(units)-1), (0x83a402, int(building >= 0)-1)
            ):
                word(addr, value)
            for addr, val in ((0x8042fc, tracking), (0x834f90, mode), (0x4e12d4, choice),
                              (0x4e0d5c, point[0]), (0x4e1578, point[1]), (0x803154, control),
                              (0x71a2d8, radar), (0x66cdc8, 4), (0x66d194, 4), (0x762f60, 640),
                              (0x85e774, 480), (0x859580, 2), (0x4e164c, 7), (0x77b762, 8)):
                word(addr, val)
            if mode:
                word(0x858514, primary)
                word(0x83a3f4, command)
            for addr in (0x6683e0, 0x7ffed4, 0x8532d0, 0x671a10):
                dword(addr, 0x10000000 + addr)
            dword(0x5474a4, width)
            dword(0x9d49c0, (1007 + count) & 1023)
            word(0x9094c0, spotted, 2)
            fill(0x8352f0, 16384, 1)
            if not land:
                data[offset[0x8352f0] + 14*128 + 23] = 0
            fill(0x8464f0, 16384, tile)
            dword(0x4c1db4, redraw)
            dword(0x4c1dd4, -1 if not anchor else 32*cx + anchor[0])
            dword(0x4c1dd8, -1 if not anchor else 32*cy + anchor[1])
            fill(0x6682e0, 40, 1)
            fill(0x6df160, 80, 255)
            fill(0x66da10, 16384, fog)
            fill(0x6df1b0, 500, 0x2c)
            fill(0x4e1658, 240, 0x35)
            for i, idx in enumerate(members):
                word(0x6df160, idx, i)
            if group:
                word(0x67fde0, len(group), key-2)
                for i, idx in enumerate(group):
                    word(0x66cdd0, idx, 40*(key-2)+i)
            if building >= 0:
                for at, value in ((0, owner), (4, building), (8, 1), (16, side), (24, cx+3), (28, cy+2),
                                  (32, 3), (36, 3)):
                    struct.pack_into("<i", data, offset[0x805df0]+at, value)
            for i, unit in enumerate(units):
                for at, value in unit.items():
                    word(0x67fe10, value, 872*i + at//2)
            word(0x6729b0, placing)
            word(0x5474a0, quality)
            word(0x6df140, side, 1)
            word(0x4c1dcc, old[0])
            word(0x4c1dd0, old[1])
            word(0x803c48, 3)
            word(0x4aee00, 1)
            word(0x85e7d0, capacity, 1)
            word(0x8464e0, -1)
            word(0x4c1fc8, 1)
            word(0x4c1fcc, 22)
            dword(0x4b5654, -1)
            for addr in (0x77b450, 0x859520, 0x6ce120):
                dword(addr, 0x10000000 + addr)
            struct.pack_into("<I", data, offset[0x834a00]+4, cash)
            fill(0x4e1750, 80, 0x37)
            fill(0x6d3920, 16384, occupant)
            if mode == 2:
                fill(0x8352f0, 16384, level)
            if surface:
                at = offset[0x773450]
                data[at:at+32768] = struct.pack("<H", surface)*16384
            if close:
                for addr, val in zip((0x773440, 0x77b460, 0x77b470, 0x77b480), region or (10, 32, 20, 40)):
                    word(addr, val, 1)
            if sight:
                data[offset[0x66da10] + sight[0]*128 + sight[1]] = 1
            if focus in ("building", "factories"):
                word(0x7167de, action == "press")
                word(0x5474b4, side)
                word(0x804310, -1)
                word(0x716674, picker)
                word(0x4e10dc, old_type)
                word(0x4c1fc8, page)
                word(0x4e157c, point[0])
                word(0x4e0d38, point[1])
                word(0x66d418, primary)
                word(0x763380, deficit, 1)
                word(0x71b330, 6, 1)
                word(0x78fdd4, 125)
                word(0x85e778, 110)
                word(0x804700, num, 1)
                word(0x71b3e0, 1, 0x13)
                word(0x7533e0, discount, 2)
                dword(0x753414, frame)
                dword(0x4c1fd0, slide)
                dword(0x4c1fd4, slide)
                dword(0x4e0d08, hover)
                dword(0x4e146c, delta[0])
                dword(0x4e0d44, delta[1])
                dword(0x6df3b0, ticks)
                for addr in (0x6dd204, 0x803438, 0x83a340):
                    dword(addr, 0x10000000 + addr)
                for addr in (0x70db60, 0x6dd2a0, 0x719f90, 0x6dd180, 0x8046d0, 0x66d8f0):
                    word(addr, upgrades, 1)
                for addr, size in ((0x668308, 120), (0x4e0ce0, 40), (0x4e0f60, 40),
                                   (0x4e0d10, 40), (0x4e10b0, 44), (0x773410, 38)):
                    fill(addr, size, 0x29)
                fill(0x852b20, 1280, 255)
                fill(0x6682e0, 40, int(locked))
                for i in available:
                    word(0x754fb0, 1, 80+i)
                for i in products:
                    word(0x6683f0, 1, 80+i)
                    word(0x7ffef0, 1, 80*building+i)
                if building >= 0:
                    if enabled:
                        word(0x852b20, 0, 80+building)
                        word(0x834a80, 1, 80+building)
                    def bfield(index, at, value):
                        struct.pack_into("<i", data, offset[0x805df0]+224*index+at, value)
                    for at, value in ((8, int(alive)), (0x38, 10), (0x54, hp << 16), (0x58, 100),
                                      (0x5c, repair), (0x68, state), (0xa0, missiles),
                                      (0xb8, 96 if shown else -1), (0xbc, 64), (0xdc, int(jam) << 16)):
                        bfield(0, at, value)
                    for i, order in enumerate(extra, 1):
                        for at, value in ((0, owner), (4, building), (8, 1), (0x68, order)):
                            bfield(i, at, value)
                        word(0x83a402, i)
            if position is not None:
                word(0x83a402, 798)
                struct.pack_into("<ii", data, offset[0x7d4158], *position)
            if map_kind is not None:
                row = (offset[0x67f740] if focus == "indoor" else offset[0x67bd90] + 0x67f740 - 0x67bd90)
                struct.pack_into("<H", data, row + 2, map_kind)
                struct.pack_into("<ii", data, row + 0x18, 51 << 21, 39 << 21)
            if reserved is not None:
                row = (offset[0x67fe10 + primary * 0x6d0] if focus == "indoor" else
                       offset[0x9014a0] + 0x907110 - 0x9014a0)
                struct.pack_into("<H10xH", data, row, *reserved)
            if formation is not None:
                fill(0x8352f0, 16384, 0)
                data[offset[0x8352f0] + point[1] - 4] = 1
                word(0x835150, formation)
                word(0x8351d0, formation)
                dword(0x835250, formation)
                fill(0x835260, 32, formation)
            mapped.extend(data)

        def unit(team=1, kind=4, *, order=3, x=104, y=78, depth=730, width=47, height=33,
                 active=1, shown=1, flags=0, side=0, dx=32, dy=24, job=0,
                 cloak=0, power=0, rank=2):
            return {0: team, 2: kind, 4: side, 0xc: active, 0x1a: x + 320, 0x1e: depth, 0x26: job,
                    0x12: 92, 0x14: 100, 0x674: int(power != 0), 0x676: power, 0xae: rank,
                    0x652: int(cloak != 0), 0x654: cloak, 0x62: order, 0x65c: shown, 0x65e: x, 0x660: y, 0x662: dx, 0x664: dy, 0x666: width,
                    0x668: height, 0x688: flags}

        ally, enemy = unit(), unit(2, 3, depth=740)
        group = (ally, enemy, unit(1, 19, depth=740), unit(1, 9, order=7), unit(99, 3, x=244))
        for x, y in ((-1, 10), (0, 0), (3, 8), (639, 415), (640, 416), (641, 416), (610, 417),
                     (100, 100), (103, 100), (104, 100), (96, 96), (161, 124), (299, 88)):
            for action in ("press", "hold", "click", "right", "right-held", "idle"):
                case(action, x, y, units=group, anchor=(100, 100))
                case(action, x, y, units=group, origin=(4, 8), anchor=(97, 93), primary=0,
                     shift=1, members=(0, 3), label=34)
        for fog in (0, 1, 2, 5):
            for action in ("click", "right"):
                for shift in (0, 1):
                    for members in ((), (0,), (0, 2, 3)):
                        case(action, units=group, primary=0, shift=shift, members=members, fog=fog)
                        case(action, units=(ally,), primary=0, shift=shift, members=members, fog=fog)
                        case(action, units=group, shift=shift, primary=3, members=members, fog=fog, full=1)
        for kind in range(44):
            for side in (0, 1):
                case(units=(unit(1 + side, kind, width=110, x=72, side=side),))
        for kind in range(23):
            for side in (0, 1):
                case(building=kind, side=side, owner=1 + side)
                case(building=kind, side=side, owner=1 + side, units=(ally,))
        for a in (0, 1, 2):
            for action in ("click", "hold", "right", "idle"):
                case(action, 15 + 52*a, 441, units=group, primary=0, members=(0, -1, 2), terrain=3)
        for key in range(2, 12):
            case(key=key, group=(0, 1, -1, 3, 4), units=group, hidden=key % 2)
        for action in ("click", "right"):
            for x in (103, 104, 107, 108, 150, 151, 155, 156):
                case(action, x, units=(ally,))
                case(action, x, units=(unit(shown=0),))
                case(action, x, units=(unit(flags=0x800),))
        case(units=(unit(flags=0x2000), enemy, unit(flags=0x2000, job=1)))
        case("click", 277, 137, units=group, anchor=(50, 42), redraw=1)
        case("click", 300, 220, units=group, anchor=(260, 170), primary=0, members=(0, 3))
        case("hold", 5, 7, units=group, anchor=(-50, -90), cx=0, cy=0)
        case("click", 277, 137, units=group, anchor=(50, 42), primary=2, shift=1)
        case("click", 277, 137, units=group, anchor=(50, 42), primary=2, shift=1, full=1)
        case("click", 277, 137, units=(unit(active=0), unit(shown=0), unit(flags=0x800)), anchor=(50, 42))
        case("right", units=(unit(1, 19, depth=730), ally, unit(order=7)))
        focus = "orders"
        lead, guard = unit(x=52), unit(1, 19, x=211)
        selected = (lead, guard, enemy, unit(1, 6, x=250), unit(1, 4, x=300))
        for action in ("press", "hold", "click", "right", "idle"):
            for command in (2, 3, 4, 20, -1, 6):
                for choice in range(4):
                    for members in ((), (0,), (1, 0, -1, 3, 4)):
                        case(action, 180, 106, mode=3, units=selected, members=members, primary=0,
                             command=command, choice=choice, tracking=0, shift=choice & 1)
        for key in (2, 3, 11, 0x1f, 0x22, 0x2f):
            for control in (0, 1):
                for hidden in (0, 1):
                    case("idle", key=key, control=control, members=(0, 1, 2, -1), group=(0, -1, 1, 2) if key <= 11 else (),
                         hidden=hidden, primary=0, units=selected, mode=3)
        for first in (lead, unit(1, 42, order=0), unit(1, 17, x=34), unit(1, 0), unit(2), unit(active=0),
                      unit(flags=0x800), unit(1, 19)):
            for action in ("click", "hold", "idle", "right"):
                for team in (1, 2):
                    case(action, units=(first, unit(team)), mode=3, primary=0,
                         members=(0,) if first[12] and not first[0x688] else ())
        for cloak in (0, 20, 21, 119, 120):
            for fog in (0, 1):
                for spotted in (0, 1):
                    case("click", units=(lead, unit(2, cloak=cloak)), mode=3, primary=0, fog=fog, spotted=spotted)
        for owner in (1, 2):
            for tile in (0, 4):
                for building in (0, 1, 2, 10, 16):
                    case("click", building=building, owner=owner, units=(lead,), members=(0,), tile=tile, primary=0, mode=3)
        for x, y in ((8, 15), (130, 122), (614, 464), (0, 0), (165, 78), (639, 400)):
            for action in ("hold", "click"):
                for radar in (0, 1):
                    case(action, x, y, units=(lead, guard), mode=3, primary=0, members=(0, 1),
                         point=(x, y), radar=radar, tracking=0)
        for terrain in (0, 3):
            for wide in (0, 1):
                for y in (74, 86, 97, 110):
                    case("click", 529, y, mode=3, primary=0, units=(unit(power=24), enemy, guard),
                         terrain=terrain, width=wide)
        case("click", mode=3, primary=0, members=(0, 1), units=(lead, guard), land=0)
        for x in (542, 543, 544, 560):
            for y in (91, 101, 111, 121):
                case("hold", x + 28, y, mode=3, primary=0, tracking=0, command=2, shift=1,
                     members=(0,), units=(lead,), point=(x, 106))
        focus = "blocked"
        # Press location (128,96) with camera (10,20) targets cell (14,23).
        # Probe either side of each signed 21-bit shift and the zero step.
        for px in (-1, (14 << 21) - 1, 14 << 21, (15 << 21) - 1, 15 << 21):
            for py in (-1, (23 << 21) - 1, 23 << 21, (24 << 21) - 1, 24 << 21):
                for land in (0, 1):
                    for group in ((0, 1), (1, 0, -1, 3)):
                        case("click", mode=3, primary=0, members=group,
                             units=(lead, guard, unit(2, x=300), unit(x=250)),
                             land=land, position=(px, py))
        # B13. The dead leader makes the cursor and V key use unit -1.
        for map_kind in (0, 17, 0x111):
            for key in (-1, 0x2f):
                case("idle", mode=3, primary=0, members=(1, 3), key=key, map_kind=map_kind,
                     units=(unit(active=0, x=50), guard, ally, unit(x=250)))
        # G11. Test the two owner comparisons and all three weapon stores.
        for reserved in ((65535, 65535), (1, 0), (1, 1), (2, 1)):
            for i in range(3):
                case("click", 15 + 52*i, 441, terrain=3, primary=1520, reserved=reserved)
        # The radar column x=0 can put a destination in a preceding array.
        for y in (0, 6, 12, 16, 30, 42, 96, 98, 100, 110, 113, 124):
            for value in (0, 1, 2):
                case("click", 4, y + 4, mode=3, primary=0, members=(0, 1), radar=1,
                     point=(4, y + 4), units=(lead, guard), formation=value)
        focus = "indoor"
        # B7. After releasing a card the primary index can be -1
        # while selection mode is still 3. Keep the old kind on fallback.
        # G15 retains a count of one after losing the first member.
        for map_kind in (0, 4, 17):
            for members in ((), (1, 3), (-1,), (-1, 3)):
                case("idle", mode=3, primary=-1, map_kind=map_kind, members=members,
                     units=(lead, guard, ally, unit(x=250)))
        # Shift-drag remnants from the indoor campaigns. Distinguish
        # wrong owner, inactive, and each of the three weapon choices.
        for primary in (208, 240, 272, 336, 432, 560, 592, 656, 688, 976, 1040, 1072, 1104,
                        1616, 2032, 2188, 2288, 2384):
            for reserved in ((1, 0), (1, 1), (2, 1), (1, 0x8000)):
                for i in range(3):
                    case("click", 15 + 52*i, 441, terrain=3, primary=primary, reserved=reserved)
        focus = "deploy"
        for kind in range(23):
            for side in (0, 1):
                for action in ("idle", "click", "hold"):
                    for quality in (1, 3):
                        case(action, 272, 215, mode=2, placing=kind, side=side, building=0, tile=0,
                             old=(16, 24), quality=quality)
        for kind in (0, 1, 2, 3, 6, 9, 14, 19):
            for params in (dict(hidden=1), dict(occupant=1), dict(level=0), dict(level=2),
                           dict(close=False), dict(capacity=400), dict(cash=0), dict(fog=0),
                           dict(region=(10, 12, 20, 22)), dict(region=(28, 30, 36, 38))):
                case(mode=2, placing=kind, building=0, **params)
        for x, y in ((0, 0), (132, 132), (133, 133), (640, 412), (320, 440), (315, 310), (618, 320)):
            for radar in (0, 1):
                case(x=x, y=y, mode=2, placing=2, building=0, radar=radar, origin=(5, 12), old=(13, 22))
        for terrain in (5, 6, 7, 8, 9, 0x491, 0xe45, 0xe46, 0x102e, 0x102f, 0x1071,
                        0x1072, 0x1087, 0x1088, 0x109c, 0x109d, 0xffff):
            case(mode=2, placing=5, building=0, surface=terrain)
        for x in range(10, 19):
            for y in range(19, 27):
                case(mode=2, placing=5, building=0, fog=0, sight=(x, y))
        for wall in (6, 14):
            for distance in (5, 6, 9, 10, 11):
                boundary = 14 - distance
                case(mode=2, placing=wall, building=0, region=(boundary, boundary, 23, 23))
        focus = "building"
        for kind in range(23):
            for owner in (1, 2):
                for state in (0, 1, 2, 4, 904):
                    case("idle", mode=1, building=kind, primary=0, owner=owner, state=state,
                         key=0x13 if state == 1 else 0x2e, placing=-1)
            for action in ("press", "right", "idle"):
                case(action, 110, 160, mode=1, building=kind, primary=0, placing=-1, enabled=False)
        for hp in (5, 24, 25, 49, 50, 100):
            for label in (0, 1, 33):
                for frame in (0, 16):
                    case("idle", mode=1, building=2, primary=0, hp=hp, label=label, frame=frame)
        for x, y in ((4, 437), (65, 449), (67, 440), (104, 157), (105, 157), (176, 162), (177, 163)):
            for key in (0x13, -1):
                case("press", x, y, mode=1, building=2, primary=0, key=key, repair=key != -1)
        target = unit(team=2, x=104, depth=742)
        target[0x20], target[0x22] = 52, 30
        for action in ("idle", "press", "click", "hold"):
            for key in (-1, 0x2e):
                for radar in (0, 1):
                    case(action, 128, 96, mode=1, building=10, primary=0, units=(target,),
                         point=(128, 96), radar=radar, key=key)
        for action in ("idle", "press"):
            for x, y in ((115, 87), (141, 101), (211, 267), (428, 386), (630, 396), (635, 460)):
                for missiles, deficit in ((0, 0), (1, 3), (1, 0)):
                    case(action, x, y, mode=1, building=16, primary=0, command=5, missiles=missiles,
                         deficit=deficit, units=(ally, target))
        for primary in (-1, 0, 800):
            case("idle", mode=1, building=2, primary=primary, alive=False)
        focus = "factories"
        all_types = range(1, 23)
        for kind in (0, 5, 9, 13, 19, 11, 18):
            for action in ("idle", "click", "right-held"):
                for y in (425, 442):
                    for state in (0, 2, 4, 904):
                        case(action, 26, y, building=kind, state=state, available=all_types, products=(1, 2, 3))
        for page in (1, 9, 17):
            for x in (11, 82, 361, 435):
                for slide in (10, 50):
                    for capacity in (133, 134):
                        case("click", x, 476, building=0, page=page, mode=1, primary=0, placing=-1,
                             slide=slide, capacity=capacity, available=all_types)
        for side in (0, 1):
            for state in (0, 4):
                for action in ("idle", "click", "right-held"):
                    case(action, 242, 218, building=0, picker=0, side=side, state=state, old_type=2,
                         available=(2, 4, 5, 6), page=9)
        for kind in (5, 9, 11, 13, 18, 19):
            for side in (0, 1):
                for action in ("idle", "click", "hold", "right-held"):
                    for x in (15, 93, 231):
                        case(action, x, 476, building=kind, mode=1, primary=0, side=side,
                             products=range(27, 33) if kind == 11 else range(44))
        for extra in ((), (0,), (1,), (0, 0), (0, 1)):
            for dx in (0, 4, 13, 14, 24, 34, 43, 44):
                for action in ("click", "hold"):
                    case(action, 245, 207, building=5, mode=1, primary=0, products=range(26), hover=0,
                         delta=(dx, 46), extra=extra, origin=(4, 7))
        for upgrade in range(6):
            for discount in (0, 120):
                for i in range(6):
                    case("click", 14+52*i, 446, building=11, mode=1, primary=0, products=range(27, 33),
                         upgrades=upgrade, discount=discount)
        for ticks in range(4):
            for params in (dict(cash=0), dict(hidden=1), dict(num=91), dict(locked=True), dict(num=90)):
                case("click", 86, 441, building=5, mode=1, primary=0, products=range(44), jam=True,
                     ticks=ticks, **params)
        if BASE + len(mapped) >= self.buffered_trace[0]:
            raise ValueError("Player input cases overlap the trace")
        struct.pack_into("<III", boot, 0x80000, count, start, table)


if __name__ == "__main__":
    for focus in sys.argv[3:] or ("select", "orders", "deploy", "building", "factories"):
        mode = {"blocked": "group-orders", "indoor": "indoor-orders"}.get(focus, "player-controls")
        compare(sys.argv[1], Path(sys.argv[2]), mode, PlayerControls(focus))
