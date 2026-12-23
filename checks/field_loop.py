"""Exercise production and delivery through briefing, startup and gameplay."""
from pathlib import Path
import subprocess
import sys
import tempfile
from campaign_loop import capture
from probe import child


def placement(app, root, rows):
    # The game resolves files by case-insensitive lookup. Only the temporary
    # mission script has additional commands. Both programs read the same file.
    data = root / "DaTa"
    data.mkdir()
    for name in ("legion.exe", "anim", "gfx", "sfx", "siege.ini"):
        source = child(app, name)
        (root / source.name).symlink_to(source)
    original = child(app, "data")
    script = child(original, "gmaps0.ai")
    for source in original.iterdir():
        if source != script:
            (data / source.name).symlink_to(source)
    extra = "".join(f"{kind}={x:02x}{y:02x}\n" for kind, x, y in rows)
    (data / script.name).write_bytes(script.read_bytes() + b"\n" + extra.encode("ascii"))


def compare(exe, app, rows, frames):
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        placement(app, root, rows)
        reference = root / "field.bin"
        reference.write_bytes(capture(root, "G1", frames))
        subprocess.run([exe, "--verify-diff", "campaign-loop", reference, root], check=True)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]).resolve(),
            (("yt_mine", 78, 74), ("yt_refinery", 87, 74), ("yt_power", 88, 68),
             ("yt_pad", 83, 76), ("pt_carrier", 80, 78), ("pt_truck", 82, 76),
             ("pt_atrans", 85, 75)), 1200)
