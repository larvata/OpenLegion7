"""Exercise opening, editing, key repeat, recipients and submission at 0x45f3a0."""
from pathlib import Path
import re
import struct
import sys

from probe import BASE
from tables import compare
from weapon import prepare_shots


class PlayerChat:
    source = "player_controls.s"
    buffered_trace = (0x7000000, 384)

    def prepare(self, app, boot, mapped):
        prepare_shots(app, mapped)
        table = BASE + len(mapped)
        offset = {}
        length = 0
        for name in ("player_fields.inc", "chat_fields.inc"):
            fields = Path(__file__).with_name(name).read_text()
            for addr, width in re.findall(r"FIELD\((0x\w+), (\d+),", fields):
                address, n = int(addr, 16), int(width)
                mapped.extend(struct.pack("<II", address, n))
                offset[address] = length
                length += n
        mapped.extend(bytes(8))
        start = BASE + len(mapped)
        count = 0

        def case(key, line=b"Ab", *, opened=True, previous=-1, ticks=0, repeat=0,
                 recipient=99, players=2, building=None, step=3):
            nonlocal count
            data = bytearray(length)
            count += 1

            def put(addr, value, i=0):
                data[offset[addr]+i:offset[addr]+i+len(value)] = value

            for addr, value in (
                (0x668ccc, 1), (0x75ba10, 1), (0x803c40, players), (0x71667c, 1),
                (0x716674, -1), (0x78bd70, -1), (0x66d418, -1 if building is None else 0),
                (0x858514, -1), (0x7166a4, 13), (0x80315c, 20), (0x834fb0, opened),
                (0x6df0f8, step), (0x70e354, key), (0x4e1468, previous), (0x4e0d3c, ticks),
                (0x4e1654, repeat), (0x4e0f58, len(line)), (0x859524, recipient), (0x67fdbc, key),
                (0x716d64, 7), (0x6e5b38, -1), (0x83a402, -1 if building is None else 0),
                (0x66d3f0, 256), (0x66d3f2, 152), (0x7733ae, 424), (0x7733b2, 10),
                (0x762f60, 640), (0x85e774, 480), (0x834f88, 2)
            ):
                put(addr, struct.pack("<H", value & 65535))
            if 0 <= key < 256:
                put(0x71b3e0, b"\1\0", key*2)
            if building is not None:
                put(0x805df0, struct.pack("<II", *building))
            for addr in (0x4c1dd4, 0x4c1dd8):
                put(addr, bytes([255])*4)
            put(0x6683e0, struct.pack("<I", 0x106683e0))
            put(0x78b770, b"Other player\0", 2*128)
            put(0x4e0d88, (line + b"\0").ljust(24, b"!"))
            put(0x834a20, b"?"*24)
            put(0x773410, b"!"*38)
            put(0x672d80, b"\x0c"*32768)
            mapped.extend(data)

        for building in (None, (1, 0), (2, 0), (0, 0), (2, 5)):
            case(28, opened=False, building=building)
        for key in (*range(60), 255, 256, -1):
            for recipient in (99, 2):
                case(key, recipient=recipient)
        for n in (0, 1, 20, 21, 22):
            for key in (14, 30, 57, 28, 1):
                case(key, b"A"*n)
        for key in (30, 14, 28):
            for ticks in (0, 36, 37, 39, 40, 60, 32767):
                for repeat in range(5):
                    case(key, previous=key, ticks=ticks, repeat=repeat)
        for recipient in (1, 2, 3, 99):
            for players in (1, 2):
                case(30, recipient=recipient, players=players)
        for line in (b"VSCANDLE", b"vscandle!", b"vscandl", b"Hi THERE", b"", b"vscandlx"):
            case(28, line)
        if BASE + len(mapped) >= self.buffered_trace[0]:
            raise ValueError("Player messages overlap the trace")
        struct.pack_into("<III", boot, 0x80000, count, start, table)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "player-chat", PlayerChat())
