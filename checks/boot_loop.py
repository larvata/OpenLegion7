"""Original campaign selection and the first 120 submissions in a single guest."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from launch import isolated_data, sound_settings
from front_startup import FrontStartup, click
from live_loop import LiveScenario
from play_loop import stage_audio
from probe import BASE, child, run


class BootLoop(LiveScenario):
    source = "boot_loop.s"
    frames = 120
    slot_labels = True
    timeout = 180
    buffered_trace = (0x8000000, 512)

    def __init__(self, side, sound=False):
        self.side = side
        self.number = 1
        self.wave_output = sound
        if sound:
            self.source = "boot_audio.s"
            self.buffered_trace = (0xd000000, 576)

    def prepare(self, app, boot, mapped):
        actions = click(320, 182) + click(537 if self.side else 103, 210) + [(320, 240, 0)] * 4
        entry = FrontStartup(actions)
        if not self.slot_labels:
            entry.labels = {}
        entry.prepare(app, boot, mapped)
        while boot[self.file_offset]:
            self.file_offset += 64
        address = 0x6000000
        if self.wave_output:
            # The first campaign selection draws offset seven. Reserve
            # the other module slots for the opening soundtrack.
            files = {f.name.lower() for f in child(app, "sfx").iterdir()
                     if f.suffix.lower() in (".smp", ".wav")}
            files.update(("title.xm", "stats.xm", "bgm9.xm", "bgm18.xm"))
            stage_audio(app, boot, mapped, "intro.xm", files=files)
            address = 0xa200000  # past the final waveOut ring
        mapped.extend(bytes(address - BASE - len(mapped)))
        super().prepare(app, boot, mapped)


if __name__ == "__main__":
    exe, original = sys.argv[1], Path(sys.argv[2]).resolve()
    with tempfile.TemporaryDirectory() as folder:
        app = Path(folder) / "app"
        app.mkdir()
        _, ini = isolated_data(original, app)
        sound = sys.argv[3:] == ["--sound"]
        mode = "boot-audio" if sound else "boot-loop"
        ini.write_bytes(sound_settings(original, sound))
        for side in (0, 1):
            reference = Path(folder) / ("B1" if side else "G1")
            with reference.open("w+b") as out:
                run(app, scenario=BootLoop(side, sound), output=out)
                out.seek(16)
                if struct.unpack("<H", out.read(2))[0] != side:
                    raise ValueError("Wrong campaign selected in startup")
            subprocess.run([exe, "--verify-diff", mode, reference, app], check=True, timeout=180,
                           env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"))
