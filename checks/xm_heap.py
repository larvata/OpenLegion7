"""Compare fresh XM playback through the out-of-record reads at 0x4877e3."""
from pathlib import Path
import subprocess
import sys
import tempfile
from probe import child, run


def compare(exe, app, path, trace):
    data = run(app, xm=[path], tracker=True)
    trace.write_bytes(f"sfx/{path.name}".encode() + b"\0" + data)
    subprocess.run([exe, "--verify-diff", "xm-heap", trace, app], check=True)


if __name__ == "__main__":
    exe, app = sys.argv[1], Path(sys.argv[2]).resolve()
    with tempfile.TemporaryDirectory() as folder:
        temp = Path(folder)
        trace = temp / "heap.bin"
        bgm = child(child(app, "sfx"), "bgm10.xm")
        compare(exe, app, bgm, trace)
        # This module ends with two 33-byte, zero-sample instrument headers.
        # Mark six bytes in the last name to distinguish adjacent addresses.
        data = bytearray(bgm.read_bytes())
        if data[-33:-29] != b"\x21\0\0\0" or data[-6:-4] != b"\0\0":
            raise ValueError("Expected the installed BGM10 empty last instrument")
        data[-29:-23] = b"ABCDE?"
        (temp / "legion.exe").symlink_to(child(app, "legion.exe"))
        (temp / "SFX").mkdir()
        marked = temp / "SFX" / "marked.xm"
        marked.write_bytes(data)
        compare(exe, temp, marked, trace)
