"""Check discovery through the application's non-interactive --find-data entry."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def installation(root):
    (root / "gFx").mkdir(parents=True, exist_ok=True)
    (root / "LeGiOn.ExE").touch()
    (root / "gFx" / "NewFont.BIM").touch()
    for name in ("DaTa", "sFx"):
        (root / name).mkdir(exist_ok=True)
    return root


def check(exe, root):
    home, cwd = root / "home", root / "work"
    env = dict(os.environ, HOME=str(home), XDG_CONFIG_HOME=str(home), APPDATA=str(home), LEGION_DATA="")
    config = (home / "Library/Application Support" if sys.platform == "darwin" else home) / "7thLegion"
    config.mkdir(parents=True)
    prefs = config / "prefs.json"
    explicit = installation(root / "explicit path")
    variable = installation(root / "environment")
    positional = installation(root / "argument")
    saved = installation(root / "保存 \U0001f3ae")
    nested = installation(cwd / "gamedata/app")

    def expect(expected, *args, setting=""):
        result = subprocess.run([exe, "--find-data", *args], cwd=cwd, check=True, text=True,
                                stdout=subprocess.PIPE, env=dict(env, LEGION_DATA=str(setting)))
        actual = Path(result.stdout.rstrip("\r\n"))
        if not actual.is_dir() or not actual.samefile(expected):
            raise ValueError(f"data path expected {expected} got {actual}")

    expect(nested)
    expect(installation(cwd / "gamedata"))
    configured = installation(config / "gamedata")
    expect(configured)
    prefs.write_text(json.dumps({"gameDataPath": str(saved)}))
    expect(saved)
    expect(positional, positional)
    expect(variable, positional, setting=variable)
    expect(explicit, positional, "--data", explicit, setting=variable)
    expect(variable, "--data", root / "missing", setting=variable)
    for name in ("gFx", "DaTa", "sFx"):
        expect(explicit, "--data", str(explicit / name) + os.sep)
    # A directory bearing a file's name is not an installation.
    for name in ("LeGiOn.ExE", "gFx/NewFont.BIM"):
        broken = installation(root / ("broken-" + Path(name).name))
        (broken / name).unlink()
        (broken / name).mkdir()
        expect(variable, "--data", broken, setting=variable)
    prefs.write_text(json.dumps({"gameDataPath": None, "other": str(saved)}))
    expect(configured)
    prefs.write_text('{"gameDataPath": "\\ud83c"}')
    expect(configured)
    prefs.write_text(json.dumps({"gameDataPath": str(saved)}, ensure_ascii=False), encoding="utf-8")
    expect(saved)
    print("Matched application data path order, case, escapes and fallback")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as folder:
        check(Path(sys.argv[1]).resolve(), Path(folder))
