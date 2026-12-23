"""Run additional campaigns through the ordinary briefing and live scheduler."""
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile
from live_loop import LiveScenario
from probe import run


def capture(app, mission, frames=120):
    scenario = LiveScenario()
    scenario.side = "GB".index(mission[0])
    scenario.number = int(mission[1:])
    scenario.frames = frames
    if frames > 1200:
        scenario.timeout = 600
        scenario.buffered_trace = (0x6000000, 896)
    header = struct.pack("<2H", scenario.side, scenario.number)
    return header + run(app, scenario=scenario)


MISSIONS = tuple(f"{side}{number}" for side in "GB" for number in range(1, 16))
DEFAULT = ("G1", "B1", "B7", "B3", "G7", "G6", "G2", "G4", "G14", "B2")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--extended", action="store_true", help="all 30 campaigns through exit or 4,800 frames")
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("missions", nargs="*", metavar="MISSION", help="limit the run to named missions, e.g. G1 B11")
    args = parser.parse_args()
    for mission in args.missions:
        if mission not in MISSIONS:
            parser.error(f"unknown mission {mission}")
    with tempfile.TemporaryDirectory() as folder:
        reference = Path(folder) / "mission.bin"
        for mission in args.missions or (MISSIONS if args.extended else DEFAULT):
            if args.extended:
                frames = 4800
            else:
                # G2 passes the power-up spawn and kept order at 2,045.
                frames = {"G1": 4800, "B1": 4800, "G2": 2400}.get(mission, 1200)
            print(f"Capturing {mission} for up to {frames} iterations", flush=True)
            reference.write_bytes(capture(args.app, mission, frames))
            subprocess.run([args.legion, "--verify-diff", "campaign-loop", reference, args.app], check=True)
