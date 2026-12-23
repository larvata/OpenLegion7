"""Replay mission timing and fog animation with a disabled DirectDraw surface."""
from pathlib import Path
import sys
from tables import compare, child


class LoopScenario:
    source = "mission_loop.s"

    def prepare(self, app, boot, mapped):
        for i, name in enumerate(("foggy.bim", "snowfog.bim", "indfog.bim")):
            bank = child(child(app, "gfx"), name).read_bytes()
            if len(bank) != 16740:
                raise ValueError(f"unexpected {name} size {len(bank)}")
            start = 0xb0000 + i * 0x5000
            boot[start:start + len(bank)] = bank
        # Return immediately at the repeat branch or on the inactive entry path.
        for offset in (0x1d211, 0x1d217):
            mapped[offset] = 0xc3


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "mission-loop", LoopScenario())
