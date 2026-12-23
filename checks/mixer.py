"""Capture the actual gain tables, fades and sample dispatch arguments."""
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile
from probe import ROOT, run

app = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "gamedata"
rng = random.Random(1997)
groups = struct.pack("<64I", *([0, 1, 0, 0x80000000, 0, 0xffffffff, 0, 256] * 8))
# Repeated invalid targets advance existing ramps without changing them.
steps = [(0, 0, 1), (1, 0, 3), (0, 126, 0)] + [(1, 129, 0)] * 130
steps += [(0, 128, 7), (1, 127, 9), (0, 16, 0), (1, 128, 0)]
steps += [(i & 1, rng.randrange(256), rng.randrange(256)) for i in range(512)]
channels = bytearray()
for i in range(720):
    record = bytearray(80)
    record[0x35] = rng.randrange(65)
    record[0x1a] = rng.randrange(65)
    record[0x39] = 0 if i % 31 == 0 else 255
    record[0x3a] = 0 if i % 37 == 0 else 255
    record[0x3d] = rng.randrange(65)
    record[0x4b] = rng.randrange(65)
    record[0x19] = i % 65 | (128 if i & 2 else 0)
    record[0x49] = rng.randrange(65)
    record[0x24] = i & 4
    record[0x17] = [0, 181, 182, 255][i // 8 % 4]
    record[0x18] = (i // 32) & 1
    channels.extend(record + bytes([i & 1, (i // 64 & 1) * 4]))

fixture = bytes([0, 128]) + groups + struct.pack("<I", len(steps))
fixture += b"".join(bytes(step) for step in steps)
fixture += struct.pack("<I", len(channels) // 82) + channels
# A source with adjacent sample lookahead and a nonzero stereo accumulator.
fixture += b"\x00" + rng.randbytes(512)
fixture += struct.pack("<72h", *([32767, -32768, 0, 0, 30000, -30000, -1, 1] * 9))
for i in range(256):
    flags = i & 7
    length = [0, 1, 2, 7, 8, 9, 16, 33][(i >> 4) & 7]
    phase = rng.randrange(256)
    fraction = rng.randrange(182 if flags & 2 else 256)
    whole = 0 if flags & 2 else rng.randrange(3)
    left = rng.choice([64, 0, 1, 32, 63])
    right = rng.randrange(65 - left)
    mode = rng.choice([1, 3, 129, 131])
    fixture += bytes([flags, left, right, phase, fraction, whole, length, i >> 3 & 1, mode])
# 0x488e8f. Use sample-relative offsets, converted to guest pointers on entry.
for i, step in enumerate([256, 181, 69, 430, 0, 127, 32, 255]):
    record = bytearray(80)
    struct.pack_into("<III", record, 8, 4 + i, 72 + i, i)
    record[0x15] = 33 * i
    struct.pack_into("<H", record, 0x17, step)
    record[0x19] = [0, 32, 64, 143, 47, 169, 12, 32][i]
    record[0x1a] = 64
    record[0x24] = [0, 8, 12, 28, 4, 8, 8, 8][i]
    record[0x35] = 64
    record[0x39] = 255
    record[0x3a] = 0 if i == 5 else 255
    record[0x3d] = record[0x4b] = 64
    record[0x49] = 16 + 5 * i
    record[0x4c] = int(i == 7)
    fixture += record
# Force intermediate saturation, then cancellation, to expose traversal order.
for pan in [192, 64, 64, 64]:
    record = bytearray(80)
    struct.pack_into("<III", record, 8, 0, 80, 0)
    record[0x18] = 1
    record[0x19] = pan
    record[0x24] = 8
    record[0x1a] = record[0x35] = record[0x3d] = record[0x4b] = 64
    record[0x39] = record[0x3a] = 255
    record[0x49] = 32
    fixture += record
reference = run(app, mixer=fixture)
with tempfile.TemporaryDirectory() as directory:
    path = Path(directory) / "mixer.bin"
    path.write_bytes(fixture + reference)
    subprocess.run([sys.argv[1], "--verify-diff", "mixer", path, app], check=True)
