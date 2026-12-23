"""Dirty every saved span and execute 0x435580, including reservations."""
from pathlib import Path
import struct
import sys
from save import ranges
from tables import compare


class MissionClear:
    source = "mission_clear.s"
    buffered_trace = (0x1800000, 32)

    def prepare(self, app, boot, mapped):
        for i, pair in enumerate(ranges(mapped)):
            struct.pack_into("<II", boot, 0xd1000 + 8*i, *pair)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "mission-clear", MissionClear())
