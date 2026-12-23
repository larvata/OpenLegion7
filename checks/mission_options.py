"""Drive the original Escape path through 0x41c860 with real menu draws."""
from pathlib import Path
import struct
import sys
from menu import MenuScenario, click, edit
from tables import compare


class MissionOptions(MenuScenario):
    source = "mission_options.s"
    files = MenuScenario.files + ("pal2.col", "pal3.col", "pal4.col", "pal1.xfd",
                                  "pal2.xfd", "pal3.xfd", "pal4.xfd")

    def __init__(self, actions=None, terrain=0, mission=1, flags=3, speed=3):
        super().__init__(False, [(320, 240, 0)] + (actions or click(320, 136)))
        self.params = terrain, mission, flags, speed

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        struct.pack_into("<4I", boot, 0xd0030, *self.params)


resume = [(320, 240, 0)] + click(320, 137)
cases = [
    MissionOptions(),
    MissionOptions(click(320, 244), terrain=1, mission=2, flags=2, speed=2),
    MissionOptions(click(320, 271), terrain=2, mission=3, flags=7),
    MissionOptions(click(320, 298), terrain=3, mission=11, flags=1),
    MissionOptions(click(320, 217) + click(320, 245), terrain=2, mission=9, flags=3),
    MissionOptions(click(320, 217) + click(320, 456) + resume, terrain=2, mission=12, flags=0),
    MissionOptions(click(320, 217) + click(320, 272) + resume, terrain=2, mission=5),
    MissionOptions(click(320, 190) + edit(0x1e, 0x30, 0x1c) + resume),
    MissionOptions(click(320, 190) + click(320, 456) + resume, mission=159, flags=6),
    MissionOptions(click(320, 163) + click(45, 164) + click(45, 190) + click(110, 274)
                   + click(103, 302) + click(320, 447) + resume, terrain=1, speed=1),
    MissionOptions(click(320, 217) + click(320, 244) + click(320, 137), flags=11),
]


if __name__ == "__main__":
    for index in (map(int, sys.argv[3:]) if len(sys.argv) > 3 else range(len(cases))):
        compare(sys.argv[1], Path(sys.argv[2]), "mission-options", cases[index])
