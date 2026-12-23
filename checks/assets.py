"""Compare the menu palette, logo, clipping, shadows and the six 24-bit BMP draws."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from probe import BASE, ROOT, child, run


class Bitmap:
    source = "bitmap.s"
    buffered_trace = (0x1000000, 32)

    def __init__(self, address, failures):
        self.address = address
        self.failures = failures

    def prepare(self, app, boot, mapped):
        name = mapped[self.address - BASE:][:48].split(b'\0')[0]
        directory, filename = name.decode('ascii').split('\\')
        content = child(child(app, directory), filename).read_bytes()
        pointer = BASE + len(mapped)
        mapped.extend(content)
        # Fully buffered FILE. Keep the PE's fread and BMP conversion.
        struct.pack_into("<11I", boot, 0x80080, self.address, 0, 0, self.failures,
                         pointer, len(content), pointer, 0x105, 0, 0, len(content))


if __name__ == "__main__":
    app = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "gamedata"
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "assets.bin"
        with path.open('wb') as trace:
            trace.write(run(app, assets=True))
            for address in (0x4b9724, 0x4b8080, 0x4b806c, 0x4b8058, 0x4b8044, 0x4b968c):
                for failures in range(3 if address == 0x4b9724 else 1):
                    trace.write(run(app, scenario=Bitmap(address, failures)))
        subprocess.run([sys.argv[1], "--verify-diff", "assets", path, app], check=True)
