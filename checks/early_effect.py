"""Compare effects starting before and after the first tracker tick."""
from pathlib import Path
import struct
import sys

from effect_lifetime import EffectLifetime
from tables import compare


class EarlyEffect(EffectLifetime):
    source = "early_effect.s"

    def __init__(self, rate, mode):
        self.rate, self.mode = rate, mode

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        mapped[0x514a6] = 0xc3  # before the first Sleep in the menu
        struct.pack_into("<II", boot, 0xd0090, self.rate, self.mode)


if __name__ == "__main__":
    for mode, rate in enumerate((11025, 22050, 22050, 44000)):
        compare(sys.argv[1], Path(sys.argv[2]), "early-effect", EarlyEffect(rate, mode))
