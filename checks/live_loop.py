"""Run the intact G11 briefing, InitGame, scheduler and display in the pinned PE."""
from pathlib import Path
import re
import struct
import sys

from loading import LoadingScenario, profile_table
from panels import PanelScenario
from probe import child
from tables import OffsetScenario, TableScenario, compare


class LiveScenario(LoadingScenario):
    source = "live_loop.s"
    buffered_trace = (0x6000000, 576)
    stop = None  # keep 0x416907 and SetupMission intact
    frames = 1200
    side = 0
    number = 11
    language = 0

    def prepare(self, app, boot, mapped):
        PanelScenario.prepare(self, app, boot, mapped)
        # CRT time() returns the epoch and also writes through its argument.
        struct.pack_into("<Bi", mapped, 0x9c690, 0xe9, 0x106820 - 0x49c695)
        struct.pack_into("<I", boot, 0x90338, self.frames)
        profiles = profile_table(app, boot, self.language)
        name = "jivmis.ini" if self.language else "missions.ini"
        profile = child(child(app, "data"), name).read_bytes()
        faction = "GB"[self.side]
        index = 15*self.side + self.number-1
        struct.pack_into("<IHH", boot, 0x75000, index, self.side, self.number)
        section = f"[{faction}Mission {self.number}]".encode()
        body = profile.split(section, 1)[1].split(b"[", 1)[0]
        if re.search(rb"(?im)^ruin[^=]*=", body):
            raise ValueError("Ruin profile requires additional input")
        terrain_map = profiles[index]
        for k in range(8):
            row = re.findall(rb"(?m)^Brief%d=([^\r\n]*)" % (k + 1), body)
            struct.pack_into("<60s", boot, 0x7a000 + 60 * k, (row or [b""])[0].strip()[:58])

        cursor = self.file_offset + len(self.files) * 64
        layers = tuple(f"MAP{stem}.{terrain_map:03d}" for stem in ("T", "L", "CX", "CY", "CT", "O", "OVL"))
        texts = ("gametext.txt", "jivtext.txt") if self.language else ("gametext.txt",)
        for prefix, names in (
                ("DATA", OffsetScenario.files + texts + (f"{faction}maps{terrain_map}.ai",) + layers),
                ("data", TableScenario.files),
                ("GFX", ("newfont.bim", "newfont.col")),
                ("gfx", ("cholog.bim", "cholog.col") if self.side else ("leglog.bim", "leglog.col")),
                ("anim", ("ca.ws1", "cb.ws1") if self.side else ("la.ws1", "lb.ws1"))):
            files = TableScenario()
            files.prefix, files.files = prefix, names
            files.file_offset, files.open_offset = cursor, self.open_offset
            files.prepare(app, boot, mapped)
            cursor += len(names) * 64


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "live-loop", LiveScenario())
