"""Compare 0x4210c0, 0x42d420 and the shared team list removal at 0x4678d0."""
from pathlib import Path
import struct
import sys
from probe import BASE
from tables import compare


class Removal:
    source = "removal.s"
    buffered_trace = (0x4000000, 160)

    def prepare(self, app, boot, mapped):
        start = BASE + len(mapped)
        count = 0

        def case(action, kind, *, team=1, index=1, mode=0, detail=3, host=1,
                 ground=1, tile=1, side=0, follower=0, active=1, seed=None):
            nonlocal count
            count += 1
            seed = seed if seed is not None else count*391
            mapped.extend(struct.pack("<I14H", seed, action, index, team, kind, mode, detail, host, side,
                                      ground, (count*29) & 65535, tile, (count >> 1) & 1, follower, active))
            # A victim, a same-team partner, another active unit and empty
            # slots for the respawn. Keep both the integer and fractional parts.
            units = bytearray(6*1744)
            owner = team-90 if 90 <= team < 99 else team
            for unit in (index, 3, 4):
                base = unit * 1744
                for at, value in ((0, team if unit == index else owner), (2, kind if unit == index else 2),
                                  (4, side), (12, active if unit == index else 1), (0x1a, 1601),
                                  (0x1e, 1287), (0xd6, 1 if unit == index else -1), (0x46, -1),
                                  (0x48, -1), (0x680, 1), (0x682, index), (0x684, int(unit != 4)),
                                  (0x688, count & 8)):
                    struct.pack_into("<h", units, base+at, value)
            mapped.extend(units)
            rows, nodes = bytearray(3*32), bytearray(6*100)
            if owner in (1, 2):
                # Vary head, middle and tail positions independently of unit id.
                order = [(0, index), (1, 1), (0, 3), (0, 4)]
                rotation = count % 4
                order = order[rotation:] + order[:rotation]
                all_head, heads = 0, [0, 0]
                for n, (building, unit) in enumerate(order):
                    address = (0x805df0 + 224*unit) if building else (0x67fe10 + 1744*unit)
                    struct.pack_into("<IIIIh", nodes, 100*n, all_head, heads[building], 0, address, unit)
                    nodes[100*n+0x36] = building
                    all_head = heads[building] = 0x5bdbf0 + 100*n
                struct.pack_into("<hhhxxIII", rows, 32*owner, 1, 3, 4, all_head, heads[1], heads[0])
                if follower:
                    base = 100 * order.index((0, 3))
                    target = (1, 1) if action == 2 else (0, index)
                    nodes[base+0x38] = 4
                    pointer = 0x5bdbf0 + 100*order.index(target)
                    struct.pack_into("<II", nodes, base+0x3c, pointer if follower == 1 else 0,
                                     target[1] if follower == 2 else 999)
                    nodes[base+0x5c] = 7
            mapped.extend(rows + nodes)

        for owner in (0, 1, 2, 91, 92, 99):
            for unit in (0, 1, 2, 13, 38):
                case(0, unit, team=owner, index=1+(unit & 1))
            for host in (0, 1):
                for active in (0, 1):
                    case(3, 8, team=owner, host=host, active=active)
        for unit in range(44):
            for index in (1, 2):
                case(1, unit, team=1+unit % 2, index=index, detail=1+unit % 3)
        for owner in (1, 2):
            for follower in range(4):
                for action in range(3):
                    case(action, 3, team=owner, follower=follower)
            for kind in (0, 13, 20, 38):
                for index in (1, 2):
                    case(1, kind, team=owner, mode=2, index=index)
        for index in (1, 2):
            for seed in range(24):
                case(1, 8, seed=seed, index=index, side=seed & 1)
            for tile in (0x824, 0x825, 0xbb8, 0xbf8, 0xd58, 0x1071, 0x1072):
                case(1, 2, tile=tile, index=index)
            for ground in (0, 2, 3, 4):
                case(1, 2, ground=ground, index=index)
            for owner in (91, 92, 99):
                case(1, 1, team=owner, index=index)
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "removal", Removal())
