"""Run the complete WS1 and tracker paths together on a controlled device clock."""
import configparser
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from probe import BASE, child, run


class MovieAudio:
    source = "movie_audio.s"
    movie_audio = True
    buffered_trace = (0x8000000, 160)
    cadence = (90, 25, 75, 150, 151, 49, 260, 20)

    def __init__(self, name="anim01c", cancel=0, irregular=False):
        self.name, self.cancel, self.irregular = name, cancel, irregular

    def prepare(self, app, boot, mapped):
        anim = child(app, "anim")
        settings = configparser.ConfigParser(inline_comment_prefixes=(";",))
        settings.read(child(app, "siege.ini"), encoding="latin1")
        for key, address in (("musicvol", 0x507368), ("soundvol", 0x54749c),
                             ("mixrate", 0x507470), ("mixtype", 0x547498)):
            struct.pack_into("<I", mapped, address - BASE, settings.getint("options", key))
        boot[0x80004] = 2
        struct.pack_into("<I", boot, 0x81000, BASE + len(mapped))
        mapped.extend(child(anim, self.name + ".xm").read_bytes())
        content = child(anim, self.name + ".ws1").read_bytes()
        addr, n = BASE + len(mapped), len(content)
        struct.pack_into("<8I", boot, 0xa0000, addr, n, addr, 0x141, 0, 0, n, 0)
        mapped.extend(content)
        if BASE + len(mapped) >= 0x3f00000:
            raise ValueError("Movie data overlaps the display")
        index, side = 999, self.name.endswith("c")
        if self.name != "intro":
            # The table order differs from the filenames on both sides.
            start = (0x4b5198 if side else 0x4b4ce8) - BASE
            rows = [mapped[start+40*i:start+40*i+40].split(b"\0", 1)[0] for i in range(15)]
            index = rows.index((self.name + ".ws1").encode())
        struct.pack_into("<12I", boot, 0xc0010, index, side,
                         self.cancel, self.irregular, *self.cadence)

    def capture(self, app):
        return run(app, xm=[child(child(app, "anim"), self.name + ".xm")],
                   soundtrack=True, scenario=self)


if __name__ == "__main__":
    app = Path(sys.argv[2])
    names = sys.argv[3:] or ["intro"] + [f"anim{i:02}{s}" for i in range(1, 16) for s in "gc"]
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "movie.bin"
        for scenario in [MovieAudio(name) for name in names] + [MovieAudio("intro", 1), MovieAudio("anim01c", 37, True)]:
            path.write_bytes(scenario.capture(app))
            subprocess.run([sys.argv[1], "--verify-diff", "movie-audio", path, app], check=True)
