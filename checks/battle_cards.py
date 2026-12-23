"""Pass every card through ExecMessageQueue, including the two-player rules."""
from pathlib import Path
import struct
import sys
from probe import BASE
from tables import compare
from weapon import prepare_shots


class BattleCards:
    source = "battle_cards.s"
    pickups = False
    buffered_trace = (0x4000000, 320)

    def prepare(self, app, boot, mapped):
        prepare_shots(app, mapped)
        for i in range(16384):
            struct.pack_into("<I", mapped, 0x77b770-BASE+4*i, (i % 128 << 16) | (i >> 7))
        # Force substitutions as the deck wraps from 63 back to zero.
        for i, card in enumerate((15, 17, 18, 42, 45)):
            struct.pack_into("<H", mapped, 0x4afa58-BASE + 2*((62+i) & 63), card)
        for n in range(23):
            for j in range(44):
                if j < 23:
                    struct.pack_into("<H", mapped, 0x716d80-BASE+2*(n*80+j), 5 if j%3 else 0)
                struct.pack_into("<H", mapped, 0x8532e0-BASE+2*(n*80+j), 10 if j%4 else 0)
        start = BASE + len(mapped)
        count = 0

        def case(card, owner=1, team=1, players=1, flags=0x4028, x=1543, y=1263, *,
                 kind=4, scale=1, hq=3, structure=5, cap=0, power=0, selected=0):
            nonlocal count
            count += 1
            slot = count % 5
            mapped.extend(struct.pack("<I12H", count*847, card, players, team, owner, slot, scale,
                                      hq & 65535, cap, power, selected, structure, count%4))
            for i, delta in enumerate((32,0,95,96,255,256,287,288,319,320,400,490)):
                row = bytearray(1744)
                group = owner if i not in (0,10,11) else (3-owner if i==0 else owner+90 if i==10 else 0)
                ux, uy = max(0, min(4095, x + delta)), max(0, min(4095, y + 3*i - 3))
                for at, value in ((0,group),(2,kind if i==1 else (1 if i%2 else 5)),(12,1),(20,170),
                                  (0x48,1),(0x62,6),(0x64,3),(0x78,17),(0x82,8),(0x26,19),(0x92,22),
                                  (0xae,i*2),(0xb0,123+i),(0x652,i+7),(0x654,8)):
                    struct.pack_into("<H", row, at, value)
                bits = flags if i == 1 else 0x1000 if i == 9 else 0x40000 if i == 8 else 0x4040
                for at, val in ((0x10, (155-i*18)*65536+3), (24, ux<<16), (28, uy<<16), (0x688,bits)):
                    struct.pack_into("<I", row, at, val & 0xffffffff)
                row[0x68c:0x6cc] = bytes(range(i, i+64))
                mapped.extend(row)
            for i in range(5):
                row = bytearray(224)
                k = (6,structure,2,0,6)[i]
                for at, val in ((0,3-owner if i==4 else owner),(4,k),(8,1),(24,20+12*i),
                                (28,22+2*i),(32,3),(36,2),(0x54,(9+i)<<16),(0x58,270),(0x68,1)):
                    struct.pack_into("<I", row, at, val)
                mapped.extend(row)
        if self.pickups:
            def pickup(reward, owner=1, players=1, *, x=1551, y=1263, phase=0,
                       terrain=0, tile=1, delay=1, age=40, dt=3, seen=0, scale=1,
                       buildings=1, status=0, cap=0, empty=1, tech=1, revealed=0,
                       offset=(0, 0), target=1, airborne=0, frame=0, level=0):
                nonlocal count
                count += 1
                mapped.extend(struct.pack("<I12H", count*847, reward | 0x8000, players, 1,
                                          owner, 0, scale, 3, cap, count % 2, 1, 5, count % 4))
                for i, dx in enumerate((224,0,110,111,-82,-83,206,207,-178,-179,355,66)):
                    row = bytearray(1744)
                    team = owner if i != 11 else 3-owner
                    px, py = (x + offset[0], y + offset[1]) if i == target else (x + dx, y + 54)
                    px, py = max(0,min(px,4095)), max(0,min(py,4095))
                    for at, value in ((0,team),(2,i+2),(12,i != 10),(20,70+i),(32,24),(34,16),
                                      (0x92,795+i*3),(0xae,i%5),(0xb0,234),(0x652,level if i == target else 0),
                                      (0x654,22),(0x688,status if i == target else 2),(0x3a,airborne if i == target else 0)):
                        struct.pack_into("<H", row, at, value)
                    for at, value in ((16,(23+i)<<16),(24,(px<<16)+42),(28,(py<<16)+3)):
                        struct.pack_into("<I", row, at, value)
                    mapped.extend(row)
                for j in range(5):
                    b = bytearray(224)
                    struct.pack_into("<3I", b, 0, j%2+1, j, int(j != 3))
                    struct.pack_into("<2I", b, 0x54, 30<<16, 43+j)
                    mapped.extend(b)
                mapped.extend(struct.pack("<16H", x,y,phase,terrain,tile,delay,age,dt,seen,buildings,
                                          empty,tech,revealed,frame,level,0))

            for kind in range(24):
                for owner in (1, 2):
                    pickup(kind, owner)
                    pickup(kind, owner, 2, x=1504, tech=4, seen=3, scale=2)
                    pickup(kind, owner, 2, x=3, tech=5, buildings=0, empty=3, y=12)
                    pickup(kind, owner, 2, x=4034, y=4052, revealed=1, delay=0)
                    pickup(kind, owner, 1, x=1600, y=1200, phase=3, target=6, terrain=3, empty=4)
            for kind in (1,2,9,11):
                for x in range(1504, 1632, 8):
                    pickup(kind, x=x, status=4)
                    pickup(kind, x=x+2, level=1, players=2)
            for kind in (0,6,7,14,20):
                for empty in range(6):
                    pickup(kind, empty=empty, buildings=0, cap=99 if empty == 2 else 0)
            for phase in range(4):
                for target in range(7):
                    pickup(21, phase=phase, target=target)
                for dist in (-224,-223,-37,-36,28,29,223,224):
                    pickup(22, phase=phase, offset=(dist,0))
                    pickup(22, phase=phase, offset=(0,dist), scale=2)
                for tile in (0,1,2,3,255):
                    for dt in (0,3,4,6,7):
                        pickup(21, phase=phase, airborne=3, tile=tile, age=7 if dt == 6 else 4, dt=dt, frame=2)
            struct.pack_into("<II", boot, 0x80000, count, start)
            return

        for card in range(53):
            case(card)
            case(card, 2, 1, 1, scale=2, hq=-1, power=1, selected=1)
            case(card, 1, 2, 2, 0x1000, x=7, y=4)
            case(card, 2, 1, 2, 0x40000, x=4081, y=4038)
            case(card, 1, 2, 2, 0, x=2222, y=481, hq=-1)
            case(card, 1, 1, 1, kind=17)
        for players in (1, 2):
            for resolved in range(52):
                case(52, 2, 1, players, x=(resolved+104-3)*16)
            for card in (21,22):
                case(card, 1, 1, players, cap=100)
                case(card, 1, 1, players, x=4090, y=4090)
                case(card, 2, 2, players)
            for card in (0,2,8,9,10,13,14,23,26,38,39,51):
                case(card, 2, 1, players, kind=17)
                case(card, 1, 1, players, selected=1, x=4015)
        for structure in (0,1,3,6,10,13,19):
            case(16, 2, 1, structure=structure)
        struct.pack_into("<II", boot, 0x80000, count, start)


class PowerUp(BattleCards):
    pickups = True


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "battle-cards", PowerUp() if "--pickups" in sys.argv else BattleCards())
