"""Compare installed XM modules with the original memory loader."""
from pathlib import Path
import subprocess
import sys
import tempfile
from probe import MUSIC_SEEDS, ROOT, child, run

app = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "gamedata"
files = sorted((p for folder in ("anim", "sfx") for p in child(app, folder).iterdir()
                if p.suffix.lower() == ".xm"), key=lambda p: p.name.lower())
if len(files) != 49:
    raise ValueError("Expected 49 installed XM modules")
tracker = 3 if "--scalar-tracker" in sys.argv[3:] else "--tracker" in sys.argv[3:]
soundtrack = "--soundtrack" in sys.argv[3:]
positions = None
menu = "--menu-audio" in sys.argv[3:]
campaign = "--mission-audio" in sys.argv[3:]
if campaign:
    files = [p for p in files if p.stem.lower().startswith("bgm")]
elif menu:
    files = [child(child(app, "sfx"), name) for name in ("stats.xm", "title.xm")]
elif soundtrack:
    files = [p for p in files if p.parent.name.lower() == "anim"]
    if len(files) != 31:
        raise ValueError("Expected 31 cinematic soundtracks")
    # Repeat ANIM01C with 1024-frame device reads every 24 ms.
    files.append(child(child(app, "anim"), "anim01c.xm"))
    positions = [4096 * (125 * i // 24) for i in range(1, 256)]
if menu:
    reference = b"".join(run(app, xm=[path], soundtrack=True) for path in files)
else:
    reference = run(app, xm=files, tracker=tracker, soundtrack=soundtrack or campaign, positions=positions)
with tempfile.TemporaryDirectory() as directory:
    trace = Path(directory) / "xm.bin"
    names = b"".join(f"{p.parent.name}/{p.name}".lower().encode() + b"\0" for p in files)
    if soundtrack or menu:
        names = b"".join(p.stem.lower().encode() + b"\0" for p in files)
    if campaign:
        names = bytes(MUSIC_SEEDS)
    trace.write_bytes(names + reference)
    mode = "menu-audio" if menu else "soundtrack" if soundtrack else "tracker" if tracker else "xm"
    if tracker == 3:
        mode = "scalar-tracker"
    if campaign:
        mode = "mission-audio"
    subprocess.run([sys.argv[1], "--verify-diff", mode, trace, app], check=True)
