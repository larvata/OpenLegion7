"""Run the live orders through the PE window procedure and SDL dummy driver."""
from pathlib import Path
import os
import sys

from orders_loop import OrdersLoop, REPLAYS
from tables import compare
from window_input import keys


def stage_keys(boot):
    # Keep the scan-code table below the input array at 0x191000.
    for scan, usage in keys():
        boot[0x90e00 + scan] = usage


class WindowOrders(OrdersLoop):
    source = "window_orders.s"

    def __init__(self, replay="groups"):
        super().__init__(replay)
        if self.frames > 120:
            self.buffered_trace = (0x6000000, 864)

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        stage_keys(boot)


if __name__ == "__main__":
    os.environ["SDL_VIDEO_DRIVER"] = "dummy"
    for name in sys.argv[3:] or REPLAYS:
        compare(sys.argv[1], Path(sys.argv[2]), "window-orders", WindowOrders(name))
