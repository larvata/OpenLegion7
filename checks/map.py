"""Compare GameText, all installed maps, and the campaign briefing draw loop."""
from probe import ROOT, child, run
from pathlib import Path
import subprocess
import sys
import tempfile

app = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "gamedata"
data = child(app, "data")
maps = sorted(int(p.suffix[1:]) for p in data.iterdir()
              if p.stem.casefold() == "mapt" and p.suffix[1:].isdigit())
if len(maps) != 48 or len(set(maps)) != len(maps):
    sys.exit("expected 48 distinct installed maps")
map_bytes = 2 * 113312 + 98304  # raw and prepared, then five grids
mission_bytes = 12 + 24 + 131072 + 960 + 2206
briefing_bytes = 4096 + 4 * 614408 + 484  # palettes, snapshots, draw count and restored lines
for language in (0, 1):
    reference = run(app, maps=maps, language=language)
    if len(reference) != 4 + 81920 + (len(maps) + 32) * map_bytes + 32 * (mission_bytes + briefing_bytes):
        sys.exit("unexpected QEMU map trace length")
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "map.bin"
        path.write_bytes(reference)
        subprocess.run([sys.argv[1], "--verify-diff", "map", path, app], check=True)
