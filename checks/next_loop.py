"""Run the victory handoff, movie and following mission without restarting the process."""
import argparse
from pathlib import Path
import re
import struct
from probe import BASE, child
from restart_loop import RestartLoop
from tables import TableScenario, compare


class NextLoop(RestartLoop):
    source = "next_loop.s"

    def __init__(self, mission="G11"):
        self.side = "GB".index(mission[0])
        self.number = int(mission[1:])

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        stage_next(self, app, boot, mapped)


def stage_profile(scenario, app, boot, mapped, side, mission):
    """Add a second set of briefing rows, AI and map files to the file table."""
    data = child(app, "data")
    section = f"[{side}Mission {mission}]".encode()
    profile = child(data, "missions.ini").read_bytes().split(section, 1)[1].split(b"[", 1)[0]
    for i in range(8):
        rows = re.findall(rb"(?m)^Brief%d=([^\r\n]*)" % (i + 1), profile)
        struct.pack_into("<60s", boot, 0x7a200 + 60*i, (rows or [b""])[0].strip()[:58])
    # The INI contains MMission rows between the two campaigns.
    # Its section order differs from the game's campaign index.
    number = int(re.search(rb"(?im)^map=(\d+)", profile)[1])
    cursor = scenario.file_offset
    while boot[cursor]:
        cursor += 64
    files = TableScenario()
    files.file_offset, files.open_offset = cursor, scenario.open_offset
    files.prefix = "DATA"
    files.files = (f"{side}maps{number}.ai",) + tuple(
        f"MAP{stem}.{number:03d}" for stem in ("T", "L", "CX", "CY", "CT", "O", "OVL"))
    files.prepare(app, boot, mapped)
    return cursor + 64 * len(files.files)


def stage_next(scenario, app, boot, mapped):
    """Stage the next profile, its files and the opening of the intermission."""
    cursor = stage_profile(scenario, app, boot, mapped, "GB"[scenario.side], scenario.number + 1)
    # Stage the clip the PE table names for these campaign sides.
    # The executable itself indexes this table by local allegiance.
    address = 0x4b4ce8 + 1200 * scenario.side + 40 * (scenario.number - 1) - BASE
    video, song = (bytes(mapped[i:i+40]).split(b"\0", 1)[0].decode() for i in (address, address + 600))
    for stem in ("anim01c.ws1", video, song):
        with child(child(app, "anim"), stem).open("rb") as f:
            content = f.read(0x140000 if stem == video else 0)
        addr, n = BASE + len(mapped), len(content)
        mapped.extend(content)
        struct.pack_into("<32s8I", boot, cursor, ("C\\\\anim\\" + stem).encode(),
                         addr, n, addr, 0x141, 0, 0, n, 0)
        cursor += 64
    if BASE + len(mapped) >= 0x2200000:
        raise ValueError("Mission data overlaps the guest heap")
    return song


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("missions", nargs="*", metavar="MISSION")
    args = parser.parse_args()
    valid = {f"{side}{number}" for side in "GB" for number in range(1, 15)}
    for mission in args.missions or ("G11",):
        if mission not in valid:
            parser.error(f"expected G1 through G14 or B1 through B14, got {mission}")
        print(f"{mission} victory", flush=True)
        compare(args.legion, args.app, "next-loop", NextLoop(mission))
