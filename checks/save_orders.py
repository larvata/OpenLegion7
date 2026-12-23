"""Save slot 7 during a campaign and replay 120 frames of input after loading it."""
import argparse
from pathlib import Path

from campaign_orders import parse_case
from orders_loop import OrderScenario
from save import SaveScenario
from slot_startup import compare_slot


class SaveOrders(OrderScenario):
    source = "save_orders.s"
    buffered_trace = (0x6000000, 512)

    def __init__(self, name):
        self.case = parse_case(name + ":240")
        self.side, self.number = self.case.side, self.case.number
        self.frames = self.case.frames
        self.reserve_sort_range = self.case.reserve_sort_range

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        SaveScenario(5).stage_slot(boot, mapped)

    def inputs(self):
        return self.case.inputs()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("cases", nargs="+", type=SaveOrders, metavar="MISSION:VARIANT")
    args = parser.parse_args()
    for test in args.cases:
        print(f"{test.case.mission} variant {test.case.variant}, save after frame 120", flush=True)
        compare_slot(args.legion, args.app, test, orders=True)
