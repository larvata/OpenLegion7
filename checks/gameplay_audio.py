"""Gameplay calls with the original campaign sample bank, XM tracker and waveOut ring."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from probe import BASE, child, run


class GameplayAudio:
    source = "gameplay_audio.s"

    def prepare(self, app, boot, mapped):
        # Match the single-player step fixture's initial CRT state.
        struct.pack_into("<I", boot, 0x85000, 1)
        text = child(child(app, "data"), "gametext.txt").read_bytes()
        for i, row in enumerate(text.splitlines()):
            struct.pack_into("<80s", mapped, 0x85ef60 - BASE + i*80, row)
        events = []

        def card(kind, x=50, y=37, flags=0, unit=4):
            events.append((kind, x, y, flags, unit))

        for kind in (27, 49, 1, 30, 31, 6, 2, 3, 4, 14, 16, 28, 50, 0, 7, 23, 29):
            card(kind)
        card(6, flags=0x40000)
        card(4, 42, 29, unit=17)
        for x, y in ((30, 38), (70, 30), (96, 37), (51, 36)):
            card(3, x, y)
            card(4, x, y)
        for level, cooldown in ((151, 0), (152, 1), (152, 2), (152, 0)):
            events.append((100, level, cooldown, 0, 0))
        for team in (2, 1):
            for discount in (0, 1):
                events.append((101, team, discount, 0, 0))
        struct.pack_into("<II", boot, 0x8a000, len(events), 0x18a100)
        for i, event in enumerate(events):
            struct.pack_into("<5I", boot, 0x8a100 + i*20, *event)

    def capture(self, app):
        bgms = [p for p in child(app, "sfx").iterdir() if p.name.lower().startswith("bgm")
                and p.suffix.lower() == ".xm"]
        return run(app, xm=bgms, soundtrack=True, scenario=self)


if __name__ == "__main__":
    app = Path(sys.argv[2])
    with tempfile.TemporaryDirectory() as tmp:
        ref = Path(tmp) / "gameplay.bin"
        ref.write_bytes(GameplayAudio().capture(app))
        subprocess.run([sys.argv[1], "--verify-diff", "gameplay-audio", ref, app], check=True)
