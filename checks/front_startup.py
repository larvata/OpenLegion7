"""Run the single-player entry from 0x450de0 to a mission or final credit."""
from pathlib import Path
import struct
import sys
import tempfile

from front_menu import FrontMenu, enter, escape, good, bad, click
from probe import BASE, child
from tables import compare, NetworkScenario, TableScenario
from launch import isolated_data, silent_settings
from startup_settings import PROFILES, startup_settings, write_settings


class FrontStartup(FrontMenu):
    source = "front_startup.s"

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        cursor = self.file_offset + (len(self.files) + 11 + len(self.labels))*64
        for folder, name in (("data", "opnauto.bmp"), ("gfx", "credits05.bmp"),
                             ("anim", "intro.ws1"), ("anim", "intro.xm")):
            filename = folder + "\\" + name
            if folder == "anim":
                filename = "C\\\\" + filename
            path = child(child(app, folder), name)
            # Most runs cancel after five pictures. The full opening
            # replaces the WS1 stream after staging the mixer buffers.
            if name == "intro.ws1":
                self.movie_offset = cursor
            with path.open("rb") as source:
                data = source.read(0 if name.endswith(".xm") else 0x200000)
            addr = BASE + len(mapped)
            mapped.extend(data)
            struct.pack_into("<32s8I", boot, cursor, filename.encode(), addr, len(data), addr,
                             0x141, 0, 0, len(data), 0)
            cursor += 64
        for prefix, names in (("GFX", ("pal2.col",)), (NetworkScenario.prefix, NetworkScenario.files)):
            files = TableScenario()
            files.files, files.prefix = names, prefix
            files.file_offset, files.open_offset = cursor, self.open_offset
            files.prepare(app, boot, mapped)
            cursor += len(names) * 64
        startup_settings(app, boot)
        if BASE + len(mapped) >= 0x2400000:
            raise ValueError("Startup fixture overlaps graphics arena")


cases = [
    FrontStartup([escape]),
    FrontStartup([enter] + good),
    FrontStartup(click(320, 182) + bad),
    FrontStartup(click(320, 208) + click(320, 245)),
]

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as folder:
        original, app = Path(sys.argv[2]).resolve(), Path(folder)
        _, ini = isolated_data(original, app)
        ini.write_bytes(silent_settings(original))
        for case in cases:
            compare(sys.argv[1], app, "front-startup", case)
        actions = click(320, 182) + click(103, 210) + [(320, 240, 0)] * 4
        for index, params in enumerate(PROFILES):
            root = app / str(index)
            root.mkdir()
            write_settings(original, root, params)
            compare(sys.argv[1], root, "front-startup", FrontStartup(actions, seed=params[0]))
