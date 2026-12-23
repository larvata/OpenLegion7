"""Post-briefing state up to GetLocalTime."""
from pathlib import Path
import sys
from tables import OffsetScenario, compare


class ResetScenario(OffsetScenario):
    stop = 0xfbff
    open_offset = 768
    buffered_trace = (0x4000000, 256)
    source = "mission_reset.s"

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        mapped[0xff40] = 0xc3


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "mission-reset", ResetScenario())
