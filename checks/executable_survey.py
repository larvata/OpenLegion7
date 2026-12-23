"""Check library labels and window timer semantics against the mapped PE."""
from pathlib import Path
import struct
import sys

from probe import run


class Survey:
    source = "executable_survey.s"

    def prepare(self, app, boot, mapped):
        pass


def verify(app):
    trace = run(app, scenario=Survey())
    offset = 0

    def check(*expected, fmt=None):
        nonlocal offset
        record = struct.Struct("<" + (fmt or "I" * len(expected)))
        actual = record.unpack_from(trace, offset)
        if actual != expected:
            raise ValueError(f"Survey at {offset:#x} expected {expected}, got {actual}")
        offset += record.size

    # CRT HeapCreate, malloc, calloc and free. The fake heap reports
    # requested sizes, including products that wrap modulo 2^32.
    check(1, 4096, 0, 0x1111)
    ptr = 0x1a0000
    for i, size in enumerate((1, 8, 0xffffffe0, None, 640, 1, 16)):
        if size is None:
            check(0)
            continue
        check(0x1111, 8 if i > 3 else 0, size, ptr, 0x1111, 0, ptr)
        ptr += 0x4000
    for control in (0x037f, 0x077f, 0x0b7f, 0x0f7f):
        for truncated in (-2, 4294967297):
            check(truncated, control, fmt="qH")
    # Change the WM_COMMAND timer three times, keeping each returned ID.
    for i, period in enumerate((33, 20, 16)):
        check(0 if i == 0 else 0x33 + i, period, period, 0x450be0, 0, 1, 0x124)
        for j in range(3):
            check(0x125, 0x9c55 + j, 8 * (i == j))
        check(0, 0x34 + i)
    # IJG error manager, create and destroy with ABI 61.
    check(0x4aa3e0, 119)
    check(0x1111, 0, 0x50, 0x1111, 0, 0x6b0, 0x181000, 0x1b8000, 0, 1, 200, 0, 0,
          0x1111, 0, 0x1bc000, 0x1111, 0, 0x1b8000, 0x181000, 0, 0, 1, 0, 0)
    if offset != len(trace):
        raise ValueError("Unexpected survey bytes")
    print("Verified CRT heap, x87 integer conversions, window timers and JPEG ABI")


if __name__ == "__main__":
    verify(Path(sys.argv[1]))
