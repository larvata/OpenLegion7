"""Pair SDL queue entries with controlled messages to the PE window procedure."""
from pathlib import Path
import os
import struct
import sys

from tables import compare


def keys():
    # Physical USB usage IDs on a US keyboard, in PC set 1 make-code order.
    # These pairs are inputs to the two hosts. Windows event delivery and
    # the active keyboard layout are not involved in this comparison.
    codes = (
        41, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 45, 46, 42, 43,
        20, 26, 8, 21, 23, 28, 24, 12, 18, 19, 47, 48, 40, 224,
        4, 22, 7, 9, 10, 11, 13, 14, 15, 51, 52, 53, 225, 49,
        29, 27, 6, 25, 5, 17, 16, 54, 55, 56, 229, 85, 226, 44, 57,
        58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 83, 71,
        95, 96, 97, 86, 92, 93, 94, 87, 89, 90, 91, 98, 99,
    )
    yield from enumerate(codes, 1)
    yield from ((0x57, 68), (0x58, 69), (0x9c, 88), (0x9d, 228),
                (0xb5, 84), (0xb8, 230), (0xc7, 74), (0xc8, 82),
                (0xc9, 75), (0xcb, 80), (0xcd, 79), (0xcf, 77),
                (0xd0, 81), (0xd1, 78), (0xd2, 73), (0xd3, 76))


class WindowInput:
    source = "window_input.s"
    buffered_trace = (0x2000000, 48)

    def prepare(self, app, boot, mapped):
        actions = []

        def add(action, message, code=0, x=0, y=0, arg=0, param=0, setup=0):
            actions.append(struct.pack("<2H2h4I", action, code, x, y, setup, message, arg, param))

        for scan, usage in keys():
            param = ((scan & 127) << 16) | ((scan >> 7) << 24)
            add(1, 0x100, usage, param=param | 1)
            add(2, 0x100, usage, param=param | 0x40000003)
        for scan, usage in reversed(list(keys())):
            param = ((scan & 127) << 16) | ((scan >> 7) << 24)
            add(3, 0x101, usage, param=param | 0xc0000001)
        add(1, 0x102, 0)  # no physical key
        for x, y in ((0, 0), (639, 479), (640, 480), (-6, 191), (233, -7),
                     (-32768, 32767), (321, 237)):
            # The original records screen coordinates during WM_NCHITTEST.
            add(4, 0x84, x=x, y=y, param=(x & 65535) | ((y & 65535) << 16))
            for action, button, msg in ((5, 1, 0x201), (5, 3, 0x204), (5, 2, 0x207),
                                        (6, 1, 0x202), (6, 2, 0x208), (6, 3, 0x205)):
                add(action, msg, button, 15, 18, param=0x0012000f)

        # The game has separate focus and application-activation paths.
        # A focus loss pairs deactivation with WM_KILLFOCUS. ActivateApp
        # tests IsIconic, scripted independently of the SDL window manager.
        def focus(gained):
            add(8 if gained else 7, 7 if gained else 8)

        def iconic(minimized, active=0, setup=0):
            add(9 if minimized else 10, 0x1c, arg=active, setup=setup)

        focus(False)
        focus(False)
        focus(True)
        focus(True)
        for setup in (1, 1 | 4, 1 | 4 | 2):
            iconic(True, setup=setup)
            iconic(True)
            iconic(False)
            focus(True)
            iconic(False, 1)
        focus(False)
        iconic(True, setup=1 | 4)
        focus(True)
        iconic(False, 1)
        iconic(True, setup=1 | 4 | 8)
        iconic(False)
        focus(True)
        struct.pack_into("<I", boot, 0x80000, len(actions))
        block = b"".join(actions)
        boot[0x80004:0x80004+len(block)] = block


if __name__ == "__main__":
    os.environ["SDL_VIDEO_DRIVER"] = "dummy"
    compare(sys.argv[1], Path(sys.argv[2]), "window-input", WindowInput())
