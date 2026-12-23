"""Run 0x40d910 through campaign selection, loading, settings or exit."""
from pathlib import Path
import struct
import sys
from menu import MenuScenario, click
from tables import TableScenario, compare


class FrontMenu(MenuScenario):
    source = "front_menu.s"
    files = MenuScenario.files + ("syml.bim", "syml.col", "symc.bim", "symc.col")

    def __init__(self, actions, cpu=3, media=True, rate=44000, mode=3, seed=42):
        super().__init__(False, actions, seed)
        self.params = cpu, media, rate, mode

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        struct.pack_into("<4I", boot, 0xd0030, *self.params)
        # GetCurrentDirectoryA returns C:\\, the game strips the trailing slash.
        cursor = self.file_offset + (len(self.files) + 9 + len(self.labels))*64
        text = TableScenario()
        text.prefix, text.files = "DATA", ("jivtext.txt",)
        text.open_offset, text.file_offset = self.open_offset, cursor
        text.prepare(app, boot, mapped)
        if self.params[1]:
            # The two calls check only fopen and fclose on the installed file.
            struct.pack_into("<32s8I", boot, cursor + 64, b"C\\\\anim\\anim01c.ws1",
                             0x1a0000, 0, 0x1a0000, 0x141, 0, 0, 0, 0)


escape = (80, 85, 0, 1)
enter = (80, 85, 0, 0x1c)
good = [(103, 183, 1)] + [(103, 183, 0)]*5
bad = [(537, 297, 1)] + [(537, 297, 0)]*5
jive = (111, 199, 0, 0x24, 0x17, 0x2f, 0x12)
cases = [
    FrontMenu(click(320, 303)),
    FrontMenu(click(320, 182) + good),
    FrontMenu([enter] + bad, cpu=1),
    FrontMenu(click(320, 208) + click(320, 245), cpu=2),
    FrontMenu([jive, enter, escape, escape], cpu=0),
    FrontMenu(click(320, 266) + click(320, 447) + [escape]),
    FrontMenu(click(320, 266) + click(45, 164) + click(45, 190) +
              [(60, 274, 1), (100, 274, 1), (110, 274, 0), (42, 302, 1),
               (164, 302, 1), (164, 302, 0), enter, escape]),
    FrontMenu(click(320, 182) + [escape], media=False),
    FrontMenu(click(320, 266) + [escape, escape], rate=8000, mode=1),
    FrontMenu(click(320, 266) + [escape, escape], rate=15000, mode=7),
    FrontMenu([enter] + good + [enter, escape, escape], media=False),
    FrontMenu([enter, (102, 183, 1), (103, 182, 1), (538, 297, 1), (537, 298, 1)] +
              bad + [(200, 200, 0, 0x19)], media=False),
    FrontMenu(click(320, 208) + click(320, 456) + [escape]),
]

if __name__ == "__main__":
    for case in cases:
        compare(sys.argv[1], Path(sys.argv[2]), "front-menu", case)
