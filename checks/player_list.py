"""Compare the roster and kill list from the 0x416fe0 frame."""
from pathlib import Path
import struct
import sys
from probe import BASE, child
from tables import compare


class PlayerList:
    source = "player_list.s"
    buffered_trace = (0x1000000, 32)

    def prepare(self, app, boot, mapped):
        for i, line in enumerate(child(child(app, "data"), "gametext.txt").read_bytes().splitlines()):
            struct.pack_into("<80s", mapped, 0x85ef60-BASE + 80*i, line)
        for i in range(1, 7):
            struct.pack_into("<128s", mapped, 0x78b770-BASE + 128*i, f"Team {i}".encode())
            struct.pack_into("<I", mapped, 0x835260-BASE + 4*i, i-1)
            struct.pack_into("<i", mapped, 0x9d6b70-BASE + 4*i, 131*i-179)
        mapped[0x41abc3-BASE] = 0xc3
        start = BASE + len(mapped)
        count = 0
        for players in (1, 2, 4):
            for teams in (0, players, 6):
                for mode in (0, 1, 2):
                    for contract in (0, 2):
                        for wide in (0, 1, 2):
                            mapped.extend(struct.pack("<6h", players, teams, mode, contract, wide, 4*wide-7))
                            count += 1
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "player-list", PlayerList())
