"""Run the simulation step at 0x416fe0 through the single-player epilogue."""
from pathlib import Path
import sys
from tables import compare


class StepScenario:
    source = "mission_step.s"
    buffered_trace = (0x1000000, 256)  # guest start and RAM in MiB

    # GameText rows at 0x85ef60, 80 bytes apart, and team names at 0x78b770.
    rows = {0: b"Budget Allotment: %dcr Kills:%d", 7: b"Target", 8: b"Range %d", 278: b"(Power Up:)",
            1: b"%s %s gets hammered", 2: b"%s %s suffers heavy losses",
            3: b"%s %s takes a stomping", 4: b"%s %s gets pulverised",
            205: b"Private", 206: b"Corporal", 207: b"Sergeant", 208: b"Lieutenant",
            209: b"Captain", 210: b"Major", 276: b'Ready (OK)', 277: b'Icon %d', 211: b'Tank', 212: b'Mech', 213: b'', 214: b'Walker (B)', 402: b'Big\xcc\xec', 403: b'Gun', 423: b'Busy', 9: b'Resume Game', 10: b'Quit (Y)', 11: b'Surrender', 12: b'Q\xb2 r', 13: b'Time %d', 14: b'W' * 79, 15: b'Surrendered', 19: b'Special unit', 20: b'OFFER', 21: b'%s wants %s', 22: b'Pay %d for %s', 23: b'Help %s', 24: b'Unit reward', 25: b'Reward %d', 27: b'Left %d:%02d', 28: b'Hurry %d.%02d', 29: b'Contract done', 30: b'%s reached %s', 31: b'You are %s', 83: b'Bldg0', 85: b'Bldg2', 86: b'Bldg3', 87: b'Bldg4', 197: b'Side A', 198: b'Side B', 199: b'Side C', 200: b'Side D', 201: b'Side E', 202: b'Side F', 203: b'Side G', 204: b'Side H', 5: b"Reinforcements have arrived",
            283: b"%s %s starts self-destruct", 291: b"Enemy %s", 292: b"Repairing",
            39: b"Low Power", 40: b"Insufficient funds for repair", 41: b"Construction complete",
            34: b"Your base is under attack", 36: b"Base under attack", 37: b"Unit lost"}
    names = {1: b"Alpha", 2: b"Bravo Company of the Seventh Legion", 3: b"C"}

    def prepare(self, app, boot, mapped):
        for row, text in self.rows.items():
            start = 0x85ef60 + 80 * row - 0x400000
            if start + 80 > len(mapped):
                raise ValueError("GameText rows outside the mapped image")
            mapped[start:start + len(text) + 1] = text + b"\0"
        for team, text in self.names.items():
            start = 0x78b770 + 128 * team - 0x400000
            mapped[start:start + len(text) + 1] = text + b"\0"


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "mission-step", StepScenario())
