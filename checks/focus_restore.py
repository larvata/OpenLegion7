"""Resume a step after focus loss or minimization at 0x417076."""
from pathlib import Path
import struct
import sys
from probe import child, BASE
from mission_palette import PaletteScenario
from tables import compare


class FocusRestore(PaletteScenario):
    source = "focus_restore.s"
    buffered_trace = (0x6000000, 112)
    file_offset = 0xa0000
    stop = second_stop = None

    def __init__(self, terrain=0, mission=1, active=0, minimized=0, inhibit=0):
        self.params = terrain, mission, active, minimized, inhibit

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        addr = BASE + len(mapped)
        text = child(child(app, "data"), "gametext.txt").read_bytes().replace(b"\r\n", b"\n")
        mapped.extend(text)
        struct.pack_into("<32s8I", boot, self.file_offset + len(self.files)*64, b"DATA\\gametext.txt",
                         addr, len(text), addr, 0x141, 0, 0, len(text), 0)
        struct.pack_into("<5I", boot, 0xd0030, *self.params)


cases = [
    FocusRestore(), FocusRestore(1, 3, 1, 1), FocusRestore(2, 5, 0, 1),
    FocusRestore(2, 3, 1, 0, 1), FocusRestore(2, 9, 0, 0), FocusRestore(2, 12, 0, 1),
    FocusRestore(3, 11, 0, 2), FocusRestore(3, 4, 1, 0, 2), FocusRestore(0, 2, 1),
]

if __name__ == "__main__":
    for case in cases:
        compare(sys.argv[1], Path(sys.argv[2]), "focus-restore", case)
