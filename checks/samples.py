"""Exercise the original file sample loader for every installed effect."""
from pathlib import Path
import subprocess
import sys
import tempfile
from probe import ROOT, child, run

app = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "gamedata"
files = sorted((p for p in child(app, "sfx").iterdir() if p.suffix.lower() in (".smp", ".wav")),
               key=lambda p: p.name.lower())
if len(files) != 105:
    raise ValueError("Expected 105 installed sound effects")
reference = run(app, samples=files)
with tempfile.TemporaryDirectory() as directory:
    trace = Path(directory) / "samples.bin"
    trace.write_bytes(b"".join(p.name.lower().encode() + b"\0" for p in files) + reference)
    subprocess.run([sys.argv[1], "--verify-diff", "samples", trace, app], check=True)
