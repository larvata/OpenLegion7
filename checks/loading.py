"""Exercise visible loading from the briefing return through SetupMission return with sound disabled."""
from pathlib import Path
import re
import struct
from probe import BASE, child
import sys
from panels import PanelScenario
from tables import OffsetScenario, TableScenario, compare
from tiles import TilesScenario
from mission_palette import PaletteScenario


class LoadingScenario(PanelScenario):
    source = "loading.s"
    files = PanelScenario.files + TilesScenario.files[len(PaletteScenario.files):]
    file_offset = 0xa0000
    stop = 0x16907
    guard_reduction = False

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        # Model CRT time(NULL) at its library boundary.
        struct.pack_into("<BIB", mapped, 0x9c690, 0xb8, 0x347a1dca, 0xc3)
        # Append DATA streams to the GFX table, keeping the visible stop.
        offsets = OffsetScenario()
        offsets.files += ("gametext.txt", "Gmaps14.ai")
        offsets.file_offset = self.file_offset + len(self.files) * 64
        offsets.open_offset = self.open_offset
        TableScenario.prepare(offsets, app, boot, mapped)
        rules = TableScenario()
        rules.file_offset = offsets.file_offset + len(offsets.files) * 64
        rules.open_offset = self.open_offset
        rules.prepare(app, boot, mapped)
        profiles = profile_table(app, boot)
        map_layers(app, boot, mapped, profiles, (2, 32))


def map_layers(app, boot, mapped, profiles, sections):
    # Keep raw layers beyond the PE and store only their addresses in the boot image.
    data = child(app, "data")
    for section in sections:
        struct.pack_into("<I", boot, 0x75100 + section * 4, BASE + len(mapped))
        for stem, size in (("T", 32768), ("L", 16384), ("O", 16384), ("OVL", 32768),
                           ("CX", 6000), ("CY", 6000), ("CT", 3000)):
            raw = child(data, f"MAP{stem}.{profiles[section]:03d}").read_bytes()
            if len(raw) != size:
                raise ValueError("Unexpected MAP layer length")
            mapped.extend(raw)


def profile_table(app, boot, language=0):
    maps = {}
    keys = ["Map", "Difficulty", "TechLevel", "HowToWin"]
    keys.extend(f"HowToWinData{i}" for i in range(1, 5))
    keys.extend(f"Trigger{kind}{i}" for kind in ("Type", "Val", "Effect", "Data", "Time")
                for i in range(1, 4))
    keys.extend(("StartCash", "AIXtraCash", "AICheatCount"))
    for prefix, count in (("Start", 4), ("MStart", 6)):
        keys.extend(f"{prefix}{axis}{n}" for n in range(1, count + 1) for axis in "XY")
    keys.append("NumAIs")
    for i, key in enumerate(keys):
        struct.pack_into("<32s", boot, 0x74000 + i * 32, key.encode())
    profile = child(child(app, "data"), "jivmis.ini" if language else "missions.ini").read_bytes().decode("latin1")
    sections = re.split(r"(?m)^\[([^\]]+)\]", profile)
    for i, (section, body) in enumerate(zip(sections[1::2], sections[2::2])):
        values = {}
        for line in body.splitlines():
            key, sep, value = line.partition("=")
            if sep:
                values.setdefault(key.strip().lower(), value.split(";")[0].strip())
        if "bavail" in values or "vavail" in values:
            raise ValueError("unexpected availability override")
        row = [int(values.get(key.lower(), "-2147483648")) for key in keys]
        struct.pack_into(f"<32s{len(keys)}i", boot, 0x70000 + i * 256, section.encode(), *row)
        if section.startswith(("GMission ", "BMission ", "MMission ")):
            index = 15 * "GBM".index(section[0]) + int(section.split()[1]) - 1
            struct.pack_into("<64s", boot, 0x76000 + index * 64, values["pvstart"].encode())
            struct.pack_into("<64s", boot, 0x78000 + index * 64,
                             values.get("pastart", "0" * 23).encode())
            struct.pack_into("<H", boot, 0x75200 + index * 2, int(values["terrain"]))
            maps[index] = int(values["map"])
    return maps


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "loading", LoadingScenario())
