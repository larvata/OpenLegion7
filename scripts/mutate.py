"""Run one set of deliberately broken implementations in an isolated build.

python3 scripts/mutate.py scripts/mutants/SET.py [names...]
python3 scripts/mutate.py --catalog build
"""
import argparse
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def suite(path):
    spec = runpy.run_path(str(path))
    changes = {}
    for name, file, old, new in spec["MUTANTS"]:
        target = (ROOT / "source/core" / file).resolve()
        if not target.is_relative_to(ROOT / "source") or name in changes or old == new:
            raise ValueError(f"{path} invalid mutation {name}")
        source = target.read_text()
        if source.count(old) != 1:
            raise ValueError(f"{path} {name} has {source.count(old)} matches in {file}")
        changes[name] = (target.relative_to(ROOT), old, new)
    if not changes:
        raise ValueError(f"{path} has no mutations")
    return spec.get("TEST", "check-mission-step"), changes


def catalog(build):
    report = subprocess.check_output(["ctest", "--test-dir", build, "--show-only=json-v1"], text=True)
    registered = {test["name"] for test in json.loads(report)["tests"]}
    total = 0
    tests = set()
    for path in sorted((ROOT / "scripts/mutants").glob("*.py")):
        check, changes = suite(path)
        if check not in registered:
            raise ValueError(f"{path} names unknown test {check}")
        total += len(changes)
        tests.add(check)
    if not total:
        raise ValueError("No mutation sets found")
    print(f"Located {total} mutations for {len(tests)} registered tests")


def invalidate(build, file):
    # Do this on both edits. Otherwise a fast restoration followed by
    # a mutation in another file can leave the first broken object linked
    # on a filesystem with coarse timestamps. Header dependencies vary by
    # generator, so rebuild the translation units for a header mutation.
    # Ninja and Unix Makefiles keep the .cpp suffix in the object
    # name. Visual Studio can compile the same file to name.obj.
    pattern = file.stem + ".*" if file.suffix == ".cpp" else "*"
    for obj in build.rglob(pattern):
        if obj.suffix in (".o", ".obj"):
            obj.unlink()


def experiment(folder, check, changes, names, timeout):
    # Only the temporary copy is edited. The application, installer and
    # raw captures never enter the copy. CTest needs the installed data.
    for directory in ("source", "checks", "scripts"):
        shutil.copytree(ROOT / directory, folder / directory,
                        ignore=shutil.ignore_patterns("__pycache__", "*.mutbak", "*.bin",
                                                      "*.multiboot", "*.disasm.txt"))
    shutil.copyfile(ROOT / "CMakeLists.txt", folder / "CMakeLists.txt")
    (folder / "gamedata").symlink_to(ROOT / "gamedata", target_is_directory=True)
    build = folder / "build"
    subprocess.run(["cmake", "-S", folder, "-B", build, "-DCMAKE_BUILD_TYPE=Release"], check=True)
    compile_command = ["cmake", "--build", build, "--config", "Release"]
    if not os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL"):
        compile_command.append("--parallel")
    test_command = ["ctest", "--test-dir", build, "-C", "Release", "-R", f"^{re.escape(check)}$",
                    "--no-tests=error", "--timeout", str(timeout), "--output-on-failure"]

    # A failed baseline must never make all the mutations look detected.
    subprocess.run(compile_command, check=True)
    subprocess.run(test_command, check=True)
    detected = 0
    for name in names:
        file, old, new = changes[name]
        target = folder / file
        original = target.read_text()
        try:
            target.write_text(original.replace(old, new))
            invalidate(build, file)
            result = subprocess.run(compile_command, capture_output=True, text=True)
            if result.returncode:
                print(name, "BUILD FAILED", (result.stdout + result.stderr)[-800:], flush=True)
                continue
            result = subprocess.run(test_command, capture_output=True, text=True)
            output = result.stdout + result.stderr
            if not result.returncode:
                print(name, "SURVIVED", flush=True)
                continue
            line = next((s for s in output.splitlines() if re.search(
                r"\b(expected|mismatch|differs|unported|outside|truncated|invalid)\b| original |"
                r"Unknown (?:terrain(?: byte)?|occupancy byte) at 0x|"
                r"Divide error at 0x|Selection read beyond 0x|unexpected capture file", s, re.IGNORECASE)), None)
            if not line or re.search(r"\*\*\*Timeout|TimeoutExpired|died with|Exception:|No tests were found", output):
                print(name, "INCONCLUSIVE", output[-1000:], flush=True)
                continue
            detected += 1
            print(name, "DETECTED", line.strip()[:180], flush=True)
        finally:
            target.write_text(original)
            invalidate(build, file)
    print(f"Detected {detected} of {len(names)} mutations")
    return detected == len(names)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("set", nargs="?", type=Path)
    parser.add_argument("names", nargs="*")
    parser.add_argument("--catalog", type=Path, metavar="BUILD")
    parser.add_argument("--timeout", type=int, default=900, help="CTest limit in seconds per comparison")
    args = parser.parse_args()
    if args.catalog:
        catalog(args.catalog)
        return
    if not args.set or args.timeout <= 0:
        parser.error("provide a mutation set and a positive timeout")
    check, changes = suite(args.set)
    names = args.names or list(changes)
    unknown = set(names) - changes.keys()
    if unknown:
        parser.error("unknown mutations " + ", ".join(sorted(unknown)))
    with tempfile.TemporaryDirectory(prefix="legion-mutations-") as folder:
        if not experiment(Path(folder), check, changes, names, args.timeout):
            raise SystemExit(1)


if __name__ == "__main__":
    main()
