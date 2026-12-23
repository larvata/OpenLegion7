"""Original AI hand selection, including competing targeted cards."""
from pathlib import Path
import struct
import sys
from probe import BASE
from tables import compare


class ComputerCards:
    source = "computer_cards.s"
    buffered_trace = (0x2000000, 96)

    def prepare(self, app, boot, mapped):
        start = BASE + len(mapped)
        count = 0

        def case(hand, *, worth=0x14000, divisor=0, cooldown=0, blocked=0, mode=1,
                 home=1, cash=3000, own=10, other=101, flags=0, state=4, bldg=0,
                 targets=3, team_count=1, open_slot=1, weak=0, clear=False):
            nonlocal count
            count += 1
            seed = (count*157+49) & 1023
            mapped.extend(struct.pack("<5h7h6i", *(list(hand) + [-1]*(5-len(hand))),
                                      seed, blocked, mode, home, team_count, open_slot, 0,
                                      cooldown, cash, own, other, flags, state))
            nodes = bytearray(100 * 6)

            def ptr(index):
                return 0x5bdbf0 + index * 100

            def node(i, building, team, kind, score, nxt=0, link=0, aim=0):
                pos = 100*i
                addr = (0x805df0 + 224*i) if building else (0x67fe10 + 1744*i)
                struct.pack_into("<4Ihh6i", nodes, pos, nxt, link, aim, addr, i, kind,
                                 0 if clear and i == 4 else 0x40000, score, worth,
                                 0x10000 if weak == i else 0x30000, 0, divisor)
                nodes[pos+0x36] = building
                nodes[pos+0x38] = state
                struct.pack_into("<I", nodes, pos+0x3c, ptr(2))

            node(0, bldg, 2, 5, 20, ptr(1) if team_count == 2 else 0, aim=ptr(5))
            node(1, 1, 2, 5, 30, aim=ptr(4))
            for i, kind in enumerate((5, 9, 13), 2):
                node(i, 1, 1, kind, 60, link=ptr(i+1) if i-1 < targets else 0, aim=ptr(i))
            node(5, 0, 1, 14, 10)
            mapped.extend(nodes)

        for card in range(53):
            for value in (0, 0xffff, 0x10000, 0x20000, 0x70100):
                case([card], worth=value)
                case([card], worth=value, flags=0x40000, mode=0, home=-1)
                case([card], worth=value, bldg=1)
        for first in (16, 40, 41, 48):
            for second in (16, 40, 41, 48):
                for number in (1, 2, 3):
                    for weak in (0, 2, 3, 4):
                        case([first, second], targets=number, weak=weak)
                        case([-1, second, -1, first], targets=number, weak=weak, team_count=2)
        for hand in ([11, 23], [23, 11], [23, 49], [40, 23], [27, 12, 24, 26, 52],
                     [1, 2, 3, 4, 5], [16, 40, 41, 48], []):
            for cash in (2499, 2500, 3000):
                for own, other in ((10, 99), (10, 100), (0, 1)):
                    case(hand, cash=cash, own=own, other=other, team_count=2, divisor=0x10000)
            for k in range(8):
                case(hand, blocked=k&1, state=k, cooldown=(k >> 1) & 1, team_count=k % 3)
                case(hand, clear=True, mode=k&1, home=-1, open_slot=0, worth=0x80000, state=k)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "computer-cards", ComputerCards())
