"""Compare the opening movie, title, menu and fade with the PE mixer running."""
from pathlib import Path
import re
import struct
import sys
import tempfile

from front_startup import FrontStartup, enter, escape, good, bad, click
from launch import isolated_data
from play_loop import stage_audio
from probe import BASE, child
from tables import compare


class OpeningAudio(FrontStartup):
    source = "opening_audio.s"
    wave_output = True
    buffered_trace = (0xb000000, 320)

    def __init__(self, actions, config=(44000, 3, 64, 64), *, cancel=600):
        super().__init__(actions)
        self.config = config
        self.cancel = cancel
        if not cancel:
            self.buffered_trace = (0xd000000, 2240)
            self.timeout = 360

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        stage_audio(app, boot, mapped, "intro.xm", files=("title.xm", "stats.xm", "opclick.wav"))
        struct.pack_into("<I", boot, 0xd0044, self.cancel)
        if not self.cancel:
            # The tracker's last device buffer starts at 0xa1c0000.
            addr = 0xa200000
            mapped.extend(bytes(addr - BASE - len(mapped)))
            data = child(child(app, "anim"), "intro.ws1").read_bytes()
            struct.pack_into("<8I", boot, self.movie_offset + 32, addr, len(data), addr,
                             0x141, 0, 0, len(data), 0)
            mapped.extend(data)

    def install(self, original, app):
        _, ini = isolated_data(original, app)
        data = child(original, "siege.ini").read_bytes()
        for key, value in zip(("UseSound", "mixrate", "mixtype", "musicvol", "soundvol"), (1, *self.config)):
            data, count = re.subn(rb"(?im)^" + key.encode() + rb"=\d+",
                                  f"{key}={value}".encode(), data)
            if count != 1:
                raise ValueError(f"Missing or repeated {key}")
        ini.write_bytes(data)


cases = [
    OpeningAudio([enter] + good),
    OpeningAudio(click(320, 182) + bad),
    OpeningAudio([escape]),
    OpeningAudio([enter] + good, (11025, 0, 128, 0)),
    OpeningAudio([enter] + bad, (22050, 1, 25, 107)),
    OpeningAudio(click(320, 266) + click(45, 164) + click(45, 190) +
                 [(60, 274, 1), (100, 274, 1), (110, 274, 0), (42, 302, 1),
                  (164, 302, 1), (164, 302, 0), enter, escape], (22050, 2, 0, 128)),
    OpeningAudio([enter] + good, cancel=0),
]


if __name__ == "__main__":
    original = Path(sys.argv[2]).resolve()
    for index in map(int, sys.argv[3:]) if len(sys.argv) > 3 else range(len(cases)):
        scenario = cases[index]
        print(f"Opening {index} {scenario.config} cancel {scenario.cancel}", flush=True)
        with tempfile.TemporaryDirectory() as folder:
            app = Path(folder)
            scenario.install(original, app)
            compare(sys.argv[1], app, "opening-audio", scenario)
