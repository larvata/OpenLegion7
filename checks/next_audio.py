"""Supply the last victory tick and compare playback across two missions."""
import argparse
import os
from pathlib import Path

from orders_loop import OrdersLoop
from tables import compare
from victory_audio import VictoryAudio


class NextAudio(VictoryAudio):
    source = "next_audio.s"
    buffered_trace = (0xb000000, 1024)
    # Stop part way through a 125 ms device interval.
    frames = 52

    def __init__(self, mission):
        self.side = "GB".index(mission[0])
        self.number = int(mission[1:])

    def inputs(self):
        return OrdersLoop("groups").inputs()[:self.frames * 12]


if __name__ == "__main__":
    os.environ.update(SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("missions", nargs="*", metavar="MISSION")
    args = parser.parse_args()
    for mission in args.missions or ["G8"]:
        if mission not in {f"{s}{n}" for s in "GB" for n in range(1, 15)}:
            parser.error(f"expected G1 through G14 or B1 through B14, got {mission}")
        print(f"{mission} transition with audio", flush=True)
        compare(args.legion, args.app, "next-audio", NextAudio(mission))
