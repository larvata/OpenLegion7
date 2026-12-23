"""Play a running XM through the 0x41d217 fade, movie and credits."""
from pathlib import Path
import struct
import sys

from mission_flow import MissionFlow
from probe import BASE, child
from tables import compare


class TransitionAudio(MissionFlow):
    source = "transition_audio.s"
    wave_output = True
    buffered_trace = (0xb000000, 256)

    def __init__(self, *args, config=(44000, 3, 57, 73), **kwargs):
        super().__init__(*args, **kwargs)
        self.config = config

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        struct.pack_into("<4I", boot, 0xd0090, *self.config)
        for rva, dest in ((0x89f0c, 0x489f52), (0x89f25, 0x489f80)):
            struct.pack_into("<Bi", mapped, rva, 0xe8, dest - (BASE + rva + 5))
        struct.pack_into("<Bi", mapped, 0x6f827, 0xe9, 0x46f885 - 0x46f82c)
        mapped[0x14cd7] = mapped[0x1cfb6] = 0xc3
        start = 0x4b4ce8 + (1200 if self.team else 0) + 600 - BASE
        row = start + 40*max(0, min(14, self.params[1]-2))
        song = mapped[row:row+40].split(b"\0", 1)[0].decode()
        names = (("sfx\\", "bgm3.xm"), ("C\\\\anim\\", song), ("sfx\\", "bgm17.xm"))
        struct.pack_into("<32s", boot, 0xd0060, b"sfx\\bgm3.xm")
        for i, (prefix, name) in enumerate(names):
            data = child(child(app, "sfx" if prefix == "sfx\\" else "anim"), name).read_bytes()
            struct.pack_into("<II40s", boot, 0xb4000 + 48*i, BASE + len(mapped), 0, (prefix+name).lower().encode())
            mapped.extend(data)
        if BASE + len(mapped) >= 0x2400000:
            raise ValueError("Transition audio overlaps the graphics heap")


cases = [TransitionAudio(0, 16), TransitionAudio(1, 16),
         TransitionAudio(0, 2), TransitionAudio(1, 5, depth=0),
         TransitionAudio(0, 1, result=-1), TransitionAudio(1, 3, result=0, slot=7),
         TransitionAudio(0, 16, config=(11025, 0, 128, 0)),
         TransitionAudio(1, 16, config=(22050, 2, 0, 128)),
         TransitionAudio(1, 3, config=(22050, 1, 25, 107)),
         TransitionAudio(0, 16, config=(44000, 3, 128, 128))]


if __name__ == "__main__":
    for index in (map(int, sys.argv[3:]) if len(sys.argv) > 3 else range(len(cases))):
        compare(sys.argv[1], Path(sys.argv[2]), "transition-audio", cases[index])
