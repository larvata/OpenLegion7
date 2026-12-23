"""Replay positions observed while the SDL device thread pulls ANIM01C."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from probe import child, run


def compare(exe, app):
    capture = subprocess.run([exe, "--smoke-device", app], check=True, timeout=75,
                             env=dict(os.environ, SDL_AUDIO_DRIVER="dummy"),
                             stdout=subprocess.PIPE, text=True)
    rows = [bytes.fromhex(line) for line in capture.stdout.splitlines()]
    if len(rows) != 208 or any(len(row) != 32 for row in rows):
        raise ValueError("Incomplete SDL device capture")
    positions = [struct.unpack_from("<I", row)[0] for row in rows]
    original = run(app, xm=[child(child(app, "anim"), "anim01c.xm")],
                   soundtrack=True, positions=positions)
    with tempfile.TemporaryDirectory() as directory:
        trace = Path(directory) / "device"
        trace.write_bytes(b"".join(rows) + original)
        subprocess.run([exe, "--verify-diff", "device-audio", trace, app], check=True)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]))
