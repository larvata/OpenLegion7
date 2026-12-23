"""Open the application with isolated settings and queued SDL input."""
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
from probe import child


def isolated_data(original, app):
    data = app / "dAtA"
    data.mkdir()
    for path in child(original, "data").iterdir():
        if not path.name.lower().startswith("save"):
            (data / path.name).symlink_to(path)
    for name in ("gfx", "sfx", "anim", "legion.exe"):
        (app / name.upper()).symlink_to(child(original, name))
    ini = app / "sIeGe.InI"
    return data, ini


def sound_settings(original, enabled):
    settings, count = re.subn(rb"(?im)^(UseSound\s*=\s*)[01]", rb"\g<1>1" if enabled else rb"\g<1>0",
                            child(original, "siege.ini").read_bytes())
    if count != 1:
        raise ValueError("Missing UseSound setting")
    return settings


def silent_settings(original):
    return sound_settings(original, False)


def launch(exe, app, route):
    subprocess.run([exe, "--smoke-launch", route, app], check=True, timeout=120,
                   env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"))


if __name__ == "__main__":
    exe, original = sys.argv[1], Path(sys.argv[2]).resolve()
    with tempfile.TemporaryDirectory() as directory:
        app = Path(directory)
        data, ini = isolated_data(original, app)
        for route in ("quit", "good", "bad", "focus", "options"):
            shutil.copyfile(child(original, "siege.ini"), ini)
            launch(exe, app, route)
        updated = ini.read_bytes().lower()
        if b"mixrate=22050" not in updated or b"mixtype=1" not in updated:
            raise ValueError("Sound dialog changes were not persisted")
        shutil.copyfile(child(original, "siege.ini"), ini)
        launch(exe, app, "resume")
        if b"mixrate=22050" not in ini.read_bytes().lower():
            raise ValueError("In-game settings were not persisted")
        slot = child(data, "save3.sav")
        if not slot.is_file() or slot.stat().st_size <= 20:
            raise ValueError("Missing in-game slot")
        subprocess.run([exe, "--smoke-load", "3", app], check=True, timeout=120,
                       env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"))
        for route in ("restart", "reload", "leave", "exit", "defeat", "victory", "credits"):
            shutil.copyfile(child(original, "siege.ini"), ini)
            launch(exe, app, route)

        # The game skips two progress flips and all device opens with sound off.
        silent = silent_settings(original)
        for route in ("quit", "good", "bad", "focus", "resume", "victory", "defeat", "credits", "options"):
            ini.write_bytes(silent)
            launch(exe, app, route)
