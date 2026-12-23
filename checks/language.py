"""Poll all combinations at the menu and trace the PE's profile path builders."""
from pathlib import Path
import struct
import sys

from probe import child
from tables import compare


class LanguageScenario:
    source = "language.s"
    buffered_trace = (0x1000000, 32)

    def prepare(self, app, boot, mapped):
        for i, name in enumerate(("gametext.txt", "jivtext.txt")):
            content = child(child(app, "data"), name).read_bytes().replace(b"\r\n", b"\n")
            start = 0x83000 + i * 0x3000
            if len(content) >= 0x3000:
                raise ValueError("Text fixture too large")
            boot[start:start + len(content)] = content
            struct.pack_into("<IIII16xI", boot, 0x81000 + 64 * i,
                             0x100000 + start, len(content), 0x100000 + start, 0x41, len(content))


if __name__ == "__main__":
    compare(sys.argv[1], Path(sys.argv[2]), "language", LanguageScenario())
