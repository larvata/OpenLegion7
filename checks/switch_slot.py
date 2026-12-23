"""Load a save from another mission while playing G1."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from launch import isolated_data, silent_settings
from launch_loop import LaunchLoop, select_campaign
from menu import MenuScenario
from next_loop import stage_profile
from probe import BASE, run
from save_orders import SaveOrders
from slot_startup import read_slot, stage_reload
from tables import TableScenario


class SwitchSlot(LaunchLoop):
    source = "switch_slot.s"
    buffered_trace = (0x7000000, 480)

    def __init__(self, state, target, slot):
        super().__init__(state)
        self.target, self.slot = target, slot

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        if BASE + len(mapped) >= 0x2200000:
            raise ValueError("First mission overlaps guest heap")
        mapped.extend(bytes(0x6000000 - BASE - len(mapped)))
        side, number = self.target.side, self.target.number
        index = 15 * side + number - 1
        struct.pack_into("<I", boot, 0x75008, index)
        cursor = stage_profile(self, app, boot, mapped, "GB"[side], number)

        def stage(prefix, names):
            nonlocal cursor
            files = TableScenario()
            files.prefix, files.files = prefix, names
            files.file_offset, files.open_offset = cursor, self.open_offset
            files.prepare(app, boot, mapped)
            cursor += len(names) * 64

        if side:
            stage("gfx", ("cholog.bim", "cholog.col"))
            stage("anim", ("ca.ws1", "cb.ws1"))
        stage("GFX", tuple(name for name in MenuScenario.files if name not in self.files))
        stage("anim", tuple(f"tease{i}.ws1" for i in range(1, 9)))
        addr = BASE + len(mapped)
        struct.pack_into("<32s8I", boot, cursor, b"data\\save3.sav",
                         addr, len(self.slot), addr, 0x141, 0, 0, len(self.slot), 0)
        stage_reload(boot, mapped, self.slot)


def switch(exe, app, folder, data, target):
    trace = folder / "switch"
    with trace.open("w+b") as out:
        run(app, scenario=target, output=out)
        slot = read_slot(out)
    subprocess.run([exe, "--verify-diff", "save-orders", trace, app], check=True)
    # The file format carries the label and state, with no slot number.
    # The SDL options replay clicks the third row of the load dialog.
    path = data / "sAVe3.Sav"
    path.write_bytes(slot)
    state, weights = select_campaign(exe, app, folder, 0)
    with trace.open("w+b") as out:
        out.write(state)
        out.write(weights)
        run(app, scenario=SwitchSlot(state, target, slot), output=out)
    subprocess.run([exe, "--verify-diff", "switch-slot", trace, app], check=True, timeout=180,
                   env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"))
    if path.read_bytes() != slot or any(p.name.lower() == "save.tmp" for p in path.parent.iterdir()):
        raise ValueError("Unexpected slot change or temporary file after loading from options")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("cases", nargs="+", type=SaveOrders, metavar="MISSION:VARIANT")
    args = parser.parse_args()
    for test in args.cases:
        print(f"G1 to {test.case.mission} variant {test.case.variant}", flush=True)
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            app = folder / "app"
            app.mkdir()
            data, ini = isolated_data(args.app.resolve(), app)
            ini.write_bytes(silent_settings(args.app.resolve()))
            switch(args.legion, app, folder, data, test)
