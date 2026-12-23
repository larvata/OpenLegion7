"""Compare campaign input across startup clocks, seeds and original display settings."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from campaign_loop import MISSIONS
from campaign_orders import CampaignOrders
from probe import run
from startup_settings import PROFILES, startup_settings, write_settings
from window_orders import stage_keys


class ProfileLoop(CampaignOrders):
    source = "profile_loop.s"
    buffered_trace = (0x6000000, 728)

    def __init__(self, mission):
        index = MISSIONS.index(mission)
        super().__init__(mission, (5 * index) % 8, 240)
        self.params = PROFILES[index % len(PROFILES)]

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        stage_keys(boot)
        struct.pack_into("<III", boot, 0x90360, *self.params[:3])
        startup_settings(app, boot)


def capture(original, root, scenario):
    app = root / "app"
    app.mkdir()
    write_settings(original, app, scenario.params)
    path = root / "trace"
    with path.open("w+b") as output:
        run(app, scenario=scenario, output=output)
    return path, app


def compare(exe, original, scenario):
    with tempfile.TemporaryDirectory() as folder:
        path, app = capture(original, Path(folder), scenario)
        env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
        subprocess.run([exe, "--verify-diff", "profile-loop", path, app], check=True, env=env, timeout=180)
        # Use the same installation through the regular mission launcher.
        # Its smoke mode has a fixed clock and idle input.
        subprocess.run([exe, "--smoke-mission", scenario.mission, app], check=True, env=env, timeout=120)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("missions", nargs="+", choices=MISSIONS, metavar="MISSION")
    args = parser.parse_args()
    for mission in args.missions:
        scenario = ProfileLoop(mission)
        print(f"{mission} variant {scenario.variant}, profile {scenario.params}", flush=True)
        compare(args.legion, args.app.resolve(), scenario)
