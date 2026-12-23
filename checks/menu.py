"""Exercise the original menu controls, movie planes, flips and slot dialogs."""
from pathlib import Path
import struct
import sys
from mission_palette import PaletteScenario
from probe import BASE
from tables import TableScenario, compare


class MenuScenario(PaletteScenario):
    source = "menu.s"
    buffered_trace = (0x6000000, 240)
    file_offset = 0xa0000
    stop = second_stop = None
    files = ("remap.col", "pal1.col", "newfont.bim", "newfont.col", "logo.bim", "logo.col",
             "vlogo.bim", "vlogo.col", "ptrsele.bim", "ops001.col")
    labels = {1: b"[Mixed", 2: b"Team one", 3: b"A C", 5: b"xYz", 10: b"Tenth slot"}

    def __init__(self, save, actions, seed=42):
        self.save, self.actions, self.seed = save, actions, seed

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        cursor = self.file_offset + len(self.files) * 64
        for prefix, names in (("DATA", ("gametext.txt",)),
                              ("anim", tuple(f"tease{i}.ws1" for i in range(1, 9)))):
            files = TableScenario()
            files.prefix, files.files = prefix, names
            files.file_offset, files.open_offset = cursor, self.open_offset
            files.prepare(app, boot, mapped)
            cursor += len(names) * 64
        for n, label in self.labels.items():
            struct.pack_into("<I20s", boot, 0xd1000 + n*24, 1, label)
            addr = BASE + len(mapped)
            mapped.extend(struct.pack("<20s", label))
            struct.pack_into("<32s8I", boot, cursor, f"data\\save{n}.sav".encode(),
                             addr, 20, addr, 0x141, 0, 0, 20, 0)
            cursor += 64
        struct.pack_into("<3I", boot, 0xd0000, self.save, len(self.actions), self.seed)
        for i, (x, y, left, *keys) in enumerate(self.actions):
            struct.pack_into("<8H", boot, 0xd0100 + i*16, x, y, left, *keys, *([0]*(5-len(keys))))


def click(x, y):
    return [(x, y, 1), (x, y, 0)]


def edit(*keys):
    return click(135, 245) + [(135, 245, 0, key) for key in keys]


cases = [
    MenuScenario(False, click(320, 245)),
    MenuScenario(True, edit(0x1e, 0x1e, 0, 0x30, 0xe, 0x39, 0x2e, 0x1c)),
    MenuScenario(False, click(320, 272), 9),
    MenuScenario(False, click(320, 456), 1),
    MenuScenario(True, edit(0x1e, 0x30, 1) + click(320, 456)),
    MenuScenario(True, edit(*([0x1e, 0x30]*12), 0x1c)),
    # Initial Backspace, modifiers, rejected punctuation, simultaneous keys
    # and a non-editable extended scan. The first read follows the release.
    MenuScenario(True, click(75, 160) + [
        (85, 168, 0, 0xe), (85, 168, 0, 0x2a, 0x1e, 0x1d, 0x36),
        (85, 168, 0, 0x10, 0x2e, 0x9d), (85, 168, 0, 0xd), (85, 168, 0, 0x80),
        (85, 168, 0, 0x35), (85, 168, 0, 2), (85, 168, 0, 0x1c)]),
    # Release without starting on the button. Check exclusive bounds.
    MenuScenario(False, [(300, 241, 0), (338, 241, 0), (301, 260, 0),
                         (1, 1, 1), (301, 241, 0)]),
    MenuScenario(True, click(564, 424) + [(565, 425, 0, 0x1c)]),
]

if __name__ == "__main__":
    for case in cases:
        compare(sys.argv[1], Path(sys.argv[2]), "menu", case)
