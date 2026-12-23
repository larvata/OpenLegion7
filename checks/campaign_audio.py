"""Run a campaign order sequence with the PE mixer and a 125 ms device clock."""
import argparse
from pathlib import Path

from campaign_orders import CampaignOrders, parse_case
from play_loop import stage_audio
from tables import compare


class CampaignAudio(CampaignOrders):
    source = "play_loop.s"
    wave_output = True

    def __init__(self, case):
        super().__init__(case.mission, case.variant, case.frames)
        # The first 176 MiB hold the executable, staged files and XM heap.
        # Each timer adds a complete 176,400-byte ring to the trace.
        capacity = 880 if self.frames <= 500 else 1250 if self.frames <= 2000 else 1776
        self.buffered_trace = (0xb000000, capacity)

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        stage_audio(app, boot, mapped)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("cases", nargs="+", type=parse_case, metavar="MISSION:VARIANT[:FRAMES]")
    args = parser.parse_args()
    for case in args.cases:
        print(f"{case.mission} variant {case.variant} with audio, up to {case.frames} iterations", flush=True)
        compare(args.legion, args.app, "play-loop", CampaignAudio(case))
