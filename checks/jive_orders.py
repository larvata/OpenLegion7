"""Exercise alternate mission profiles from direct campaign starts."""
import argparse
import os
from pathlib import Path
import struct

from campaign_loop import MISSIONS
from campaign_orders import CampaignOrders
from tables import compare
from window_orders import stage_keys


# Milliseconds to add to GetTickCount at 0x415586 for G13. The axes
# select the two rolls stored at ESP+0x28 (3..6) and ESP+0xe4 (1..4).
# The actual values and every PAStart candidate come from the PE.
TICK_OFFSETS = (
    (16, 23, 0, 1),
    (8, 4, 14, 3),
    (2, 40, 24, 12),
    (6, 26, 33, 10),
)


class JiveOrders(CampaignOrders):
    source = "jive_orders.s"
    language = 1
    buffered_trace = (0x6000000, 728)

    def __init__(self, mission, rolls=(0, 0)):
        super().__init__(mission, MISSIONS.index(mission) % 8, 240)
        self.rolls = rolls
        self.startup_tick = 0x12345678
        if mission == "G13":
            a, b = rolls
            if not (3 <= a <= 6 and 1 <= b <= 4):
                raise ValueError("G13 requires a pair of placement rolls")
            self.source = "jive_placement.s"
            self.startup_tick += TICK_OFFSETS[a-3][b-1]

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        stage_keys(boot)
        struct.pack_into("<IHH", boot, 0x90364, self.startup_tick, *self.rolls)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("missions", nargs="+", choices=MISSIONS, metavar="MISSION")
    parser.add_argument("--roll", type=int, choices=range(3, 7), help="G13 first roll, test all four second rolls")
    args = parser.parse_args()
    if args.roll and args.missions != ["G13"]:
        parser.error("--roll applies only to G13")
    os.environ["SDL_VIDEO_DRIVER"] = "dummy"
    for mission in args.missions:
        pairs = [(0, 0)]
        if mission == "G13":
            # One millisecond separates a repeating PAStart search
            # from a complete opening under the same clock.
            pairs = [(args.roll, b) for b in range(1, 5)] if args.roll else [(3, 3), (3, 4)]
        for pair in pairs:
            scenario = JiveOrders(mission, pair)
            print(f"{mission} alternate text, variant {scenario.variant}, tick {scenario.startup_tick:#x}", flush=True)
            compare(args.legion, args.app, "jive-orders", scenario)
