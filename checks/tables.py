"""Run rule, offset and neural network loaders with memory-backed CRT streams."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from probe import BASE, LOAD, child, run


class TableScenario:
    source = "tables.s"
    files = ("stuff.dat", "depend.dat", "vdepend.dat", "build.dat")

    prefix = "data"
    open_offset = 512
    file_offset = 0x80000

    def prepare(self, app, boot, mapped):
        # Adapt only fopen. The original CRT runs fread, fscanf, strncmp and fclose.
        struct.pack_into("<Bi", mapped, 0x9c410, 0xe9, LOAD + 32 + self.open_offset - 0x49c415)
        data = child(app, self.prefix)
        cursor = self.file_offset
        for name in self.files:
            try:
                content = child(data, name).read_bytes()
            except StopIteration:
                continue
            if name in ("gametext.txt", "jivtext.txt") or (name.endswith(".dat") and name != "stuff.dat"):
                content = content.replace(b"\r\n", b"\n").split(b"\x1a", 1)[0]
            address = BASE + len(mapped)
            mapped.extend(content)
            # _IOREAD | _IOSTRG | _IOYOURBUF
            struct.pack_into("<32s8I", boot, cursor, (self.prefix + "\\" + name).encode(),
                             address, len(content), address, 0x141, 0, 0, len(content), 0)
            cursor += 64


class OffsetScenario(TableScenario):
    source = "offsets.s"
    stop = 0xf94f
    prefix = "DATA"
    files = tuple(stem + ".bin" for stem in ("tox", "toy", "w1ox", "w1oy", "w2ox", "w2oy"))

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        for rva, offset in ((0x9cc70, 640), (0x9c330, 704)):
            struct.pack_into("<Bi", mapped, rva, 0xe9, LOAD + 32 + offset - (BASE + rva + 5))
        if self.stop is not None:
            mapped[self.stop] = 0xc3


class NetworkScenario(TableScenario):
    source = "networks.s"
    open_offset = 768
    prefix = "DATA"
    files = ("nucv.dat", "nucw.dat", "numv.dat", "numw.dat", "exptab.bin")

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        for rva, offset in ((0x9deb0, 640), (0x51093, 704)):
            struct.pack_into("<Bi", mapped, rva, 0xe9, LOAD + 32 + offset - (BASE + rva + 5))


def compare(binary, app, mode, scenario):
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / "trace"
        with path.open("w+b") as output:
            run(app, scenario=scenario, output=output)
        subprocess.run([binary, "--verify-diff", mode, path, app], check=True)


if __name__ == "__main__":
    binary, app = sys.argv[1], Path(sys.argv[2]).resolve()
    compare(binary, app, "tables", TableScenario())
    compare(binary, app, "offsets", OffsetScenario())
    compare(binary, app, "networks", NetworkScenario())
    # Exercise token-length comparisons, multiple records for one source,
    # unknown entries, abort on an unknown source and a missing binary file.
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        (root / "LEGION.EXE").symlink_to(child(app, "legion.exe"))
        data = root / "dAtA"
        data.mkdir()
        # Short files distinguish cleared T rows from retained W tails.
        for i, name in enumerate(OffsetScenario.files):
            (data / name.upper()).write_bytes(bytes(range(i + 1)))
        compare(binary, root, "offsets", OffsetScenario())
        # 0x477c8c skips the weight pass when fopen fails.
        for name in NetworkScenario.files:
            if not name.endswith("w.dat"):
                (data / name.upper()).symlink_to(child(child(app, "data"), name))
        compare(binary, root, "networks", NetworkScenario())
        (data / "DePeNd.DAT").write_bytes(b";abc\r\nbt_b=bt_p,bt_unknown\tbt_base=bt_r,\n")
        (data / "vdepend.dat").write_bytes(b"bt_tank=vt_mech1c,vt_mech1\nunknown=vt_carrier")
        (data / "build.dat").write_bytes(b"bt_base=vt_truck")
        compare(binary, root, "tables", TableScenario())
        # The installed fifth result is already present. Force all five
        # arithmetic stores to change, including signed truncation and wrap.
        tail = bytearray([0x55]) * 1600
        struct.pack_into("<5i", tail, 0x50, -3, 11, 0x40000000, 0x7fffffff, -47)
        (data / "STUFF.DAT").write_bytes(struct.pack("<i", -1) + tail)
        compare(binary, root, "tables", TableScenario())
