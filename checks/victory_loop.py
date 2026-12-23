"""Play B10 to victory and observe the original transition into B11."""
import os
from pathlib import Path
import struct
import sys

from next_loop import stage_next
from orders_loop import OrderScenario, OrdersLoop
from tables import compare
from window_orders import stage_keys


class VictoryLoop(OrderScenario):
    source = "victory_loop.s"
    buffered_trace = (0x6000000, 2688)
    timeout = 900
    reserve_sort_range = False  # Neither script Shift-drags an empty selection.
    side, number = 1, 10

    def __init__(self, weapon=2):
        self.weapon = weapon
        self.frames = {2: 2493, 0: 2500}[weapon]

    def inputs(self):
        # Select the three soldiers and click one of their weapon buttons.
        button = 162 + 52 * self.weapon
        events = {
            3: (136, 53, 1), 5: (500, 230, 1), 7: (500, 230), 9: (320, 240),
            11: (button, 438), 12: (button, 438, 1), 14: (button, 438), 15: (320, 240),
        }
        # Click radar cells along the corridor. Allow the group to stop
        # and fire before moving again. The last cell is inside the exit.
        route = ((18, 42, 27), (450, 60, 27), (775, 79, 35), (1030, 85, 53),
                 (1350, 85, 77), (1650, 100, 89), (1930, 106, 102), (2220, 121, 102))
        for start, x, y in route:
            click = (4 + x, 4 + y)
            events.update({start: click, start + 2: (*click, 1), start + 4: click, start + 6: (330, 275)})
        data = bytearray()
        event = (320, 240)
        for frame in range(1, self.frames + 1):
            event = events.get(frame, event)
            data.extend(struct.pack("<6H", *event, *([0] * (6 - len(event)))))
        return data

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        stage_keys(boot)
        self.song = stage_next(self, app, boot, mapped)
        following = OrdersLoop("groups").inputs()
        if self.frames * 12 > 0xa000 or len(following) != 120 * 12:
            raise ValueError("Unexpected input size for B10 and B11")
        boot[0x9b000:0x9b000 + len(following)] = following


if __name__ == "__main__":
    os.environ["SDL_VIDEO_DRIVER"] = "dummy"
    for weapon in sys.argv[3:] or ["2"]:
        compare(sys.argv[1], Path(sys.argv[2]), "victory-loop", VictoryLoop(int(weapon)))
