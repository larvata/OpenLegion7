"""Replay off-map reads and writes with varied campaign startup settings."""
import argparse
from pathlib import Path
import subprocess
import tempfile

from campaign_orders import CampaignOrders
from profile_loop import ProfileLoop, capture
from startup_settings import PROFILES


# Mission, input variant, settings index, language, iterations.
CASES = {
    "G6-west": ("G6", 8, 3, 0, 480),
    "G6-balance": ("G6", 10, 5, 0, 480),
    "G9-air-group": ("G9", 15, 1, 1, 4400),
    "G9-air": ("G9", 9, 1, 1, 4400),
    "B4-gap": ("B4", 66, 1, 1, 2480),
    "B4-message": ("B4", 14, 1, 1, 2760),
    "G14-vent": ("G14", 19, 0, 1, 4224),
    # The deck dealt for profile 3 burns a figure at the east edge.
    "G13-metal": ("G13", 20, 3, 0, 120),
    "G13-key": ("G13", 10, 4, 0, 3600),
}


class ProfileOrders(ProfileLoop):
    source = "profile_orders.s"

    def __init__(self, name):
        mission, variant, profile, self.language, frames = CASES[name]
        CampaignOrders.__init__(self, mission, variant, frames)
        self.params = PROFILES[profile]
        if self.language:
            self.source = "jive_profile_orders.s"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("cases", nargs="+", choices=CASES)
    args = parser.parse_args()
    for name in args.cases:
        print(f"{name} {CASES[name]}", flush=True)
        with tempfile.TemporaryDirectory() as folder:
            scenario = ProfileOrders(name)
            path, app = capture(args.app.resolve(), Path(folder), scenario)
            subprocess.run([args.legion, "--verify-diff", "profile-orders", path, app], check=True, timeout=180)
