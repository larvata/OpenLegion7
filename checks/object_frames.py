"""Original object callbacks, sorting and redraws without a display device."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from probe import child, run
from tables import TableScenario


class Frames(TableScenario):
    source = "object_frames.s"

    def __init__(self, animation, camera):
        self.animation = animation
        self.camera = camera

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        # Stop after the call to 0x431040 and before the terrain overlay.
        mapped[0x18af2] = 0xc3
        struct.pack_into("<I", mapped, 0xafbe4, self.animation)
        struct.pack_into("<H", mapped, 0x3168ce, self.camera)


def reference(app):
    return b"".join(run(app, scenario=Frames(*case)) for case in
                    ((0, 40), (0x200000, 40), (0x200000, 0)))


if __name__ == "__main__":
    app = Path(sys.argv[2]).resolve()
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        for name in ("legion.exe", "data"):
            (root / name).symlink_to(child(app, name))
        (root / "Siege.ini").write_text("[debug]\nUseSound=0\nWinDirect=0\n")
        path = root / "trace"
        path.write_bytes(reference(root))
        subprocess.run([sys.argv[1], "--verify-diff", "object-frames", path, root], check=True)
