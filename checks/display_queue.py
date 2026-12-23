"""Check the display dispatch table, sparse runs, map, shade and cursor clipping."""
from pathlib import Path
import struct
import sys

from probe import BASE
from tables import compare

SPRITE = 0x195000
TILES = 0x1e0000


def command(tag, x=0, y=0, level=7, w=0, h=0, image=0, bank=SPRITE, data=0):
    return struct.pack("<II8hI", bank, data, x, y, image, level, w, h, 0, 0, tag)


def sparse_bank():
    bank = bytearray(12)
    for frame, rows in enumerate((
            (((0, 4), (9, 5)), (), ((0, 1), (3, 2), (8, 8)), ((1, 19),)),
            (((4, 1),), ((2, 5), (17, 1)), (), ((0, 1),), ((0, 33),)),
            (((1, 12), (7, 6)), ((0, 7), (4, 9))))):
        struct.pack_into("<I", bank, 4*frame, len(bank))
        head, data = bytearray(), bytearray()
        for row in rows:
            head.extend(struct.pack("<H", len(row)))
            for start, width in row:
                head.extend(struct.pack("<HH", start, width))
                for _ in range(width):
                    data.append((len(data)*37 + frame*111 + 32) & 255)
        bank.extend(struct.pack("<HH", len(head)+4, len(rows)) + head + data)
    return bank


class DisplayQueue:
    source = "display_queue.s"
    buffered_trace = (0x4000000, 320)

    def prepare(self, app, boot, mapped):
        sprite = sparse_bank()
        assert len(sprite) <= 256
        boot[0x95000:0x95000+len(sprite)] = sprite
        for i in range(34):
            start = 4*34 + 1028*i
            struct.pack_into("<I", boot, 0xe0000 + 4*i, start)
            struct.pack_into("<HH", boot, 0xe0000 + start, 32, 32)
            for j in range(1024):
                boot[0xe0000+start+4+j] = (23*i + 31*j + j//16) & 255
        for i in range(4096):
            struct.pack_into("<H", boot, 0xf0000 + 2*i, (131*i + 571*i//256 + 1927) & 65535)
        for i in range(65536):
            struct.pack_into("<I", boot, 0xa0000 + 4*i, (0x91813*i + 0x445a166a) & 0xffffffff)
        for i in range(16384):
            struct.pack_into("<H", mapped, 0x773450-BASE + 2*i, (3*i + i//128) % 34)
            mapped[0x8464f0-BASE+i] = (i & 7) << (4 if i & 8 else 0)
            struct.pack_into("<H", mapped, 0x672d80-BASE+2*i, 96 + ((i*9+i//128) % 128))
            mapped[0x85a760-BASE+i] = (37*i + 152) & 255
        start = BASE + len(mapped)
        count = 0

        def frame(commands, cursor=-1, x=0, y=0, mode=0):
            nonlocal count
            count += 1
            fill = (0x2713346*count + 0xde493356) & 0xffffffff
            mapped.extend(struct.pack("<I5i", fill, cursor, x, y, mode, len(commands)))
            mapped.extend(b"".join(commands))

        # All unassigned low bytes hit 0x4966f5. High bytes do not affect dispatch.
        frame([command(i | 0x5300, 33, 123) for i in (0, 2, *range(21, 99), *range(101, 256))])
        for tag in (1, 4, 7, 9, 12, 99, 100):
            for i, (x, y) in enumerate(((22, 11), (0, 0), (-1, -2), (-5, 2), (-4, 0),
                                         (-19, 2), (-35, 3), (622, 474), (635, 476), (638, 477),
                                         (639, 479), (640, 300), (42, 414), (19, 416))):
                frame([command(11, y=416 if i >= 12 else 480), command(13, y=i+1),
                       command(tag, x, y, 1 + i % 15, image=i & 1),
                       command(tag, 123, 24, bank=0), command(tag, 254, 2, bank=0xffffffff)])
        for i in range(17):
            frame([command(11, y=480), command(100, 117, 173, i)])
        for height in (1, 416, 480):
            for x in (-4, 0, 1, 638, 639, 640):
                frame([command(11, y=height)] +
                      [command(3, x, height-1, level) for level in (17, -1, 256)] +
                      [command(3, x, height, 99), command(3, x, -1, 255)])
                frame([command(11, y=height), command(8, x, height-2, w=19, h=7, bank=0x85a760)])
                for color in (-231, 0, 203):
                    frame([command(11, y=height), command(14, x, height-3, color, w=17, h=5)])
        for x, y in ((0, 0), (5, 15), (12, 68), (45, 37), (107, 114)):
            for mode in (0, 1):
                for low, high in ((0, 0), (0, 16), (3, 11), (16, 16)):
                    frame([command(11, y=416), command(5, x, y, bank=TILES, data=0x773450),
                           command(18, low, high), command(6, bank=TILES, data=0x672d80)], mode=mode)
        for icon in (0, 1, 2):
            for x in (-33, -10, -2, -1, 0, 23, 627, 638, 639, 640):
                for y in (-1, 0, 415, 479):
                    frame([command(11, y=416 if y == 415 else 480), command(1, 19, 0)], icon, x, y)
        for color in (-1, 213):
            for x, y, w, h in ((0, 0, 5, 17), (0, 2, 1, 7), (30, 32, 4, 4),
                               (23, 45, 6, 10), (52, 13, 7, 16), (33, 74, 12, 5),
                               (351, 23, 68, 51), (301, 121, 69, 59), (233, 411, 4, 4),
                               (603, 3, 36, 35), (603, 3, 37, 35), (638, 414, 6, 6),
                               (-3, -5, 30, 41), (0, -1, 12, 10), (-7, 0, 7, 13),
                               (-4, 12, 3, 33), (123, 415, 5, 21), (123, 416, 6, 6),
                               (-30, -50, 700, 520), (612, 396, 39, 31)):
                frame([command(11, y=416), command(10, x, y, color, w, h)])
        struct.pack_into("<II", boot, 0x80000, count, start)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "display-queue", DisplayQueue())
