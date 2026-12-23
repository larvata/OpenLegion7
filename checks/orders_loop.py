"""Play clicks, drags, group keys, messages and battle cards through campaign missions."""
from pathlib import Path
import struct
import sys

from live_loop import LiveScenario
from probe import BASE
from tables import compare


REPLAYS = ("groups", "construction", "messages", "empty", "scrolled", "cards", "capture", "dark", "editor")

# Exercise the original's reads outside the nominal unit and terrain
# tables through the same window event path as the ordinary orders.
EDGE_ORDERS = {
    # B3. The building scan finishes at index 799 before FindGoodDest.
    "blocked": ("B", 3, {
        6: (276, 252, 1), 8: (276, 252), 11: (560, 74),
        23: (141, 64, 1), 25: (300, 180, 1), 26: (587, 370, 1), 28: (587, 370),
        33: (596, 358, 1), 35: (596, 358),
    }),
    # G13. Issue a radar order with a formation extending past x=0.
    "formation": ("G", 13, {
        6: (141, 64, 1), 8: (300, 180, 1), 9: (587, 370, 1), 11: (587, 370),
        16: (273, 292, 1), 18: (273, 292), 20: (181, 119),
        32: (310, 0), 46: (187, 388), 50: (392, 211), 57: (36, 77, 1), 59: (36, 77),
    }),
    # G11. Releasing Shift over an empty area leaves 1520 in 0x78bd70.
    "indoor": ("G", 11, {
        6: (410, 479), 27: (598, 289), 31: (340, 190), 51: (639, 296),
        71: (226, 220), 75: (440, 135), 90: (141, 64, 1, 0, 42),
        92: (300, 180, 1, 0, 42), 93: (587, 370, 1, 0, 42),
        95: (587, 370, 0, 0, 42), 99: (587, 370),
    }),
    # Visit the last column with and without the troop2d pointer in view.
    "corner": ("G", 13, {3: (639, 0), 79: (320, 240)}),
    "fog": ("B", 12, {6: (591, 200, 1), 8: (591, 200), 11: (378, 237), 17: (639, 296)}),
}


def empty_drag(start, x, y):
    return {start: (x, y, 1, 0, 42), start + 2: (x + 44, y + 37, 1, 0, 42),
            start + 4: (x + 44, y + 37, 0, 0, 42), start + 6: (x + 44, y + 37)}


def scroll_drag(reset, x, y):
    # Start in the top left. An edge scroll moves two cells and
    # arrow keys can supply the final single-cell increments.
    events = {3: (0, 0)}
    start = 3 + reset
    steps = max(x, y) // 2
    for i in range(steps):
        events[start + i] = (639 if i < x // 2 else 320, 479 if i < y // 2 else 240)
    stop = start + steps
    if (x | y) & 1:
        events[stop] = (320, 240, 0, 0, 0xcd if x & 1 else 0, 0xd0 if y & 1 else 0)
        stop += 1
    events[stop] = (320, 240)
    events.update(empty_drag(stop + 5, 250, 212))
    return events


# The last sort key in the released frame becomes the indoor panel index.
EDGE_ORDERS.update({
    "work": ("G", 5, {3: (0, 0), 15: (320, 240), **empty_drag(20, 461, 340)}),       # 1232
    "generator": ("G", 5, {3: (0, 0), 25: (320, 240), **empty_drag(30, 461, 340)}),  # 528
    "display": ("G", 8, empty_drag(5, 461, 340)),                                     # 2480
    "sent": ("B", 10, {3: (639, 240), 21: (320, 240), **empty_drag(26, 165, 100)}),   # 1808
    "packet": ("B", 10, {3: (639, 240), 24: (320, 240), **empty_drag(29, 165, 100)}), # 2064
    "queue": ("G", 14, {3: (0, 0), 22: (320, 240), **empty_drag(27, 390, 171)}),     # 2384
    "text": ("B", 5, scroll_drag(5, 32, 32)),         # 1168, 0x871310
    "counters": ("B", 10, scroll_drag(5, 42, 42)),   # 1552, 0x914b10
    "gap": ("G", 14, scroll_drag(56, 36, 36)),       # 1872, 0x99cf10
    "mapcy": ("G", 14, scroll_drag(56, 5, 24)),      # 240, 0x6e6110
    "effect": ("B", 5, scroll_drag(5, 31, 9)),        # 912, 0x804310
    "dependency": ("B", 5, scroll_drag(5, 37, 11)),  # 1104, 0x855f10
    "allocation": ("B", 10, scroll_drag(5, 68, 12)), # 2128, 0xa09f10
    "description": ("G", 5, scroll_drag(59, 54, 19)), # 2160, 0xa17910
    # B7. Drop a card while control mode 3 still references the selection.
    "cleared": ("B", 7, {2: (141, 64, 1), 3: (627, 286), 4: (563, 279, 1),
                         5: (573, 18), 45: (533, 18, 1), 50: (534, 262)}),
    "resource": ("B", 5, {3: (0, 0), 5: (639, 240), 46: (320, 240), **empty_drag(51, 184, 212)}),
    "reloc": ("G", 14, {3: (0, 0), 14: (320, 240), **empty_drag(19, 390, 171)}),
    "beyond": ("G", 14, empty_drag(5, 390, 171)),
})


REVEAL = (28, 0x2f, 0x1f, 0x2e, 0x1e, 0x31, 0x20, 0x26, 0x12, 28)


def type_keys(start, codes):
    events = {}
    for i, key in enumerate(codes):
        events[start + 2*i] = (320, 240, 0, 0, key)
        events[start + 2*i + 1] = (320, 240)
    return events


def click(start, x, y):
    return {start - 1: (x, y), start: (x, y, 1), start + 2: (x, y), start + 3: (320, 240)}


# 0x460c16 skips the backup with Shift. Vary the caller, the last
# printed building label and whether the draw list has a comparison.
EDGE_ORDERS.update({
    "hq-clipped": ("B", 2, {**click(4, 398, 59), **empty_drag(10, 250, 212)}),
    "hq-visible": ("B", 2, {3: (320, 0), 6: (320, 240), **click(12, 402, 216),
                              **empty_drag(17, 305, 111)}),
    "health": ("B", 2, {**click(4, 235, 70), **empty_drag(10, 250, 212)}),
    # Move the last line below the viewport. The numeric label remains.
    "power": ("B", 2, {**click(4, 234, 70), 8: (320, 0), 13: (320, 240, 0, 0, 0xc8),
                         14: (320, 240), **empty_drag(17, 250, 212)}),
    "primary-wall": ("G", 12, {**click(4, 369, 104), **empty_drag(10, 250, 212)}),
    "enemy-wall": ("G", 12, {**type_keys(3, REVEAL), 25: (639, 479), 31: (639, 240),
                               49: (320, 240), **click(56, 298, 232), **empty_drag(62, 250, 312)}),
    "enemy-power": ("G", 6, {**type_keys(3, REVEAL), 25: (639, 479), 29: (320, 240),
                               **click(36, 175, 365), **empty_drag(42, 288, 222)}),
    # Pin HQ and scroll until the last two candidates have different Y.
    "pinned": ("B", 2, {**click(4, 164, 420), 10: (320, 479), 18: (320, 240),
                         **empty_drag(23, 250, 212)}),
    "pinned-empty": ("B", 2, {3: (0, 0), 27: (0, 240), 28: (320, 240),
                                **click(35, 164, 420), **empty_drag(43, 250, 212)}),
    # Select unit 0 alone, then drop Domination on it. The card clears
    # the first member while the group still has a count of one.
    "lost-unit": ("G", 4, {
        3: (172, 110), 4: (172, 110, 1), 6: (208, 144, 1), 8: (208, 144),
        10: (538, 18), 12: (538, 18, 1), 14: (420, 80, 1), 16: (213, 137, 1),
        18: (213, 137), **empty_drag(22, 320, 303),
    }),
})


class OrderScenario(LiveScenario):
    """Feed one 12-byte raw mouse and keyboard record per game iteration."""
    source = "orders_loop.s"

    def prepare(self, app, boot, mapped):
        if self.reserve_sort_range:
            # Staging files immediately after SizeOfImage would make
            # 0x41f195 read bytes from the probe's copy of a sprite.
            if BASE + len(mapped) != 0xade000:
                raise ValueError("Unexpected end of pinned PE image")
            mapped.extend(bytes(0xd50000 - 0xade000))
        super().prepare(app, boot, mapped)
        if BASE + len(mapped) >= 0x2200000:
            raise ValueError("File buffers overlap the loading heap")
        data = self.inputs()
        # The file table starts at 0x1a0000, just after the input rows.
        if len(data) != self.frames * 12 or len(data) > 0xf000:
            raise ValueError("Bad campaign input length")
        boot[0x91000:0x91000 + len(data)] = data


class OrdersLoop(OrderScenario):
    def __init__(self, replay="groups"):
        self.replay = replay
        self.reserve_sort_range = replay == "beyond"
        self.frames = 580 if replay == "construction" else 120
        self.number = {"cards": 2, "capture": 4, "dark": 3}.get(replay, 1)
        self.side = int(replay in ("scrolled", "dark"))
        if replay in EDGE_ORDERS:
            side, self.number, _ = EDGE_ORDERS[replay]
            self.side = "GB".index(side)

    def inputs(self):
        groups = {
            5: (151, 124, 1), 6: (151, 124),
            10: (305, 260, 1), 11: (335, 260, 1), 14: (335, 260),
            18: (410, 320, 0, 1), 19: (410, 320),
            22: (180, 89, 1), 23: (316, 167, 1), 24: (316, 167),
            26: (302, 167, 0, 0, 2, 0x1d), 27: (302, 167),
            30: (309, 292, 1), 31: (309, 292),
            39: (285, 188, 0, 0, 0x1f), 40: (285, 188),
            43: (281, 198, 0, 0, 0x22), 44: (281, 198),
            47: (160, 175, 0, 1), 48: (160, 175),
            50: (330, 274, 0, 0, 2), 51: (330, 274),
            54: (353, 272, 1), 55: (353, 272),
            65: (320, 211, 0, 0, 0x2f), 66: (320, 211),
            72: (390, 310, 0, 1), 73: (390, 310),
        }
        construction = {
            # First deployment is refused. Move and try again.
            5: (391, 135, 1), 6: (391, 135), 8: (391, 135, 1), 9: (391, 135),
            12: (376, 287, 1), 13: (376, 287), 78: (376, 264, 1), 79: (376, 264),
            87: (375, 266, 1), 88: (375, 266),
            # Build power. Preview the next footprint on the plant before
            # moving to open ground, then select the completed factory.
            101: (155, 449, 1), 102: (155, 449), 104: (209, 250),
            107: (209, 250, 1), 108: (209, 250), 110: (299, 236),
            171: (208, 449, 1), 172: (208, 449), 174: (170, 202),
            175: (522, 170), 177: (522, 170, 1), 178: (522, 170), 185: (283, 399),
            300: (501, 167, 1), 301: (501, 167),
            # Repair key, drag a unit onto the map, pause and resume.
            312: (501, 167, 0, 0, 0x13), 313: (501, 167),
            320: (153, 455, 1), 322: (410, 352, 1), 324: (410, 352),
            330: (203, 422, 1), 331: (203, 422), 339: (203, 422, 1),
            340: (203, 422), 342: (410, 352),
        }
        messages = {}
        # Type, delete and send. Cancel a second line, then reveal the map.
        for frame, codes in (
            (5, (28, 0x23, 0x17, 57, 0x1e, 14, 28)),
            (24, (28, 0x21, 1)),
            (50, REVEAL),
        ):
            messages.update(type_keys(frame, codes))
        # Shift while dragging an empty rectangle without a selection.
        # The original reads a saved register through its stack locals.
        empty = {5: (465, 305, 1, 0, 42), 7: (510, 380, 1, 0, 42),
                 9: (510, 380, 0, 0, 42), 11: (510, 380)}
        scrolled = {3: (0, 240), 24: (320, 240), 30: (31, 273, 1, 0, 42),
                    32: (91, 353, 1, 0, 42), 34: (91, 353, 0, 0, 42), 36: (91, 353),
                    40: (639, 240), 64: (320, 240), 80: (150, 150, 1), 81: (150, 150)}
        # Preset hands. G2 tries an empty cell, then summons seven
        # units and finishes with God Hammer. B3 scans in the other
        # direction for nine summons. G4 instead plays Domination.
        cards = {
            2: (474, 21), 5: (474, 21, 1), 7: (420, 80, 1), 10: (270, 115, 1), 12: (270, 115),
            18: (505, 19, 1), 20: (353, 216, 1), 22: (360, 350),
            26: (603, 17, 1), 29: (338, 111, 1), 31: (338, 111),
            42: (573, 14, 1), 45: (400, 112, 1), 47: (400, 112),
            59: (533, 19, 1), 61: (269, 120, 1), 64: (269, 120),
            76: (505, 19, 1), 78: (335, 118, 1), 80: (335, 118),
        }
        dark = {
            3: (473, 14, 1), 6: (238, 147, 1), 9: (205, 146),
            17: (503, 21, 1), 19: (322, 139, 1), 20: (322, 139),
            27: (603, 17, 1), 28: (418, 132, 1), 30: (418, 132),
            42: (542, 20, 1), 47: (258, 141, 1), 50: (258, 141),
            68: (571, 21, 1), 73: (332, 137, 1), 75: (332, 137),
        }
        # Shift+Escape, F1, copy, paste, tile bank, paint, refresh,
        # F4, change side, adjust offsets, F4, X to resume and Shift+G.
        editor = {
            4: (320, 240, 0, 0, 42, 1), 5: (320, 240), 7: (380, 240, 0, 0, 59),
            8: (380, 240), 11: (300, 390, 0, 0, 59), 12: (300, 390),
            15: (180, 240, 0, 1), 17: (245, 289, 0, 1), 18: (245, 289),
            19: (304, 218, 1), 20: (304, 218), 21: (305, 218, 0, 0, 57),
            22: (195, 162), 23: (240, 162, 1), 25: (240, 162),
            26: (330, 259, 1), 27: (330, 259), 29: (330, 259, 0, 0, 42),
            30: (330, 259, 1, 0, 42), 31: (330, 259, 0, 1), 32: (320, 240),
            34: (320, 240, 0, 0, 15), 35: (320, 240), 36: (320, 240),
            37: (320, 240, 0, 0, 62), 38: (320, 240), 39: (320, 240, 0, 0, 13),
            40: (320, 240), 41: (320, 240, 0, 0, 31), 42: (320, 240, 0, 0, 24, 42),
            43: (320, 240, 0, 0, 52), 44: (320, 240, 0, 0, 62), 45: (320, 240),
            48: (320, 240, 0, 0, 45), 49: (320, 240),
            53: (320, 240, 0, 0, 42, 34), 54: (320, 240),
        }
        if self.replay in EDGE_ORDERS:
            inputs = EDGE_ORDERS[self.replay][2]
        else:
            inputs = {"editor": editor, "cards": cards, "capture": dark, "dark": dark, "groups": groups,
                      "construction": construction, "messages": messages,
                      "empty": empty, "scrolled": scrolled}[self.replay]
        event = (320, 240)
        data = bytearray()
        for n in range(self.frames):
            event = inputs.get(n+1, event)
            data.extend(struct.pack("<6H", *event, *([0]*(6-len(event)))))
        return data


if __name__ == "__main__":
    for name in sys.argv[3:] or REPLAYS:
        compare(sys.argv[1], Path(sys.argv[2]), "orders-loop", OrdersLoop(name))
