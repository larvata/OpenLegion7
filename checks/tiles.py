"""Loose terrain banks, with palette and XFD loaded by the caller."""
from pathlib import Path
import struct
import sys
from mission_palette import PaletteScenario
from probe import LOAD
from tables import compare


class TilesScenario(PaletteScenario):
    source = "tiles.s"
    buffered_trace = (0x8000000, 256)
    files = PaletteScenario.files + ("tiles.bim", "tiles1.bim", "tiles2.bim", "tiles3.bim",
                                     "gtroop.bim", "btroop.bim", "btroopsh.bim")
    stop = 0x103b4
    second_stop = None

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        # Guard the two input bytes at 0x408835 against the supplied mapping.
        struct.pack_into("<Bi", mapped, 0x8835, 0xe9, LOAD + 32 + 1216 - 0x40883a)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "tiles", TilesScenario())
