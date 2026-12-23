"""Carry the original menu's campaign choice through defeat and retry."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from front_menu import jive
from front_startup import FrontStartup, click
from launch import isolated_data, silent_settings
from live_loop import LiveScenario
from probe import BASE, run


class LaunchMenu(FrontStartup):
    source = "launch_menu.s"


class JiveMenu(LaunchMenu):
    source = "jive_menu.s"


def restore_language(mapped, state):
    if len(state) != 4 + 1024 * 80 or struct.unpack_from("<I", state)[0] != 1:
        raise ValueError("Expected J-I-V-E at the menu exit")
    mapped[0x4b9608-BASE:0x4b960c-BASE] = state[:4]
    start = 0x85ef60 - BASE
    mapped[start:start+1024*80] = state[4:]


class LaunchLoop(LiveScenario):
    source = "launch_loop.s"
    timeout = 600
    buffered_trace = (0x6000000, 768)

    def __init__(self, state):
        self.state = state
        self.side, self.number = struct.unpack_from("<HH", state, 16)
        if self.side > 1 or self.number != 1:
            raise ValueError("Unexpected menu selection")

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        boot[0x90400:0x90400+len(self.state)] = self.state


class JiveLoop(LaunchLoop):
    source = "jive_loop.s"
    language = 1

    def __init__(self, state):
        super().__init__(state[:1056])
        self.text = state[1056:]

    def prepare(self, app, boot, mapped):
        super().prepare(app, boot, mapped)
        restore_language(mapped, self.text)


def select_campaign(exe, app, folder, side, alternate=False):
    actions = click(320, 182) + click(537 if side else 103, 210) + [(320, 240, 0)] * 4
    menu = JiveMenu([jive] + actions) if alternate else LaunchMenu(actions)
    size = 1056 + (4 + 1024 * 80 if alternate else 0)
    result = run(app, scenario=menu)
    count, = struct.unpack_from("<I", result, len(result) - 4)
    if count < 0x40000 or count + size + 4 >= len(result):
        raise ValueError("Invalid startup network trace")
    end = len(result) - 4 - count
    first = folder / "opening"
    first.write_bytes(result[:end-size])
    subprocess.run([exe, "--verify-diff", "front-startup", first, app], check=True)
    return result[end-size:end], result[end:-4]


def capture(exe, app, folder, side, alternate=False):
    state, weights = select_campaign(exe, app, folder, side, alternate)
    mission = JiveLoop(state) if alternate else LaunchLoop(state)
    if mission.side != side:
        raise ValueError("Wrong campaign at menu exit")
    destination = folder / ("B1" if side else "G1")
    with destination.open("w+b") as out:
        out.write(state)
        out.write(weights)
        run(app, scenario=mission, output=out)
    return destination


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("legion")
    parser.add_argument("app", type=Path)
    parser.add_argument("--jive", action="store_true")
    args = parser.parse_args()
    exe, original = args.legion, args.app.resolve()
    mode = "jive-loop" if args.jive else "launch-loop"
    with tempfile.TemporaryDirectory() as folder:
        app = Path(folder) / "app"
        app.mkdir()
        _, ini = isolated_data(original, app)
        ini.write_bytes(silent_settings(original))
        for side in (0, 1):
            reference = capture(exe, app, Path(folder), side, args.jive)
            subprocess.run([exe, "--verify-diff", mode, reference, app], check=True, timeout=180,
                           env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"))
