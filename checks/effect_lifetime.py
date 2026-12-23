"""Play effects across a complete XM unload and menu restart."""
from pathlib import Path
import struct
import sys
from play_loop import stage_audio
from probe import BASE, LOAD
from tables import compare


class EffectLifetime:
    source = "effect_lifetime.s"
    wave_output = True
    buffered_trace = (0xb000000, 208)

    def prepare(self, app, boot, mapped):
        stage_audio(app, boot, mapped)
        # Stop immediately after the menu's 500 ms wait and its two
        # sample requests. Route file operations to the guest buffers.
        mapped[0x514b1] = mapped[0xd601] = 0xc3
        for rva, target in ((0x9c410, LOAD + 32 + 512), (0x9c330, LOAD + 32 + 608),
                            (0x9e870, 0x489f52), (0x9c980, 0x489f80)):
            struct.pack_into("<Bi", mapped, rva, 0xe9, target - (BASE + rva + 5))


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "effect-lifetime", EffectLifetime())
