"""Check the release gates, their comparison modes and the CLI error paths."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

exe, build = sys.argv[1:3]
report = subprocess.check_output(["ctest", "--test-dir", build, "--show-only=json-v1"], text=True)
gates = ("assets", "mission-start", "simulation", "live-loop", "ui", "media", "saves", "infrastructure")
registered = {}
for test in json.loads(report)["tests"]:
    labels = {label for prop in test["properties"] if prop["name"] == "LABELS" for label in prop["value"]}
    # Campaign matrices use their own labels. Every default check must
    # belong to one gate, even in a build with all the matrices enabled.
    name = test["name"]
    if not name.startswith(("check-", "window-", "audio-")) and name != "core-headers":
        continue
    groups = [gate for gate in gates if "gate-" + gate in labels]
    if len(groups) != 1 or any(p["name"] == "DISABLED" and p["value"] for p in test["properties"]):
        raise ValueError(f"Missing, ambiguous or disabled gate for {name}")
    registered[name] = groups[0]
for gate in gates:
    if gate not in registered.values():
        raise ValueError(f"Empty release gate {gate}")

command = [exe, "--verify-diff"]
modes = subprocess.check_output(command + ["--list"], text=True).splitlines()
if not modes or len(modes) != len(set(modes)):
    raise ValueError("Missing or duplicated verification mode")
for mode in modes:
    # The three table comparisons share one QEMU driver.
    test = "tables" if mode in ("offsets", "networks") else mode
    if "check-" + test not in registered:
        raise ValueError(f"No CTest for verification mode {mode}")

# Also check the reverse relationship. Removing a mode from the
# executable must fail even when its CTest still exists.
shared = {
    "edge-orders": "window-orders", "building-drag": "window-orders",
    "panel-drag": "window-orders", "indoor-window": "window-orders",
    "indoor-scroll": "window-orders", "campaign-orders": "orders-loop",
    "field-loop": "campaign-loop", "power-up": "battle-cards",
    "shots": "projectile", "stray-shots": "projectile",
    "special-effects": "projectile", "wave-formats": "menu-audio",
}
for test, gate in registered.items():
    if gate == "infrastructure" or not test.startswith("check-"):
        continue
    mode = test.removeprefix("check-")
    if shared.get(mode, mode) not in modes:
        raise ValueError(f"Missing verification mode for {test}")
for mode in ("networks", "offsets"):
    if mode not in modes:
        raise ValueError(f"Missing table comparison {mode}")

with tempfile.TemporaryDirectory() as directory:
    path = Path(directory) / "empty"
    path.touch()
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")

    def reject(args, status):
        result = subprocess.run(command + args, capture_output=True, env=env, timeout=30)
        if result.returncode != status or not result.stderr:
            raise ValueError(f"Incorrect verification failure for {args}, got {result.returncode}")

    # Bad syntax returns 2. Every listed mode must actually dispatch
    # and report bad data with status 1, including the special forms.
    reject([], 2)
    reject(["unknown", path, directory], 2)
    reject(["ws1", path, directory], 2)
    reject([path], 1)
    for mode in modes:
        args = [mode, path]
        if mode != "rng":
            args.append(directory)
        if mode == "ws1":
            args.append("intro")
        reject(args, 1)
print(f"Checked {len(registered)} default tests in {len(gates)} groups. "
      f"All {len(modes)} comparison modes have a registered test and reject empty input")
