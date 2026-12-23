"""Run the PE after its final submission through the caller's next branch."""
from pathlib import Path
import struct
import sys

from mission_palette import PaletteScenario
from probe import BASE, child
from tables import compare


class MissionFlow(PaletteScenario):
    source = "mission_flow.s"
    file_offset = 0xa0000
    files = ()
    stop = second_stop = None
    buffered_trace = (0x6000000, 192)

    def __init__(self, side=0, number=2, result=1, route=123, quit=0, slot=-1, sound=1, depth=1, team=None):
        self.params = side, number, result, route, quit, slot, sound, depth
        self.team = side if team is None else team

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        side, number = self.params[:2]
        data, anim = child(app, "data"), child(app, "anim")
        name = f"[{'GB'[side]}Mission {number}]".encode()
        ini = child(data, "missions.ini").read_bytes()
        rows = ini.split(name, 1)[-1].split(b"[", 1)[0].splitlines()
        level = next((int(row[4:].split(b";")[0]) for row in rows if row.startswith(b"Map=")), 999)
        struct.pack_into("<10i", boot, 0xd0030, *self.params, level, self.team)
        cursor = self.file_offset

        def entry(label, content):
            nonlocal cursor
            addr = BASE + len(mapped)
            mapped.extend(content)
            n = len(content)
            struct.pack_into("<32s8I", boot, cursor, label.encode(), addr, n, addr, 0x141, 0, 0, n, 0)
            cursor += 64

        entry("DATA\\gametext.txt", child(data, "gametext.txt").read_bytes().replace(b"\r\n", b"\n"))
        for i in range(1, 5):
            filename = f"credits{i:02}.bmp"
            entry("gfx\\" + filename, child(child(app, "gfx"), filename).read_bytes())
        # Keep enough of the selected movie for five frames and its first refills.
        row = 0x4b4ce8 + (1200 if self.team else 0) + 40*max(0, min(14, number-2))
        filename = mapped[row-BASE:row-BASE+40].split(b"\0", 1)[0].decode()
        with child(anim, filename).open("rb") as clip:
            entry("C\\\\anim\\" + filename, clip.read(0x200000))
        entry("C\\\\anim\\" + filename[:-4] + ".xm", b"")
        if filename != "anim01c.ws1":
            entry("C\\\\anim\\anim01c.ws1", b"")
        if BASE + len(mapped) >= 0x2400000:
            raise ValueError("Overlapping mission-end files")


cases = [
    MissionFlow(0, 2), MissionFlow(1, 5, depth=0), MissionFlow(0, 10, sound=0),
    MissionFlow(1, 10, team=0), MissionFlow(0, 16), MissionFlow(1, 16, sound=0),
    MissionFlow(0, 1, result=-1), MissionFlow(1, 3, result=0, slot=7),
    MissionFlow(0, 4, result=0, route=321), MissionFlow(0, 1, result=0, route=321, quit=666),
    MissionFlow(0, 3, slot=5), MissionFlow(1, 4, quit=666), MissionFlow(1, 1),
]


if __name__ == "__main__":
    for index in (map(int, sys.argv[3:]) if len(sys.argv) > 3 else range(len(cases))):
        compare(sys.argv[1], Path(sys.argv[2]), "mission-flow", cases[index])
