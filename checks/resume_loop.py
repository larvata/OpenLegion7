"""Save in the Escape menu, change sound format, then resume the mission."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from boot_loop import BootLoop
from launch import isolated_data, sound_settings
from menu import click, edit
from probe import run


class ResumeLoop(BootLoop):
    slot_labels = False

    def __init__(self, side=0, sound=True):
        super().__init__(side, sound)
        self.buffered_trace = (0xd000000, 576)
        self.source = "resume_loop.s" if sound else "resume_silent.s"

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        # Match the mouse and scan codes in script_options("resume").
        idle = [(320, 240, 0)]
        inputs = (idle + click(320, 190) + edit(0x1e, 0x1c, 0) + click(320, 163)
                  + click(45, 164) + click(320, 447) + idle + click(320, 137))
        struct.pack_into("<I", boot, 0xd1ffc, len(inputs))
        for i, row in enumerate(inputs):
            struct.pack_into("<8H", boot, 0xd2000 + 16*i, *row, *([0] * (8 - len(row))))
        for i, (address, length, flags) in enumerate((
                (0xc000000, 0x300000, 0x142), (0xc400000, 0x300000, 0x142),
                (0xc000000, 0x239d7a, 0x141))):
            struct.pack_into("<7I", boot, 0xd2200 + i*32, address, length, address, flags, 0, 0, 0x300000)


if __name__ == "__main__":
    exe, original = sys.argv[1], Path(sys.argv[2]).resolve()
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    for side, sound in ((0, False), (0, True), (1, False), (1, True)):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            app = root / "app"
            app.mkdir()
            data, ini = isolated_data(original, app)
            before = sound_settings(original, sound)
            ini.write_bytes(before)
            path = root / "resume"
            with path.open("w+b") as output:
                run(app, scenario=ResumeLoop(side, sound), output=output)
            subprocess.run([exe, "--verify-diff", "resume-loop", path, app], check=True, timeout=180, env=env)
            if ini.read_bytes() != before or any(p.name.lower().startswith("save") for p in data.iterdir()):
                raise ValueError("Options replay modified the input installation")
