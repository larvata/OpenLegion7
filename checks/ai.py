"""Observe dispatch at both creation callees with a fixed building array."""
from pathlib import Path
import struct
import sys
import tempfile
from probe import child
from tables import TableScenario, compare


class AiScenario(TableScenario):
    source = "ai.s"
    prefix = "DATA"

    def prepare(self, app, boot, mapped):
        files = sorted(p.name.lower() for p in child(app, "data").iterdir()
                       if p.suffix.lower() == ".ai" and p.name.lower()[1:5] == "maps")
        self.files = [name.capitalize() for name in files]
        for index, name in enumerate(files):
            struct.pack_into("<HH", boot, 0x90000 + 4 * index, name[0] == "b", int(name[5:-3]))
        struct.pack_into("<i", boot, 0x90000 + 4 * len(files), -1)
        super().prepare(app, boot, mapped)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "ai", AiScenario())
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        (root / "LEGION.EXE").symlink_to(child(Path(sys.argv[2]).resolve(), "legion.exe"))
        data = root / "dAta"
        data.mkdir()
        (data / "gMaPs7.Ai").write_bytes(
            b"bt_base=1234 yt_base=1234 dt_ba=0102\r\n"
            b"pt_tr=ff1234 vt_jeep1=0X010203 xt_truck=4455 ft_truck=2\t"
            b"bt_UNKNOWN=1234 BT_base=55 bt_b=1235 bt_base=1234")
        compare(sys.argv[1], root, "ai", AiScenario())
