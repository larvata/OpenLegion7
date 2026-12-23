"""Start with fresh COL/XFD and capture the panel, fog and font loads."""
from pathlib import Path
import struct
import sys
from mission_palette import PaletteScenario
from probe import LOAD
from tables import compare


class PanelScenario(PaletteScenario):
    source = "panels.s"
    files = PaletteScenario.files + tuple(name + ".bim" for name in (
        "pan1", "panelsh", "cardpan", "foggy", "snowfog", "indfog", "fogwar3",
        "msgblank", "toppanc", "emer", "radarout", "fontsm", "fontsml",
        "fontbg", "fontbgl", "infont", "fontbg2", "fontbg2l",
        "pointers", "pointer2", "ptrmove", "ptrstop", "ptratta", "sides", "ptrdepl",
        "ptrsele", "bless", "incards", "cards", "ranka", "rankb", "rankc", "rankd",
        "ranke", "rankf", "icons1", "iconsr", "iconsb", "iconst", "icons2", "iconsr1",
        "iconsb1", "iconst1",
        "bars", "damage", "pow", "damagesm", "baseanim", "mineanim", "boom",
        "fog", "build", "id", "idl", "ctfblue", "ctfred", "ctfgreen",
        "ctfyel", "ctfblack", "ctfwhite", "powa", "powb", "powc", "carrier",
        "truck", "lbtank", "lttank", "gltank", "jcltop", "capital", "ghtank",
        "htop", "burn", "fire1", "fire2", "lazer1", "tankfire", "shell2",
        "tfire", "rocket", "bang1", "bang2", "blood", "trail", "trail2",
        "splash", "explb", "explc", "newx", "metal1", "metal2", "metal3",
        "frag1", "frag2", "frag3", "frag4", "frag1a", "frag2a", "frag3a",
        "frag4a", "unitfr1", "unitfr2", "unitfr3", "unitfr4", "unitfr5", "mech1leg",
        "mech1top", "mech1ct", "rockmech", "blegs", "bhead", "bchead", "spidtop",
        "troopsh", "mechshad", "mmhead", "mmmiss", "troop1w", "troop1f", "troop1d",
        "troop2w", "troop2f", "troop2d", "spider", "rockbit", "gunanim", "supertop",
        "cgun", "banner1", "mobbase", "mobbaseb", "mbtank", "attank", "bart",
        "mttank", "hbtank", "httank", "gmtank", "mtop", "ntank", "ntanktop",
        "ltroop", "ctroop", "slaven2", "comrun", "slaven1", "badcom", "priest1",
        "priest2", "mortar1", "mortar2", "overlay1", "overlay2", "overlay3", "overlay4",
        "overlayx", "overlayy", "dooranim", "fan"))
    file_offset = 0x90000
    stop = 0x16d6a
    second_stop = None
    guard_reduction = True

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        # 0x413494 alone uses a lowercase directory in the original string.
        fan = self.file_offset + self.files.index("fan.bim") * 64
        assert boot[fan:fan + 3] == b"GFX"
        boot[fan:fan + 3] = b"gfx"
        if self.guard_reduction:
            struct.pack_into("<Bi", mapped, 0x84b1, 0xe9, LOAD + 32 + 1344 - 0x4084b6)
            struct.pack_into("<Bi", mapped, 0x84d1, 0xe9, LOAD + 32 + 1408 - 0x4084d6)
            struct.pack_into("<Bi", mapped, 0x85d8, 0xe9, LOAD + 32 + 1536 - 0x4085dd)
            struct.pack_into("<Bi", mapped, 0x85e0, 0xe9, LOAD + 32 + 1600 - 0x4085e5)
        struct.pack_into("<I", mapped, 0x6c454c, LOAD + 32 + 1216)
        struct.pack_into("<I", mapped, 0x6c4548, LOAD + 32 + 1280)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "panels", PanelScenario())
