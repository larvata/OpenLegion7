"""Compare campaign placement through SetupMission return."""
from pathlib import Path
import sys
import struct
from loading import map_layers, profile_table
from probe import child
from tables import TableScenario, compare


class StartupScenario(TableScenario):
    buffered_trace = (0x4000000, 256)
    source = "startup.s"

    def __init__(self, language=0):
        self.language = language

    def prepare(self, app, boot, mapped):
        struct.pack_into("<I", mapped, 0xb9608, self.language)
        super().prepare(app, boot, mapped)
        ai = TableScenario()
        ai.prefix = "DATA"
        profiles = profile_table(app, boot, self.language)
        ai.files = tuple(f"{'G' if i < 15 else 'B'}maps{profiles[i]}.ai" for i in range(30))
        ai.file_offset += len(self.files) * 64
        ai.prepare(app, boot, mapped)
        data = child(app, "data")
        message = child(data, "jivtext.txt" if self.language else "gametext.txt").read_bytes().splitlines()[282]
        boot[0x76f00:0x76f00 + len(message)] = message
        map_layers(app, boot, mapped, profiles, profiles)


if __name__ == "__main__":
    for language in (0, 1):
        compare(sys.argv[1], Path(sys.argv[2]), "startup", StartupScenario(language))
