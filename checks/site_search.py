"""Resume B11's 6 by 4 candidate along the bottom of the map."""
from pathlib import Path
import struct
import sys
from tables import compare


class SiteSearch:
    source = "site_search.s"

    def prepare(self, app, boot, mapped):
        rows = []
        for y in range(122, 133):
            for ground in (1, 2):
                for hud, height in ((15, 0), (0x101, 0), (1, 0), (2, 0),
                                    (0x101, 1), (0x101, 256), (0x201, 0)):
                    rows.append((y, ground, hud, height, 0))
                # A remembered site takes the separate footprint path.
                for hud in (0x102, 0x201, 0x202):
                    rows.append((y, ground, hud, 0, 2))
        struct.pack_into("<II", boot, 0x80000, len(rows), 0x181000)
        for i, row in enumerate(rows):
            struct.pack_into("<5H", boot, 0x81000 + 10*i, *row)


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "site-search", SiteSearch())
