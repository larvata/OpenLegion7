"""Run the fresh-start clock, log and mission palette loaders."""
from pathlib import Path
import struct
import sys
import tempfile
from probe import LOAD, child
from tables import OffsetScenario, compare


class PaletteScenario(OffsetScenario):
    buffered_trace = (0x4000000, 256)
    source = "mission_palette.s"
    prefix = "GFX"
    files = ("remap.col", "pal1.col", "pal2.col", "pal3.col", "pal4.col",
             "pal1.xfd", "pal2.xfd", "pal3.xfd", "pal4.xfd")
    open_offset = 768
    stop = 0x100ca
    second_stop = 0x10182

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        if self.second_stop is not None:
            mapped[self.second_stop] = 0xc3
        for slot, offset in ((0xac44a0, 896), (0xac44b0, 960), (0xac465c, 1024),
                             (0xac4650, 1088), (0xac464c, 1152)):
            struct.pack_into("<I", mapped, slot - 0x400000, LOAD + 32 + offset)
        struct.pack_into("<8H", boot, 0x81200, 1997, 10, 3, 1, 12, 34, 56, 789)


if __name__ == "__main__":
    app = Path(sys.argv[2]).resolve()
    compare(sys.argv[1], app, "mission-palette", PaletteScenario())
    # The installed palettes can miss equality at the strict remap boundaries.
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        (root / "LEGION.EXE").symlink_to(child(app, "legion.exe"))
        gfx = root / "gFx"
        gfx.mkdir()
        for name in PaletteScenario.files:
            if name != "pal1.col":
                (gfx / name).symlink_to(child(child(app, "gfx"), name))
        colors = bytes([31, 23, 11, 12, 39, 18, 12, 39, 19, 31, 15, 10, 32, 15, 10,
                        0, 63, 63, 63, 0, 0, 63, 63, 63])
        (gfx / "Pal1.Col").write_bytes(colors * 32)
        compare(sys.argv[1], root, "mission-palette", PaletteScenario())
