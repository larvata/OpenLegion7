"""Single-player replay with waveOut and original XM and sample storage."""
from pathlib import Path
import struct
import sys
from orders_loop import OrdersLoop
from probe import BASE, child
from tables import compare


class PlayLoop(OrdersLoop):
    source = "play_loop.s"
    wave_output = True
    buffered_trace = (0xb000000, 768)

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        stage_audio(app, boot, mapped)


def stage_audio(app, boot, mapped, song=None, *, files=None):
    # Use loose SFX via the tracker's memory seek/read wrappers, leaving
    # fread intact for the briefing and level files.
    for rva, dest in ((0x89f0c, 0x489f52), (0x89f25, 0x489f80)):
        struct.pack_into("<Bi", mapped, rva, 0xe8, dest - (BASE + rva + 5))
    if files is None:
        struct.pack_into("<Bi", mapped, 0x6f827, 0xe9, 0x46f885 - 0x46f82c)
    cursor = 0xb4000
    if BASE + len(mapped) >= 0x2200000:
        raise ValueError("Graphics overlap the loading heap")
    mapped.extend(bytes(0x6000000 - BASE - len(mapped)))
    if song:
        data = child(child(app, "anim"), song).read_bytes()
        struct.pack_into("<II40s", boot, cursor, BASE + len(mapped), 0, ("c\\\\anim\\" + song).encode())
        mapped.extend(data)
        cursor += 48
    for path in child(app, "sfx").iterdir():
        if files and path.name.lower() not in files:
            continue
        if path.suffix.lower() not in (".wav", ".smp", ".xm"):
            continue
        name = ("sfx\\" + path.name.lower()).encode()
        if len(name) >= 40 or cursor >= 0xb8000:
            raise ValueError("Unexpected audio directory")
        struct.pack_into("<II40s", boot, cursor, BASE+len(mapped), 0, name)
        mapped.extend(path.read_bytes())
        cursor += 48
    if BASE + len(mapped) >= 0x8000000:
        raise ValueError("Audio files overlap tracker storage")


if __name__ == "__main__":
    for replay in sys.argv[3:] or ("groups", "cards", "construction"):
        compare(sys.argv[1], Path(sys.argv[2]), "play-loop", PlayLoop(replay))
