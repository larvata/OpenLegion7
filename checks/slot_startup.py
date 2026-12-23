"""Start from a fresh G11 save produced by the original and resume the live loop."""
import os
import shutil
from launch import launch as launch_menu
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from live_loop import LiveScenario
from probe import BASE, run
from save import SaveScenario


class SlotStartup(LiveScenario):
    source = "slot_startup.s"
    frames = 120

    def __init__(self, slot):
        self.slot = slot

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        stage_reload(boot, mapped, self.slot)


def stage_reload(boot, mapped, slot):
    for i, (address, length, flags) in enumerate((
            (BASE + len(mapped), len(slot), 0x141),
            (0x5800000, 0x300000, 0x142), (0x5800000, 0x239d7a, 0x141))):
        struct.pack_into("<7I", boot, 0xd0100 + i*32, address, length, address, flags, 0, 0, 0x300000)
    mapped.extend(slot)


def read_slot(trace):
    # The marker follows the graphic slots and predictor. Skip the
    # uncompressed payload without retaining the full replay in memory.
    trace.seek(0)
    start = trace.read(0x10000).index(b"SAVEField test\0") + 0x239d7a
    trace.seek(start)
    size, = struct.unpack("<I", trace.read(4))
    if size > 0x300000:
        raise ValueError("Slot exceeds guest buffer")
    slot = trace.read(size)
    if not slot.startswith(b"Field test\0") or len(slot) != size:
        raise ValueError("Invalid live slot")
    return slot


def launch(exe, original, app, slot):
    # Only the temporary directory can receive slot and scratch writes.
    app.mkdir()
    for entry in original.resolve().iterdir():
        if entry.name.lower() == "siege.ini":
            shutil.copyfile(entry, app / entry.name)
            continue
        if entry.name.lower() != "data":
            (app / entry.name).symlink_to(entry, target_is_directory=entry.is_dir())
            continue
        data = app / "DaTa"
        data.mkdir()
        for child in entry.iterdir():
            if not child.name.lower().startswith("save"):
                (data / child.name).symlink_to(child, target_is_directory=child.is_dir())
    path = app / "DaTa" / "sAVe7.Sav"
    path.write_bytes(slot)
    subprocess.run([exe, "--smoke-load", "7", app], check=True,
                   env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"))
    launch_menu(exe, app, "load")
    if path.read_bytes() != slot or any(p.name.lower() == "save.tmp" for p in path.parent.iterdir()):
        raise ValueError("Unexpected slot or temporary file after window test")


def compare_slot(exe, app, scenario, *, orders=False):
    with tempfile.TemporaryDirectory() as directory:
        reference = Path(directory) / "slot.bin"
        with reference.open("w+b") as output:
            run(app, scenario=scenario, output=output)
            slot = read_slot(output)
        if orders:
            subprocess.run([exe, "--verify-diff", "save-orders", reference, app], check=True)
        startup = SlotStartup(slot)
        startup.side, startup.number = scenario.side, scenario.number
        with reference.open("w+b") as output:
            output.write(struct.pack("<I", len(slot)))
            output.write(slot)
            run(app, scenario=startup, output=output)
        subprocess.run([exe, "--verify-diff", "slot-startup", reference, app], check=True)
        launch(exe, app, Path(directory) / "app", slot)


if __name__ == "__main__":
    compare_slot(sys.argv[1], Path(sys.argv[2]), SaveScenario(5))
