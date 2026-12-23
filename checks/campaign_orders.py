"""Replay deterministic groups, cards, scrolling and orders from a campaign start."""
import argparse
from pathlib import Path
import random
import struct

from campaign_loop import MISSIONS
from orders_loop import OrderScenario, OrdersLoop
from tables import compare


OPENINGS = {"G1": "construction", "B1": "scrolled", "G2": "cards", "G4": "capture", "B3": "dark"}


def inputs(mission, variant, frames):
    # This generator only selects input events. Both games keep their
    # ordinary campaign seeds, timer reads and random streams.
    choices = random.Random(variant + 1234 * int(mission[1:]) + ord(mission[0]))
    data = bytearray()

    def hold(count, x=320, y=240, left=0, right=0, key=0, second=0):
        data.extend(struct.pack("<6H", x, y, left, right, key, second) * count)

    def point():
        return choices.randrange(136, 630), choices.randrange(52, 390)

    if variant == 0:
        data.extend(OrdersLoop(OPENINGS.get(mission, "groups")).inputs())
    else:
        hold(5)
    while len(data) < frames * 12:
        x, y = point()
        action = choices.randrange(12)
        if action < 3:
            shift = choices.choice((0, 0, 0, 42))
            a, b = point()
            hold(2, 141, 64, 1, 0, shift)
            hold(1, 300, 180, 1, 0, shift)
            hold(2, 587, 370, 1, 0, shift)
            hold(4, 587, 370, 0, 0, shift)
            hold(1, 587, 370)
            hold(2, a, b, 1)
            hold(2, a, b)
        elif action == 3:  # drag a card onto the field
            a = choices.choice((474, 505, 533, 573, 603))
            hold(2, a, 18)
            hold(2, a, 18, 1)
            hold(2, 420, 80, 1)
            hold(1, x, y, 1)
            hold(3, x, y)
        elif action == 4:
            edge = choices.choice(((0, 250), (639, 296), (310, 0), (410, 479)))
            hold(choices.randint(5, 26), *edge)
            hold(4, x, y)
        elif action == 5:  # store or recall a group
            hold(1, x, y, 0, 0, choices.randrange(2, 12), choices.choice((29, 0)))
            hold(3, x, y)
        elif action == 6:  # panel, placement and confirmation
            a = choices.randrange(145, 598)
            hold(2, a, 448, 1)
            hold(2, a, 401, 1)
            hold(2, x, y, 1)
            hold(3, x, y)
            hold(2, x, y, 1)
            hold(4, x, y)
        elif action == 7:
            a, b = choices.randrange(5, 119), choices.randrange(32, 143)
            hold(2, a, b, 1)
            hold(2, a, b)
        elif action == 8:
            key = choices.choice((15, 0xc7, 0xcf, 0xc8, 0xd0, 0x13, 0x1f, 0x22, 0x2f, 0xcb, 0xcd, 57))
            hold(1, x, y, 0, 0, key)
            hold(4, x, y)
        else:
            hold(2, x, y, int(action != 9), int(action == 9))
            hold(3, x, y)
        hold(choices.randrange(4, 26), *point())
    return data[:frames * 12]


class CampaignOrders(OrderScenario):
    timeout = 900

    def __init__(self, mission, variant, frames):
        self.mission, self.variant, self.frames = mission, variant, frames
        self.side = "GB".index(mission[0])
        self.number = int(mission[1:])
        self.reserve_sort_range = mission in ("G5", "G8", "G11", "G14", "B5", "B10", "B14")
        if frames > 500:
            self.buffered_trace = (0x6000000, 912 if frames <= 1200 else 1320)

    def inputs(self):
        return inputs(self.mission, self.variant, self.frames)


def parse_case(value):
    try:
        mission, index, *length = value.split(":")
        variant = int(index)
        frames = int(length[0]) if length else 4800
    except ValueError:
        raise argparse.ArgumentTypeError("expected MISSION:VARIANT[:FRAMES]") from None
    if mission not in MISSIONS or not 0 <= variant <= 7 or len(length) > 1 or not 30 <= frames <= 4800:
        raise argparse.ArgumentTypeError(f"invalid mission, variant or frame count in {value}")
    return CampaignOrders(mission, variant, frames)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("cases", nargs="+", type=parse_case, metavar="MISSION:VARIANT[:FRAMES]")
    args = parser.parse_args()
    for scenario in args.cases:
        print(f"{scenario.mission} variant {scenario.variant}, up to {scenario.frames} iterations", flush=True)
        compare(args.legion, args.app, "orders-loop", scenario)
